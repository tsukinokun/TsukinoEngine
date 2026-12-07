//--------------------------------------------------------------
//! @file   SceneHelpers.cpp
//! @brief  シーンを作るときの定型を1行で書くための関数の実装
//--------------------------------------------------------------
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/ECS/System/ScriptSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/PhysicsSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/TransformSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/CameraSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/ModelSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/LightSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/AudioSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/LifetimeSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/InteractionSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/ScrollViewSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/UISliderSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/UIToggleSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/UIButtonSoundSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/UITweenSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/FontRendererSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/SpriteRendererSystem.hpp>
#include <Tsukino/BuiltIn/BuiltInAssets.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/DirectionalLightComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/ModelComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CollisionComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/RigidbodyComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Audio/AudioAsset.hpp>
#include <Tsukino/Engine/Asset/Material/MaterialAsset.hpp>
#include <Tsukino/Engine/Asset/Model/ModelAsset.hpp>
#include <Tsukino/Engine/Asset/Util/AssetHandleGenerator.hpp>
#include <Tsukino/Audio/AudioManager.hpp>
#include <Tsukino/Core/Path.hpp>
#include <Tsukino/Core/Log.hpp>

#include <algorithm>
#include <memory>

// 名前空間 : Tsukino::EngineIntegration
namespace Tsukino::EngineIntegration {

    namespace {
        //! コンポーネントを取得します。無ければ付けます。
        template <typename T>
        T& GetOrAdd(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity) {
            return registry.HasComponent<T>(entity) ? registry.GetComponent<T>(entity) : registry.AddComponent<T>(entity);
        }
    }    // namespace

    //--------------------------------------------------------------
    //! @brief 3D ゲームに要る組み込みシステムを、正しい順番でまとめて登録します。
    //--------------------------------------------------------------
    void AddDefaultSystems(Tsukino::ECS::Scene& scene) {
        using namespace Tsukino::BuiltIn::ECS;
        // Script を物理より前に回すと、onUpdate で動かした Kinematic の位置が同じフレームの物理に効く。
        // 物理は Dynamic の位置を書き換えるので、ワールド行列を作る Transform より前（逆だと描画が1フレーム遅れる）
        scene.AddSystem(std::make_shared<ScriptSystem>(scene), -1);
        scene.AddSystem(std::make_shared<PhysicsSystem>(scene.GetEventBus()), 0);
        scene.AddSystem(std::make_shared<TransformSystem>(), 1);
        scene.AddSystem(std::make_shared<CameraSystem>(), 2);
        scene.AddSystem(std::make_shared<ModelSystem>(), 3);
        scene.AddSystem(std::make_shared<LightSystem>(), 4);
        scene.AddSystem(std::make_shared<AudioSystem>(), 5);
        scene.AddSystem(std::make_shared<LifetimeSystem>(), 6);
    }

    //--------------------------------------------------------------
    //! @brief 注視点を見るメインカメラを置きます。
    //--------------------------------------------------------------
    Tsukino::ECS::Entity AddCamera(Tsukino::ECS::Scene& scene, const hlslpp::float3& eye, const hlslpp::float3& target) {
        Tsukino::ECS::Registry& registry = scene.GetRegistry();
        Tsukino::ECS::Entity    camera   = scene.CreateEntity();

        registry.AddComponent<Tsukino::BuiltIn::ECS::TransformComponent>(camera).position = eye;
        auto& component        = registry.AddComponent<Tsukino::BuiltIn::ECS::CameraComponent>(camera);
        component.useLookAt    = true;
        component.lookAtTarget = target;
        component.isPrimary    = true;
        return camera;
    }

    //--------------------------------------------------------------
    //! @brief 影を落とすディレクショナルライトを置きます。
    //--------------------------------------------------------------
    Tsukino::ECS::Entity AddDirectionalLight(Tsukino::ECS::Scene& scene, const hlslpp::float3& direction, float intensity) {
        Tsukino::ECS::Entity light = scene.CreateEntity();
        auto& component            = scene.GetRegistry().AddComponent<Tsukino::BuiltIn::ECS::DirectionalLightComponent>(light);
        component.direction        = direction;
        component.color            = hlslpp::float3(1.0f, 1.0f, 1.0f);
        component.intensity        = intensity;
        component.castShadow       = true;
        return light;
    }

    //--------------------------------------------------------------
    //! @brief 基本図形を置きます。
    //--------------------------------------------------------------
    Tsukino::ECS::Entity CreatePrimitive(
        Tsukino::ECS::Scene& scene, PrimitiveShape shape, const hlslpp::float3& position, const hlslpp::float3& scale, PhysicsBody body) {
        Tsukino::ECS::Entity entity = scene.CreateEntity();

        auto& transform    = scene.GetRegistry().AddComponent<Tsukino::BuiltIn::ECS::TransformComponent>(entity);
        transform.position = position;
        transform.scale    = scale;

        AttachPrimitive(scene, entity, shape, body);
        return entity;
    }

    //--------------------------------------------------------------
    //! @brief 既にあるエンティティに、基本図形の見た目と物理を付けます。
    //--------------------------------------------------------------
    void AttachPrimitive(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, PrimitiveShape shape, PhysicsBody body) {
        using namespace Tsukino::BuiltIn::ECS;
        Tsukino::ECS::Registry& registry = scene.GetRegistry();
        EngineContext&          context  = GetEngineContext(scene);

        // Prefab から作ったエンティティには既に付いていることがあるので、あれば上書きする
        const hlslpp::float3 scale = GetOrAdd<TransformComponent>(registry, entity).scale;

        auto& model = GetOrAdd<ModelComponent>(registry, entity);
        switch(shape) {
            case PrimitiveShape::Cube:
                model.modelHandle = context.builtinAssets->models.cube;
                break;
            case PrimitiveShape::Plane:
                model.modelHandle = context.builtinAssets->models.plane;
                break;
            case PrimitiveShape::Sphere:
                model.modelHandle = context.builtinAssets->models.sphere;
                break;
        }

        if(body == PhysicsBody::None)
            return;

        // 当たり判定は Transform の scale を見ないので、ワールドでの半分の大きさを入れる
        auto& collision = GetOrAdd<CollisionComponent>(registry, entity);
        switch(shape) {
            case PrimitiveShape::Cube:
                collision.type   = ColliderType::Box;
                collision.extent = scale * 0.5f;
                break;
            case PrimitiveShape::Sphere: {
                const float radius = std::max({float(scale.x), float(scale.y), float(scale.z)}) * 0.5f;
                collision.type     = ColliderType::Sphere;
                collision.extent   = hlslpp::float3(radius, radius, radius);
                break;
            }
            case PrimitiveShape::Plane: {
                // 厚みの無い当たり判定は速い物がすり抜けるので、厚さ 1 の箱にして上面を平面に合わせる
                constexpr float kThickness = 1.0f;
                collision.type             = ColliderType::Box;
                collision.extent           = hlslpp::float3(float(scale.x) * 0.5f, kThickness * 0.5f, float(scale.z) * 0.5f);
                collision.offsetPosition   = hlslpp::float3(0.0f, -kThickness * 0.5f, 0.0f);
                break;
            }
        }

        auto& rigidbody = GetOrAdd<RigidbodyComponent>(registry, entity);
        switch(body) {
            case PhysicsBody::Static:
                rigidbody.type = RigidbodyType::Static;
                break;
            case PhysicsBody::Dynamic:
                rigidbody.type = RigidbodyType::Dynamic;
                break;
            case PhysicsBody::Kinematic:
                rigidbody.type = RigidbodyType::Kinematic;
                break;
            case PhysicsBody::None:
                break;
        }
    }

    //--------------------------------------------------------------
    //! @brief シーンのエンジンコンテキストを取得します。
    //--------------------------------------------------------------
    EngineContext& GetEngineContext(Tsukino::ECS::Scene& scene) {
        // GameSceneBase::Initialize が OnInitialize より前にレジストリへ入れている
        return *scene.GetRegistry().GetContext<EngineContext*>();
    }

    //--------------------------------------------------------------
    //! @brief アセットを読み込みます。
    //--------------------------------------------------------------
    Tsukino::Asset::AssetHandle LoadAsset(Tsukino::ECS::Scene& scene, const std::string& path) {
        return GetEngineContext(scene).assetManager->Load(Tsukino::Core::Path(path));
    }

    //----------------------------------------------------------------------------
    //! コードで作ったメッシュを、モデルのアセットとして登録します。
    //----------------------------------------------------------------------------
    Tsukino::Asset::AssetHandle CreateModelAsset(Tsukino::ECS::Scene&                         scene,
                                                 const std::string&                           name,
                                                 const Tsukino::GraphicsCommon::MeshData&     mesh,
                                                 const Tsukino::GraphicsCommon::MaterialData& material) {
        using namespace Tsukino::Asset;
        AssetManager& assets = *GetEngineContext(scene).assetManager;

        auto materialAsset  = std::make_shared<MaterialAsset>();
        materialAsset->data = material;
        if(!material.albedoMap.empty())
            materialAsset->albedoHandle = LoadAsset(scene, material.albedoMap);
        const AssetHandle materialHandle = AssetHandleGenerator::GenerateFromKey("tsukino.runtime|material|" + name);
        materialAsset->SetHandle(materialHandle);
        assets.RegisterAsset(materialHandle, materialAsset);

        auto model = std::make_shared<ModelAsset>();
        model->modelData.meshes.push_back(mesh);
        model->modelData.meshes.back().materialIndex = 0;
        model->modelData.materials.push_back(material);
        model->materialHandles.push_back(materialHandle);
        Tsukino::GraphicsCommon::NodeData node;
        node.name = name;
        node.meshIndices.push_back(0);
        model->modelData.nodes.push_back(node);
        const AssetHandle handle = AssetHandleGenerator::GenerateFromKey("tsukino.runtime|model|" + name);
        model->SetHandle(handle);
        assets.RegisterAsset(handle, model);
        return handle;
    }

    //----------------------------------------------------------------------------
    //! モデルを置きます。
    //----------------------------------------------------------------------------
    Tsukino::ECS::Entity
    CreateModel(Tsukino::ECS::Scene& scene, Tsukino::Asset::AssetHandle model, const hlslpp::float3& position, const hlslpp::float3& scale) {
        const Tsukino::ECS::Entity entity    = scene.CreateEntity();
        auto&                      transform = scene.GetRegistry().AddComponent<Tsukino::BuiltIn::ECS::TransformComponent>(entity);
        transform.position                   = position;
        transform.scale                      = scale;
        scene.GetRegistry().AddComponent<Tsukino::BuiltIn::ECS::ModelComponent>(entity).modelHandle = model;
        return entity;
    }

    //--------------------------------------------------------------
    //! @brief 読み込んだ音を鳴らします。
    //--------------------------------------------------------------
    bool PlayAudio(Tsukino::ECS::Scene& scene, Tsukino::Asset::AssetHandle sound, float volume, bool loop, u8 bus) {
        EngineContext& context = GetEngineContext(scene);
        const auto     audio   = std::dynamic_pointer_cast<Tsukino::Asset::AudioAsset>(context.assetManager->Get(sound));
        if(!audio) {
            Tsukino::Core::Log::Error("PlayAudio: the handle is not a loaded sound asset. Nothing is played.");
            return false;
        }
        context.audioManager->Play(*audio, loop, volume, bus);
        return true;
    }

    //--------------------------------------------------------------
    //! @brief 画面 UI に要る組み込みシステムを、正しい順番でまとめて登録します。
    //--------------------------------------------------------------
    void AddDefaultUISystems(Tsukino::ECS::Scene& scene) {
        using namespace Tsukino::BuiltIn::ECS;
        // マウスの重なり・クリックを最初に決める。読む側（スクロール・スライダー・音・トゥイーン・Script）はすべてこの後
        scene.AddSystem(std::make_shared<InteractionSystem>(), -6);
        // スクロールは Interaction の後・Transform の前（動かした中身を同じフレームに描くため）
        scene.AddSystem(std::make_shared<ScrollViewSystem>(), -5);
        scene.AddSystem(std::make_shared<UISliderSystem>(), -4);
        scene.AddSystem(std::make_shared<UIToggleSystem>(), -4);
        scene.AddSystem(std::make_shared<UIButtonSoundSystem>(), -4);
        // トゥイーンはボタンの押し込み（pressed）を読み、Transform の前に拡大率へ書く
        scene.AddSystem(std::make_shared<UITweenSystem>(), -3);
        // 描画のコマンド作りは Transform(1)・Camera(2) の後（UI の座標の対応は CameraSystem が書く）
        scene.AddSystem(std::make_shared<FontRendererSystem>(), 7);
        scene.AddSystem(std::make_shared<SpriteRenderSystem>(), 8);
    }

    //--------------------------------------------------------------
    //! @brief 画面 UI のカメラを置きます。
    //--------------------------------------------------------------
    Tsukino::ECS::Entity AddUICamera(Tsukino::ECS::Scene& scene, const hlslpp::float2& referenceResolution) {
        Tsukino::ECS::Registry& registry = scene.GetRegistry();
        Tsukino::ECS::Entity    camera   = scene.CreateEntity();

        registry.AddComponent<Tsukino::BuiltIn::ECS::TransformComponent>(camera).position = hlslpp::float3(0.0f, 0.0f, -1.0f);
        auto& component = registry.AddComponent<Tsukino::BuiltIn::ECS::CameraComponent>(camera);
        // CameraSystem は「メインでない正射影のカメラ」を UI のカメラとみなし、referenceResolution から UI の座標を決める
        component.projectionType      = Tsukino::BuiltIn::ECS::CameraComponent::ProjectionType::Orthographic;
        component.isPrimary           = false;
        component.referenceResolution = referenceResolution;
        return camera;
    }

    //--------------------------------------------------------------
    //! @brief 単色の四角を画面 UI に置きます。
    //--------------------------------------------------------------
    Tsukino::ECS::Entity CreateUIPanel(Tsukino::ECS::Scene&  scene,
                                       const hlslpp::float2& position,
                                       const hlslpp::float2& size,
                                       const hlslpp::float4& color,
                                       Tsukino::ECS::Entity  parent,
                                       int                   sortOrder,
                                       bool                  clickable) {
        Tsukino::ECS::Registry& registry = scene.GetRegistry();
        Tsukino::ECS::Entity    entity   = scene.CreateEntity();

        auto& transform    = registry.AddComponent<Tsukino::BuiltIn::ECS::TransformComponent>(entity);
        transform.position = hlslpp::float3(float(position.x), float(position.y), 0.0f);
        transform.parent   = parent;
        transform.dirty    = true;

        // 左上を基準点にして、子の位置も「親の左上からのずれ」で書けるようにする
        auto& rect = registry.AddComponent<Tsukino::BuiltIn::ECS::UIRectComponent>(entity);
        rect.size  = size;
        rect.pivot = hlslpp::float2(0.0f, 0.0f);

        auto& sprite         = registry.AddComponent<Tsukino::BuiltIn::ECS::SpriteComponent>(entity);
        sprite.textureHandle = GetEngineContext(scene).builtinAssets->textures.white;
        sprite.tintColor     = color;
        sprite.sortOrder     = sortOrder;

        if(clickable)
            registry.AddComponent<Tsukino::BuiltIn::ECS::PointerTargetComponent>(entity);
        return entity;
    }

    //--------------------------------------------------------------
    //! @brief 文字を画面 UI に置きます。
    //--------------------------------------------------------------
    Tsukino::ECS::Entity CreateUIText(Tsukino::ECS::Scene&  scene,
                                      const std::string&    text,
                                      const hlslpp::float2& position,
                                      const hlslpp::float4& color,
                                      Tsukino::ECS::Entity  parent,
                                      int                   sortOrder,
                                      const hlslpp::float2& boxSize,
                                      float                 scale) {
        Tsukino::ECS::Registry& registry = scene.GetRegistry();
        Tsukino::ECS::Entity    entity   = scene.CreateEntity();

        auto& transform    = registry.AddComponent<Tsukino::BuiltIn::ECS::TransformComponent>(entity);
        transform.position = hlslpp::float3(float(position.x), float(position.y), 0.0f);
        transform.parent   = parent;
        transform.dirty    = true;

        auto& font     = registry.AddComponent<Tsukino::BuiltIn::ECS::FontComponent>(entity);
        font.text      = text;
        font.color     = color;
        font.sortOrder = sortOrder;
        font.scale     = scale;

        // 四角があると、揃えは四角の中・折り返しは四角の幅になる（UIRectComponent の注記）
        if(float(boxSize.x) > 0.0f && float(boxSize.y) > 0.0f) {
            auto& rect           = registry.AddComponent<Tsukino::BuiltIn::ECS::UIRectComponent>(entity);
            rect.size            = boxSize;
            rect.pivot           = hlslpp::float2(0.0f, 0.0f);
            font.horizontalAlign = Tsukino::BuiltIn::ECS::HorizontalAlign::Center;
            font.verticalAlign   = Tsukino::BuiltIn::ECS::VerticalAlign::Middle;
        }
        return entity;
    }
}    // namespace Tsukino::EngineIntegration
