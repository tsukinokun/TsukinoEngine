//----------------------------------------------------------------------------
//! @file   TonemapPass.cpp
//! @brief  bgfx 版のトーンマップパスの実装
//----------------------------------------------------------------------------
#include "TonemapPass.hpp"
#include "FullscreenPass.hpp"

#include <Tsukino/Renderer/Bgfx/GraphicsContext.hpp>

#include <Tsukino/Core/Log.hpp>

// 名前空間 : Tsukino::Renderer
namespace Tsukino::Renderer {

    //------------------------------------------------------------------------
    //! プログラムとサンプラーを破棄します。
    //------------------------------------------------------------------------
    TonemapPass::~TonemapPass() {
        if(!GraphicsContext::IsBgfxAlive())
            return;
        if(bgfx::isValid(m_program))
            bgfx::destroy(m_program);
        if(bgfx::isValid(m_hdrSampler))
            bgfx::destroy(m_hdrSampler);
        if(bgfx::isValid(m_params))
            bgfx::destroy(m_params);
    }

    //------------------------------------------------------------------------
    //! プログラムとサンプラーを作成します。
    //------------------------------------------------------------------------
    bool TonemapPass::Initialize(const FullscreenPass& fullscreenPass, const Tsukino::Asset::ShaderAsset* ps) {
        m_fullscreenPass = &fullscreenPass;
        m_program        = fullscreenPass.CreateProgram(ps);
        m_hdrSampler     = bgfx::createUniform("s_hdr", bgfx::UniformType::Sampler);
        m_params         = bgfx::createUniform("u_tonemapParams", bgfx::UniformType::Vec4);
        if(!bgfx::isValid(m_program)) {
            Tsukino::Core::Log::Error("TonemapPass: The tonemap shader is not a bgfx shader; the 3D scene is not shown.");
            return false;
        }
        return true;
    }

    //------------------------------------------------------------------------
    //! HDR のテクスチャをトーンマップして描きます。
    //------------------------------------------------------------------------
    void TonemapPass::Execute(bgfx::ViewId view, bgfx::TextureHandle hdr, u32 width, u32 height) const {
        if(!m_fullscreenPass || !bgfx::isValid(m_program) || !bgfx::isValid(hdr) || width == 0 || height == 0)
            return;

        // 線形で読む。内部解像度を下げているときは、ここで画面の大きさへ引き伸ばす
        bgfx::setTexture(0, m_hdrSampler, hdr, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
        const float params[4] = {1.0f / static_cast<float>(width), 1.0f / static_cast<float>(height), m_antiAliasing ? 1.0f : 0.0f, 0.0f};
        bgfx::setUniform(m_params, params);
        m_fullscreenPass->Submit(view, m_program, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
    }

}    // namespace Tsukino::Renderer
