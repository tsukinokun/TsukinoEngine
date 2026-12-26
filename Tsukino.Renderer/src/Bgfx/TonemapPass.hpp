//----------------------------------------------------------------------------
//! @file   TonemapPass.hpp
//! @brief  bgfx 版のトーンマップパス（Renderer の内部用）
//! @detail HDR バッファをトーンマップして、バックバッファへ書きます。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/typedef.hpp>

#include <bgfx/bgfx.h>

// 前方宣言
namespace Tsukino::Asset {
    class ShaderAsset;
}

// 名前空間 : Tsukino::Renderer
namespace Tsukino::Renderer {
    class FullscreenPass;    // 前方宣言

    //------------------------------------------------------------------------
    //! トーンマップパスです（bgfx 版）。
    //------------------------------------------------------------------------
    class TonemapPass {
    public:
        //! プログラムとサンプラーを破棄します。
        ~TonemapPass();

        //! プログラムとサンプラーを作成します。
        //! @param  [in] fullscreenPass フルスクリーン三角形の描画（このクラスより長生きする）
        //! @param  [in] ps             トーンマップのピクセルシェーダー（Tonemap.ps。bgfx の形式）
        //! @return true: 作成成功
        [[nodiscard]]
        bool Initialize(const FullscreenPass& fullscreenPass, const Tsukino::Asset::ShaderAsset* ps);

        //! HDR のテクスチャをトーンマップして描きます。
        //! @param  [in] view    描く先のビュー（バックバッファ）
        //! @param  [in] hdr     HDR のテクスチャ
        //! @param  [in] width   hdr の幅（ピクセル）
        //! @param  [in] height  hdr の高さ（ピクセル）
        void Execute(bgfx::ViewId view, bgfx::TextureHandle hdr, u32 width, u32 height) const;

        //! 輪郭のギザギザをならす（FXAA）かを設定します。
        //! @param  [in] enabled true: ならす
        void SetAntiAliasing(bool enabled) noexcept { m_antiAliasing = enabled; }

    private:
        const FullscreenPass* m_fullscreenPass = nullptr;                // フルスクリーン三角形（借りている）
        bgfx::ProgramHandle   m_program        = BGFX_INVALID_HANDLE;    // トーンマップのプログラム
        bgfx::UniformHandle   m_hdrSampler     = BGFX_INVALID_HANDLE;    // s_hdr
        bgfx::UniformHandle   m_params         = BGFX_INVALID_HANDLE;    // u_tonemapParams（1ピクセルの大きさと、ならすか）
        bool                  m_antiAliasing   = false;                  // 輪郭のギザギザをならすか
    };

}    // namespace Tsukino::Renderer
