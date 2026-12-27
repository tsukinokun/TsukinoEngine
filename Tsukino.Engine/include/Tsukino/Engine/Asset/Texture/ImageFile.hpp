//----------------------------------------------------------------------------
//! @file   ImageFile.hpp
//! @brief  画像ファイルの画素を CPU で読む
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/Path.hpp>
#include <Tsukino/Core/typedef.hpp>

#include <vector>

// 名前空間 Tsukino::Asset
namespace Tsukino::Asset {

    //----------------------------------------------------------------------------
    //! CPU で扱う画像です。1ピクセル4バイト（R, G, B, A の順）で、色は sRGB のままです。
    //! RenderResources::CreateTexture に RGBA8_sRGB で渡せば、そのまま描けます。
    //----------------------------------------------------------------------------
    struct ImagePixels {
        u32             width  = 0;    //!< 幅（ピクセル）
        u32             height = 0;    //!< 高さ（ピクセル）
        std::vector<u8> pixels;        //!< 左上から行ごとに並べた画素（width × height × 4 バイト）
    };

    //! 画像ファイル（png / jpg / tga / bmp など）の画素を読みます。
    //! @param  [in]  path 画像ファイル
    //! @param  [out] out  読めた画像
    //! @return 読めたら true。失敗の理由はログに出る
    //! @note   AssetManager を通さないので、キャッシュは作られず、読んだ画像は呼んだ側だけが持つ。
    //!         スプライトやモデルに貼るだけなら LoadAsset を使うこと
    [[nodiscard]]
    bool LoadImagePixels(const Tsukino::Core::Path& path, ImagePixels& out);

    //! 画像の一部を切り出して、大きさを変えます（面積で平均するので、大きく縮めても模様がちらつかない）。
    //! @param  [in] source 元の画像
    //! @param  [in] x      切り出す四角の左端（ピクセル）
    //! @param  [in] y      切り出す四角の上端（ピクセル）
    //! @param  [in] width  切り出す四角の幅（ピクセル。画像からはみ出す分は切り詰める）
    //! @param  [in] height 切り出す四角の高さ（ピクセル。同上）
    //! @param  [in] newWidth  新しい幅
    //! @param  [in] newHeight 新しい高さ
    //! @return 大きさを変えた画像（切り出す四角が空なら透明）
    //! @note   拡大では画素が四角く見える。なめらかに拡大したいときは、元の大きさのままスプライトで引き伸ばす
    [[nodiscard]]
    ImagePixels ResizeImagePixels(const ImagePixels& source, u32 x, u32 y, u32 width, u32 height, u32 newWidth, u32 newHeight);

}    // namespace Tsukino::Asset
