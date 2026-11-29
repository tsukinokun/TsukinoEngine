//--------------------------------------------------------------
//! @file   BuiltInTextures.hpp
//! @brief  ビルトインテクスチャ集約クラスの宣言
//--------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/Asset/AssetHandle.hpp>

// 名前空間 : Tsukino::Asset
namespace Tsukino::Asset {
    class AssetManager;    // 前方宣言
}

// 名前空間 : Tsukino::BuiltIn
namespace Tsukino::BuiltIn {
    //--------------------------------------------------------------
    //! @class   BuiltInTextures
    //! @brief   ビルトインテクスチャ集約クラス
    //! @note    画面スプライトはテクスチャが無いと描かれないため、単色の板やボタンを
    //!          画像ファイル無しで出せるように白い画像を持つ。色は SpriteComponent::tintColor で付ける
    //--------------------------------------------------------------
    class BuiltInTextures {
    public:
        //--------------------------------------------------------------
        //! @brief ビルトインテクスチャを作ります。
        //! @param assetManager [in] アセットマネージャーへのポインタ
        //--------------------------------------------------------------
        void Initialize(Tsukino::Asset::AssetManager* assetManager);

        Tsukino::Asset::AssetHandle white;    // 白一色（4 x 4）。SpriteComponent::textureHandle に入れ、tintColor で色を付ける
    };
}    // namespace Tsukino::BuiltIn
