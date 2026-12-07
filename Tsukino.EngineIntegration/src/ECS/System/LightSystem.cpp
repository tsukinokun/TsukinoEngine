//--------------------------------------------------------------
//! @file   LightSystem.cpp
//! @brief  ライトシステムの実装
//! @author 山﨑愛
//--------------------------------------------------------------
#include <Tsukino/EngineIntegration/ECS/System/LightSystem.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/BuiltIn/BuiltInAssets.hpp>
#include <Tsukino/BuiltIn/ECS/Component/DirectionalLightComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointLightComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpotLightComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SurfaceGradeComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Shader/ShaderAsset.hpp>
#include <Tsukino/Renderer/Renderer.hpp>
#include <Tsukino/Renderer/ConstantBuffer.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Core/typedef.hpp>

#include <Tsukino/GraphicsCommon/Vertex/VertexFormat.hpp>

#include <entt/entt.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

// 名前空間 : Tsukino::BuiltIn::ECS
namespace Tsukino::BuiltIn::ECS {
    namespace {
        //! @brief 度からラジアンへの変換係数
        constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
    }    // namespace

    //--------------------------------------------------------------
    //! @brief システムの更新
    //--------------------------------------------------------------
    void LightSystem::Update(Tsukino::ECS::Registry& registry, float deltaTime) {
        auto* ctx = registry.GetContext<Tsukino::EngineIntegration::EngineContext*>();
        if(!ctx || !ctx->renderer)
            return;

        //--------------------------------------------------------------
        // ディレクショナルライト（影付き、複数あれば最後の1つで上書き）。
        // カスケードはメインカメラの視錐台からレンダラーが作るので、ここでは向きと色、
        // それに影の範囲・分割・解像度の調整値だけを渡す
        //--------------------------------------------------------------
        auto dirView = registry.View<DirectionalLightComponent>();
        dirView.each([&](entt::entity entity, const DirectionalLightComponent& light) {
            if(!light.castShadow)
                return;

            ctx->renderer->GetLighting().SetDirectionalLight(light.direction, light.color, light.intensity);
            ctx->renderer->SetShadowSettings(light.shadow);
        });

        //--------------------------------------------------------------
        // 点光源・スポットライト（影なし、ディファードLightingパス用の配列にまとめる）
        //--------------------------------------------------------------
        std::vector<Tsukino::Renderer::GPULight> gpuLights;
        gpuLights.reserve(Tsukino::Renderer::MAX_LIGHTS);

        auto pointView = registry.View<TransformComponent, PointLightComponent>();
        pointView.each([&](entt::entity entity, const TransformComponent& transform, const PointLightComponent& light) {
            if(!light.enabled)
                return;

            // ワールド座標はworldMatrixの平行移動成分から取る。
            // transform.positionを直読みすると親の変換が乗らないため、
            // 親に追従するライト（プレイヤーが持つ松明など）が原点付近に取り残される。
            hlslpp::float3 worldPos = transform.worldMatrix[3].xyz;

            Tsukino::Renderer::GPULight gpuLight{};
            gpuLight.positionRange  = hlslpp::float4(worldPos.x, worldPos.y, worldPos.z, light.range);
            gpuLight.colorIntensity = hlslpp::float4(light.color.x, light.color.y, light.color.z, light.intensity);
            gpuLight.directionType  = hlslpp::float4(0.0f, 0.0f, 0.0f, 0.0f);    // 0 = Point
            gpuLight.spotParams     = hlslpp::float4(0.0f, 0.0f, 0.0f, 0.0f);

            gpuLights.push_back(gpuLight);
        });

        auto spotView = registry.View<TransformComponent, SpotLightComponent>();
        spotView.each([&](entt::entity entity, const TransformComponent& transform, const SpotLightComponent& light) {
            if(!light.enabled)
                return;

            // 位置・向きともworldMatrixから取る（Point側と同じ理由で親追従に対応するため）。
            // 前方はworldMatrixの第3行（ローカル+Z基底）。スケールが乗っている場合が
            // あるので正規化してから渡す。
            hlslpp::float3 worldPos = transform.worldMatrix[3].xyz;
            hlslpp::float3 forward  = hlslpp::normalize(hlslpp::float3(transform.worldMatrix[2].xyz));

            float cosInner = std::cos(light.innerConeDeg * kDegToRad);
            float cosOuter = std::cos(light.outerConeDeg * kDegToRad);

            Tsukino::Renderer::GPULight gpuLight{};
            gpuLight.positionRange  = hlslpp::float4(worldPos.x, worldPos.y, worldPos.z, light.range);
            gpuLight.colorIntensity = hlslpp::float4(light.color.x, light.color.y, light.color.z, light.intensity);
            gpuLight.directionType  = hlslpp::float4(forward.x, forward.y, forward.z, 1.0f);    // 1 = Spot
            gpuLight.spotParams     = hlslpp::float4(cosInner, cosOuter, 0.0f, 0.0f);

            gpuLights.push_back(gpuLight);
        });

        ctx->renderer->GetLighting().SetLights(gpuLights.data(), static_cast<u32>(gpuLights.size()));

        //--------------------------------------------------------------
        // 表面の色の補正。付いていないシーンでも毎フレーム送り、前のシーンの設定を残さない
        //--------------------------------------------------------------
        Tsukino::Renderer::CBufferSurfaceGrade grade{};
        Tsukino::Renderer::TextureHandle       mask{};
        registry.View<SurfaceGradeComponent>().each([&](entt::entity, const SurfaceGradeComponent& component) {
            if(!component.enabled || float(grade.params.x) > 0.5f)
                return;
            grade.grade    = hlslpp::float4(component.tint, component.saturation);
            grade.params.x = 1.0f;
        });
        if(float(grade.params.x) > 0.5f) {
            u32 count = 0;
            registry.View<TransformComponent, SurfaceGradeVolumeComponent>().each(
                [&](entt::entity, const TransformComponent& transform, const SurfaceGradeVolumeComponent& volume) {
                    if(volume.radius <= 0.0f || volume.strength <= 0.0f)
                        return;
                    if(count < Tsukino::Renderer::MAX_SURFACE_GRADE_VOLUMES) {
                        const hlslpp::float3 center = transform.worldMatrix[3].xyz;
                        grade.spheres[count]        = hlslpp::float4(center, volume.radius);
                        grade.sphereParams[count]   = hlslpp::float4(volume.softness, volume.strength, 0.0f, 0.0f);
                    }
                    ++count;
                });
            if(count > Tsukino::Renderer::MAX_SURFACE_GRADE_VOLUMES && !m_surfaceGradeOverflowWarned) {
                Tsukino::Core::Log::Warn("LightSystem: " + std::to_string(count) + " surface grade volumes exceed the limit ("
                                         + std::to_string(Tsukino::Renderer::MAX_SURFACE_GRADE_VOLUMES) + "). Extra volumes are ignored.");
                m_surfaceGradeOverflowWarned = true;
            }
            grade.params.y = static_cast<float>(std::min(count, Tsukino::Renderer::MAX_SURFACE_GRADE_VOLUMES));
        }
        registry.View<SurfaceGradeMaskComponent>().each([&](entt::entity, const SurfaceGradeMaskComponent& component) {
            if(mask.IsValid() || float(component.size.x) <= 0.0f || float(component.size.y) <= 0.0f)
                return;
            mask           = component.texture;
            grade.maskRect = hlslpp::float4(component.origin, hlslpp::float2(1.0f, 1.0f) / component.size);
        });
        ctx->renderer->GetLighting().SetSurfaceGrade(grade, mask);
    }
}    // namespace Tsukino::BuiltIn::ECS
