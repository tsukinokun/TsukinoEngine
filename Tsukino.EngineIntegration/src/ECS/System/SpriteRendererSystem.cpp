//-------------------------------------------------------------
//! @file   SpriteRendererSystem.cpp
//! @brief  SpriteRenderSystemクラスの実装
//! @author 山﨑愛
//-------------------------------------------------------------
#include <Tsukino/EngineIntegration/ECS/System/SpriteRendererSystem.hpp>
#include "SpriteImage.hpp"

#include <Tsukino/EngineIntegration/EngineContext.hpp>

#include <Tsukino/BuiltIn/BuiltInAssets.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Transform/TransformUtility.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UICanvas.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UICanvasGroupUtility.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UIClipUtility.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UIRectUtility.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UIVisibilityUtility.hpp>

#include <Tsukino/Renderer/Renderer.hpp>
#include <Tsukino/Renderer/DrawCommand.hpp>
#include <Tsukino/Renderer/Material.hpp>

#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureAsset.hpp>
#include <Tsukino/Engine/Asset/Shader/ShaderAsset.hpp>

#include <Tsukino/GraphicsCommon/Mesh/PrimitiveType.hpp>

#include <hlsl++.h>
#include <entt/entt.hpp>

#include <algorithm>
#include <cmath>

// 名前空間 : Tsukino::BuiltIn::ECS
namespace Tsukino::BuiltIn::ECS {
    //-------------------------------------------------------------
    //! @brief システムの更新
    //-------------------------------------------------------------
    void SpriteRenderSystem::Update(Tsukino::ECS::Registry& registry, float deltaTime) {
        // RegistryにセットされたEngineContextのポインタを取得
        Tsukino::EngineIntegration::EngineContext* ctx = registry.GetContext<Tsukino::EngineIntegration::EngineContext*>();
        if(!ctx || !ctx->renderer)
            return;

        // 初回のみパイプラインを取得・生成する（Screen/World × Alpha/Additiveの4本）
        if(!m_pipelineCache || !m_additivePipelineCache || !m_worldPipelineCache || !m_worldAdditivePipelineCache) {
            std::shared_ptr<Tsukino::Asset::ShaderAsset> vsAsset =
                std::static_pointer_cast<Tsukino::Asset::ShaderAsset>(ctx->assetManager->Get(ctx->builtinAssets->shaders.spriteVS));

            std::shared_ptr<Tsukino::Asset::ShaderAsset> psAsset =
                std::static_pointer_cast<Tsukino::Asset::ShaderAsset>(ctx->assetManager->Get(ctx->builtinAssets->shaders.spritePS));

            std::shared_ptr<Tsukino::Asset::ShaderAsset> worldVsAsset =
                std::static_pointer_cast<Tsukino::Asset::ShaderAsset>(ctx->assetManager->Get(ctx->builtinAssets->shaders.spriteWorldVS));

            // シェーダーアセットが両方とも有効なら
            if(vsAsset && psAsset) {
                //-------------------------------------------------------------
                // 生レイアウト配列を削除し、VertexFormat::Sprite を指定
                //-------------------------------------------------------------
                m_pipelineCache =
                    ctx->renderer->GetResources().GetPipelineFactory()->Create(*vsAsset,
                                                                               *psAsset,
                                                                               Tsukino::GraphicsCommon::VertexFormat::Sprite,    // 頂点フォーマットを指定
                                                                               Tsukino::Renderer::DepthMode::None,
                                                                               Tsukino::Renderer::BlendMode::Alpha);

                // 発光表現（EXP玉等）用。シェーダー自体はAlpha版と共通で、ブレンドステートだけ異なる
                m_additivePipelineCache = ctx->renderer->GetResources().GetPipelineFactory()->Create(*vsAsset,
                                                                                                     *psAsset,
                                                                                                     Tsukino::GraphicsCommon::VertexFormat::Sprite,
                                                                                                     Tsukino::Renderer::DepthMode::None,
                                                                                                     Tsukino::Renderer::BlendMode::Additive);
            }

            // ワールド空間ビルボード用（SpriteSpace::World）。頂点シェーダーがY反転を行わない
            // spriteWorldVSを使い、G-Bufferが書いた深度に対してReadOnlyでテストする
            // （自身は深度を書かない＝奥から手前への並び替えはしないが、alpha/additiveの
            //   薄いエフェクト用途では十分。他の不透明オブジェクトの手前/後ろの判定は正しく出る）
            if(worldVsAsset && psAsset) {
                m_worldPipelineCache = ctx->renderer->GetResources().GetPipelineFactory()->Create(*worldVsAsset,
                                                                                                  *psAsset,
                                                                                                  Tsukino::GraphicsCommon::VertexFormat::Sprite,
                                                                                                  Tsukino::Renderer::DepthMode::ReadOnly,
                                                                                                  Tsukino::Renderer::BlendMode::Alpha);

                m_worldAdditivePipelineCache = ctx->renderer->GetResources().GetPipelineFactory()->Create(*worldVsAsset,
                                                                                                          *psAsset,
                                                                                                          Tsukino::GraphicsCommon::VertexFormat::Sprite,
                                                                                                          Tsukino::Renderer::DepthMode::ReadOnly,
                                                                                                          Tsukino::Renderer::BlendMode::Additive);
            }
        }

        if(!m_pipelineCache || !m_additivePipelineCache || !m_worldPipelineCache || !m_worldAdditivePipelineCache)
            return;    // パイプラインが作れなければ描画しない

        //-------------------------------------------------------------
        // World空間スプライト（ビルボード）が主カメラを向くための回転を求めておく。
        // WorldAnchorSystemと同じ探し方でisPrimaryなCameraComponentを1つ取得し、
        // viewMatrixの逆行列から位置・回転を分解する（decomposePositionRotationは
        // CombatSystem.cppのボーン姿勢取得等で既に使われている手法と同じ）
        //-------------------------------------------------------------
        bool               hasCamera = false;
        hlslpp::quaternion cameraRotation(0.0f, 0.0f, 0.0f, 1.0f);
        {
            auto cameraView = registry.View<CameraComponent>();
            for(auto entity : cameraView) {
                const auto& camera = cameraView.get<CameraComponent>(entity);
                if(camera.isPrimary) {
                    hlslpp::float3 cameraPosition;    // ここでは使わない（回転だけ取り出す）
                    Tsukino::Core::Math::matrix::decomposePositionRotation(hlslpp::inverse(camera.viewMatrix), cameraPosition, cameraRotation);
                    hasCamera = true;
                    break;
                }
            }
        }

        // まずエンティティ情報を一時バッファに収集（確保済み容量は維持して使い回す）
        m_entries.clear();

        // アセットのハンドルから GPU のテクスチャを引く（引いた物は覚えておき、毎フレームのアセット検索を避ける）
        auto textureOf = [&](Tsukino::Asset::AssetHandle handleId) -> Tsukino::Renderer::TextureHandle {
            auto found = m_textureCache.find(handleId);
            if(found != m_textureCache.end())
                return found->second;
            Tsukino::Renderer::TextureHandle           texture{};
            Tsukino::Core::Ref<Tsukino::Asset::IAsset> asset = ctx->assetManager->Get(handleId);
            if(asset && asset->GetType() == Tsukino::Asset::AssetType::Texture)
                texture = ctx->renderer->GetResources().GetTexture(*std::static_pointer_cast<Tsukino::Asset::TextureAsset>(asset));
            m_textureCache[handleId] = texture;
            return texture;
        };
        // 実行中に作ったテクスチャが渡されていれば、アセットより優先する
        auto spriteTexture = [&](const SpriteComponent& sprite) { return sprite.texture.IsValid() ? sprite.texture : textureOf(sprite.textureHandle); };

        //-------------------------------------------------------------
        // 切り抜き（SpriteComponent::maskSource）の当て方を求める。
        // 描く四角（単位の四角。中心が原点、+y が画面の下）を画面へ写す行列 drawMatrix と、
        // マスクの四角を画面へ写す行列から、「描く四角の UV → マスクの UV」のアフィン変換を作る。
        // 回転・拡大があっても当たる。マスクが潰れていて逆行列が無いときは false（描かない）
        //-------------------------------------------------------------
        struct MaskShape {
            hlslpp::float4x4 matrix;    // マスクの四角を画面へ写す行列
            bool             valid = false;
        };
        auto resolveMask = [&](const SpriteComponent& sprite, Tsukino::Renderer::TextureHandle& outTexture) -> MaskShape {
            MaskShape                  shape;
            const Tsukino::ECS::Entity mask = sprite.maskSource;
            if(mask == entt::null || !registry.IsValid(mask) || !registry.HasComponent<TransformComponent>(mask)
               || !registry.HasComponent<SpriteComponent>(mask))
                return shape;
            const auto&    maskSprite = registry.GetComponent<SpriteComponent>(mask);
            hlslpp::float2 maskSize;
            if(!TryGetSpriteImageSize(*ctx, maskSprite, maskSize))
                return shape;
            const UIRectUtility::LocalRect maskRect = UIRectUtility::Resolve(registry, mask, maskSize);
            shape.matrix                            = UIRectUtility::ToMatrix(maskRect, registry.GetComponent<TransformComponent>(mask).worldMatrix);
            outTexture                              = spriteTexture(maskSprite);
            shape.valid                             = true;
            return shape;
        };
        auto applyMask = [](const MaskShape& shape, const hlslpp::float4x4& drawMatrix, Tsukino::Renderer::CBufferMaterial& data) -> bool {
            const float det = hlslpp::determinant(shape.matrix);
            if(std::abs(det) < 1.0e-12f)
                return false;
            // 行ベクトルの規約なので、描く四角 → 画面 → マスクの四角 の順に掛ける
            const hlslpp::float4x4 toMask = hlslpp::mul(drawMatrix, hlslpp::inverse(shape.matrix));
            const hlslpp::float4   origin = hlslpp::mul(hlslpp::float4(-0.5f, -0.5f, 0.0f, 1.0f), toMask);
            const hlslpp::float4   axisU  = toMask[0];
            const hlslpp::float4   axisV  = toMask[1];
            data.spriteMaskAxes           = hlslpp::float4(axisU.x, axisU.y, axisV.x, axisV.y);
            data.spriteMaskOrigin         = hlslpp::float4(float(origin.x) + 0.5f, float(origin.y) + 0.5f, 1.0f, 0.0f);
            return true;
        };

        // TransformComponent と SpriteComponent の両方を持つエンティティを取得
        auto view = registry.View<TransformComponent, SpriteComponent>();

        // 各エンティティから情報を抽出して描画コマンドを作成する
        view.each([&](entt::entity entity, const Tsukino::BuiltIn::ECS::TransformComponent& transform, const Tsukino::BuiltIn::ECS::SpriteComponent& sprite) {
            //-------------------------------------------------------------
            // スケールが潰れているスプライトは面積ゼロで、描いても1ピクセルも塗られない。
            // 敵の頭上HPバーは被弾していない間ずっと scale=0 で待機しているため、
            // 敵を大量に出すとここだけで敵数×2本の無駄なドローコールが積まれていた
            //-------------------------------------------------------------
            constexpr float kMinVisibleScale = 1.0e-4f;
            if(std::abs(transform.scale.x) < kMinVisibleScale || std::abs(transform.scale.y) < kMinVisibleScale)
                return;

            // World空間ビルボードは、主カメラが見つからないフレームは描きようがないのでスキップする
            // （Screen空間はカメラ不要のため対象外）
            if(sprite.space == Tsukino::BuiltIn::ECS::SpriteSpace::World && !hasCamera)
                return;

            // 塗りで割合が 0 なら1ピクセルも塗られないので、拡大率 0 と同じく積まない
            const bool isFill = sprite.fillMode != Tsukino::BuiltIn::ECS::SpriteFillMode::None;
            if(isFill && sprite.fillAmount <= 0.0f)
                return;

            hlslpp::float2 imageSize;
            if(!TryGetSpriteImageSize(*ctx, sprite, imageSize))
                return;

            const float texW = imageSize.x;
            const float texH = imageSize.y;

            // 画面空間で描く四角（UIRectComponent があればその四角、無ければ画像のピクセルの大きさ）
            const UIRectUtility::LocalRect screenRect = UIRectUtility::Resolve(registry, entity, hlslpp::float2(texW, texH));

            Tsukino::Renderer::DrawCommand cmd;

            // 自身と祖先の UICanvasGroupComponent の不透明度（画面空間のスプライトだけ）
            float groupAlpha = 1.0f;

            //-------------------------------------------------------------
            // 画面空間のスプライトは、祖先の UIClipComponent の枠で切り取る。
            // 枠と1ピクセルも重ならないもの（スクロールで枠の外へ出た行など）は積まない
            //-------------------------------------------------------------
            if(sprite.space == Tsukino::BuiltIn::ECS::SpriteSpace::Screen) {
                // 自身か祖先の UIVisibilityComponent で隠されている
                if(UIVisibilityUtility::IsHidden(registry, entity))
                    return;

                // 自身か祖先の UICanvasGroupComponent でほぼ透明なら積まない
                groupAlpha = UICanvasGroupUtility::GetAlpha(registry, entity);
                if(groupAlpha < UICanvasGroupUtility::kInvisibleAlpha)
                    return;

                UIClipUtility::ClipBounds clip;
                if(UIClipUtility::TryGetClipBounds(registry, entity, clip)) {
                    hlslpp::float2 boundsMin, boundsMax;
                    UIRectUtility::WorldBounds(transform.worldMatrix, screenRect, boundsMin, boundsMax);
                    if(!clip.Overlaps((boundsMin + boundsMax) * 0.5f, boundsMax - boundsMin))
                        return;

                    // 枠は UI の座標、シザーは画面のピクセルなので変換する
                    const UIClipUtility::ClipBounds pixel = GetUICanvas(registry).ToPixel(clip);
                    cmd.hasClipRect                       = true;
                    cmd.clipRect.left                     = static_cast<i32>(std::floor(pixel.left));
                    cmd.clipRect.top                      = static_cast<i32>(std::floor(pixel.top));
                    cmd.clipRect.right                    = static_cast<i32>(std::ceil(pixel.right));
                    cmd.clipRect.bottom                   = static_cast<i32>(std::ceil(pixel.bottom));
                }
            }

            if(sprite.space == Tsukino::BuiltIn::ECS::SpriteSpace::World) {
                //-------------------------------------------------------------
                // 主カメラを向くビルボード：エンティティ自身の回転は使わずカメラ回転で
                // 上書きするため、ワールド行列から「位置」と「スケール」だけを取り出して
                // 組み直す（FontRendererSystemと同じ取り出し方。基底ベクトルの長さがスケール、
                // 平行移動は行ベクトル規約なので4行目）
                //-------------------------------------------------------------
                const hlslpp::float3 worldPos = transform.worldMatrix[3].xyz;
                const float          scaleX   = hlslpp::length(hlslpp::float3(transform.worldMatrix[0].xyz));
                const float          scaleY   = hlslpp::length(hlslpp::float3(transform.worldMatrix[1].xyz));

                const auto scaleMatrix       = Tsukino::Core::Math::matrix::scale(texW * scaleX, texH * scaleY, 1.0f);
                const auto rotationMatrix    = Tsukino::Core::Math::matrix::fromQuaternion(cameraRotation);
                const auto translationMatrix = Tsukino::Core::Math::matrix::translate(worldPos);

                cmd.transform = hlslpp::mul(scaleMatrix, hlslpp::mul(rotationMatrix, translationMatrix));
            } else {
                //-------------------------------------------------------------
                // Screen空間：ワールド行列（= Scale * Rotation * Translation を親まで
                // 合成したもの）をそのまま使う。行ベクトル規約なので
                // 「描く四角の大きさとずれ -> ワールド行列」の順に適用する。
                //
                // 四角は UIRectComponent があればその大きさと基準点、無ければ
                // テクスチャの実ピクセルサイズで中心が Transform の位置。後者で
                // 親なし・回転なしのときは従来の
                //   mul(scale(texW * scale.x, texH * scale.y), translate(position))
                // と完全に一致する
                //-------------------------------------------------------------
                cmd.transform = UIRectUtility::ToMatrix(screenRect, transform.worldMatrix);
            }

            // メッシュの指定
            cmd.mesh = ctx->renderer->GetResources().GetPrimitiveMesh(Tsukino::GraphicsCommon::PrimitiveType::Quad);

            // マテリアルの構築（実体はキューが所有する）
            Tsukino::Renderer::Material& material = ctx->renderer->GetDrawQueue().AllocMaterial();

            // サンプラー設定
            material.SetSampler(sprite.sampling == SpriteSampling::Point ? Tsukino::GraphicsCommon::SamplerType::PointClamp
                                                                         : Tsukino::GraphicsCommon::SamplerType::LinearClamp);

            // テクスチャ設定
            material.SetTexture(spriteTexture(sprite));

            // 切り抜きの形（画面空間だけ）。マスクの画像は、スプライトが使わない AO の枠で渡す（Sprite.ps.sc の s_aoMap）
            MaskShape maskShape;
            if(sprite.space == Tsukino::BuiltIn::ECS::SpriteSpace::Screen) {
                Tsukino::Renderer::TextureHandle maskTexture{};
                maskShape = resolveMask(sprite, maskTexture);
                if(maskShape.valid)
                    material.SetTexture(Tsukino::Renderer::MaterialTextureSlot::AO, maskTexture);
            }

            // パイプライン設定（座標空間×合成方法の組み合わせで4通りから選ぶ）
            bool isWorld    = sprite.space == Tsukino::BuiltIn::ECS::SpriteSpace::World;
            bool isAdditive = sprite.blendMode == Tsukino::BuiltIn::ECS::SpriteBlendMode::Additive;
            if(isWorld)
                material.SetPipeline(isAdditive ? m_worldAdditivePipelineCache.get() : m_worldPipelineCache.get());
            else
                material.SetPipeline(isAdditive ? m_additivePipelineCache.get() : m_pipelineCache.get());

            // tintColorをu_material（CBufferMaterial::baseColor）経由でSprite.ps.scへ渡す
            Tsukino::Renderer::CBufferMaterial& materialData = ctx->renderer->GetDrawQueue().AllocMaterialData();
            materialData.baseColor                           = sprite.tintColor;
            materialData.baseColor.w                         = sprite.tintColor.w * groupAlpha;
            // 画像の一部だけを使う（9 スライスのときは、この後で1枚ずつ上書きする）
            materialData.spriteUv = hlslpp::float4(sprite.uvRect.xy, sprite.uvRect.zw - sprite.uvRect.xy);
            // 霧の掛け方（ワールド空間のときだけ効く）。加算は霧の色へ寄せず、光を弱める
            materialData.spriteFog = hlslpp::float4(isAdditive ? 1.0f : 0.0f, 0.0f, 0.0f, 0.0f);

            //-------------------------------------------------------------
            // 塗り（Sprite.ps.sc が塗らない部分の不透明度を 0 にする）。
            // x: 塗り方（0=全体, 1=円形, 2=左右, 3=上下）、y: 割合。
            // 円形は z: 開始角（度で持っているのでラジアンへ）、w: 向き。左右・上下は z: 逆の端から塗るか
            //-------------------------------------------------------------
            constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
            const float     amount    = std::clamp(sprite.fillAmount, 0.0f, 1.0f);
            switch(sprite.fillMode) {
            case Tsukino::BuiltIn::ECS::SpriteFillMode::Radial:
                materialData.spriteFill = hlslpp::float4(1.0f, amount, sprite.fillStartAngle * kDegToRad, sprite.fillClockwise ? 1.0f : -1.0f);
                break;
            case Tsukino::BuiltIn::ECS::SpriteFillMode::Horizontal:
                materialData.spriteFill = hlslpp::float4(2.0f, amount, sprite.fillReverse ? 1.0f : 0.0f, 0.0f);
                break;
            case Tsukino::BuiltIn::ECS::SpriteFillMode::Vertical:
                materialData.spriteFill = hlslpp::float4(3.0f, amount, sprite.fillReverse ? 1.0f : 0.0f, 0.0f);
                break;
            default:
                materialData.spriteFill = hlslpp::float4(0.0f, 1.0f, 0.0f, 1.0f);
                break;
            }

            cmd.material     = &material;
            cmd.materialData = &materialData;
            // World空間は深度を書かない3Dなので、フォグの後のRenderPass::Transparent（G-Bufferが書いた深度と前後判定はする。
            // フォグより前のWorldに置くと、奥の景色の距離ぶんの霧が上から掛かって背景によって消える。RenderPassの注記参照）、
            // Screen空間（HUD）は従来どおり深度無視で最前面に出すOverlay
            cmd.pass      = isWorld ? Tsukino::Renderer::RenderPass::Transparent : Tsukino::Renderer::RenderPass::Overlay;
            cmd.sortOrder = sprite.sortOrder;    // Overlayパス内でFontRendererSystemの文字と同じ軸で並ぶ

            //-------------------------------------------------------------
            // 9 スライス（画面空間のスプライトだけ。塗りとは併用しない）。
            // 全体の四角（cmd.transform が単位の四角を写す先）の中を 3×3 に分け、
            // 1枚ずつ「全体の中のどの範囲か」と「画像のどの範囲か」を決めて積む。
            // 単位の四角は中心が原点で、ローカルの +y が画面の下・画像の v が増える向き
            //-------------------------------------------------------------
            const bool hasSlice = !isWorld && !isFill
                                  && (sprite.sliceBorder.x > 0.0f || sprite.sliceBorder.y > 0.0f || sprite.sliceBorder.z > 0.0f || sprite.sliceBorder.w > 0.0f);
            if(!hasSlice) {
                if(maskShape.valid && !applyMask(maskShape, cmd.transform, materialData))
                    return;    // マスクが潰れていて形が無い
                m_entries.push_back({sprite.sortOrder, static_cast<std::uint32_t>(m_entries.size()), cmd});
                return;
            }

            // 描かれる全体の大きさ（UI の座標）。ワールド行列の基底の長さが拡大率
            const float drawW = std::abs(float(screenRect.size.x)) * hlslpp::length(hlslpp::float3(transform.worldMatrix[0].xyz));
            const float drawH = std::abs(float(screenRect.size.y)) * hlslpp::length(hlslpp::float3(transform.worldMatrix[1].xyz));
            if(drawW <= 0.0f || drawH <= 0.0f)
                return;

            //-------------------------------------------------------------
            // 帯の幅を「全体の何割か」にする。両側の帯が全体より太いときは、はみ出さないよう縮める
            //-------------------------------------------------------------
            const float sliceScale = std::max(sprite.sliceScale, 0.0f);
            auto        bands      = [&](float startPx, float endPx, float drawSize, float* outStart, float* outEnd) {
                float       a     = startPx * sliceScale / drawSize;
                float       b     = endPx * sliceScale / drawSize;
                const float total = a + b;
                if(total > 1.0f) {
                    a /= total;
                    b /= total;
                }
                *outStart = a;
                *outEnd   = b;
            };
            float left = 0.0f, right = 0.0f, top = 0.0f, bottom = 0.0f;
            bands(float(sprite.sliceBorder.x), float(sprite.sliceBorder.z), drawW, &left, &right);
            bands(float(sprite.sliceBorder.y), float(sprite.sliceBorder.w), drawH, &top, &bottom);

            // 3つの列・行の、全体の中での範囲（0〜1）と画像の中での範囲（0〜1）
            const float posX[4] = {0.0f, left, 1.0f - right, 1.0f};
            const float posY[4] = {0.0f, top, 1.0f - bottom, 1.0f};
            const float uvX[4]  = {0.0f, std::min(float(sprite.sliceBorder.x) / texW, 1.0f), std::max(1.0f - float(sprite.sliceBorder.z) / texW, 0.0f), 1.0f};
            const float uvY[4]  = {0.0f, std::min(float(sprite.sliceBorder.y) / texH, 1.0f), std::max(1.0f - float(sprite.sliceBorder.w) / texH, 0.0f), 1.0f};

            for(int row = 0; row < 3; ++row) {
                for(int column = 0; column < 3; ++column) {
                    const float w = posX[column + 1] - posX[column];
                    const float h = posY[row + 1] - posY[row];
                    if(w <= 0.0f || h <= 0.0f)
                        continue;

                    // 単位の四角を、全体の中のこの範囲へ縮めて動かしてから、全体の行列で写す
                    const float centerX     = (posX[column] + posX[column + 1]) * 0.5f - 0.5f;
                    const float centerY     = (posY[row] + posY[row + 1]) * 0.5f - 0.5f;
                    const auto  pieceMatrix = hlslpp::mul(Tsukino::Core::Math::matrix::scale(w, h, 1.0f),
                                                          Tsukino::Core::Math::matrix::translate(hlslpp::float3(centerX, centerY, 0.0f)));

                    Tsukino::Renderer::CBufferMaterial& pieceData = ctx->renderer->GetDrawQueue().AllocMaterialData();
                    pieceData                                     = materialData;
                    pieceData.spriteUv = hlslpp::float4(uvX[column], uvY[row], uvX[column + 1] - uvX[column], uvY[row + 1] - uvY[row]);

                    Tsukino::Renderer::DrawCommand piece = cmd;
                    piece.transform                      = hlslpp::mul(pieceMatrix, cmd.transform);
                    piece.materialData                   = &pieceData;
                    if(maskShape.valid && !applyMask(maskShape, piece.transform, pieceData))
                        continue;    // マスクが潰れていて形が無い
                    m_entries.push_back({sprite.sortOrder, static_cast<std::uint32_t>(m_entries.size()), piece});
                }
            }
        });

        // sortOrderで昇順ソート
        // （stable_sortにはしない。DrawCommandが16バイト境界を要求するため、
        //   一時バッファを使うstable_sortはaligned_storageの拡張アライメント検査に引っかかる。
        //   代わりに積んだ順を第2のキーにする。無いと、どこかでスプライトの数が変わるたびに
        //   同じsortOrderのもの同士の前後が入れ替わり、重なった所がちらつく）
        //
        // RendererがsortOrderで並べ替えるのはOverlayパスだけで、World空間スプライト
        // （SpriteSpace::World → RenderPass::Transparent）は積んだ順にそのまま実行される。
        // つまりここのソートはWorld空間スプライト同士の前後を決める唯一の手段であり、
        // Overlay側で二重になっても消してはならない
        std::sort(m_entries.begin(), m_entries.end(), [](const SpriteEntry& a, const SpriteEntry& b) {
            return (a.sortOrder != b.sortOrder) ? a.sortOrder < b.sortOrder : a.sequence < b.sequence;
        });
        // ソート済みの順でpush
        for(auto& e : m_entries) {
            ctx->renderer->GetDrawQueue().Push(e.cmd);
        }
    }
}    // namespace Tsukino::BuiltIn::ECS
