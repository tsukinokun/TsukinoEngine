//----------------------------------------------------------------------------
//! @file   SpriteImage.hpp
//! @brief  スプライトが描く画像の大きさの調べ方
//! @detail 画像はファイルのアセットか、実行中に作ったテクスチャのどちらかです。
//!         描画と当たり判定で大きさが食い違わないよう、ここ1か所で調べます。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/EngineIntegration/EngineContext.hpp>

#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>

#include <Tsukino/Renderer/Renderer.hpp>
#include <Tsukino/Renderer/RenderResources.hpp>

#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureAsset.hpp>

#include <hlsl++.h>

#include <memory>

// 名前空間 : Tsukino::BuiltIn::ECS
namespace Tsukino::BuiltIn::ECS {

    //! スプライトが描く画像の大きさを取得します。
    //! @param  [in]  context エンジンコンテキスト
    //! @param  [in]  sprite  調べるスプライト
    //! @param  [out] size    画像の大きさ（ピクセル）
    //! @return 描ける画像があれば true
    inline bool TryGetSpriteImageSize(Tsukino::EngineIntegration::EngineContext& context, const SpriteComponent& sprite, hlslpp::float2& size) {
        if(sprite.texture.IsValid()) {
            u32 width = 0, height = 0;
            if(!context.renderer || !context.renderer->GetResources().TryGetTextureSize(sprite.texture, width, height))
                return false;
            size = hlslpp::float2(static_cast<float>(width), static_cast<float>(height));
            return true;
        }
        const auto asset = std::static_pointer_cast<Tsukino::Asset::TextureAsset>(context.assetManager->Get(sprite.textureHandle));
        if(!asset)
            return false;
        size = hlslpp::float2(static_cast<float>(asset->width), static_cast<float>(asset->height));
        return true;
    }

}    // namespace Tsukino::BuiltIn::ECS
