$input v_texcoord0

//--------------------------------------------------------------
//! @file   Tonemap.ps.sc
//! @brief  HDR の描画結果をトーンマップしてバックバッファへ書くピクセルシェーダー
//--------------------------------------------------------------
#include <bgfx_shader.sh>
#include "Tonemap.sh"

SAMPLER2D(s_hdr, 0);

uniform vec4 u_tonemapParams;    // xy: s_hdr の1ピクセルの大きさ（UV）、z: 輪郭をならすか（FXAA）

//--------------------------------------------------------------
//! @brief  トーンマップした後の色を読む
//--------------------------------------------------------------
vec3 DisplayColor(vec2 uv)
{
    return TonemapToDisplay(texture2DLod(s_hdr, uv, 0.0).rgb);
}

//--------------------------------------------------------------
//! @brief  目に感じる明るさ（線形の色を sRGB に近い曲線へ直してから測る）
//--------------------------------------------------------------
float PerceivedLuma(vec3 color)
{
    return sqrt(dot(color, vec3(0.299, 0.587, 0.114)));
}

//--------------------------------------------------------------
//! @brief  明るさの段差（輪郭）に沿って周りの画素と混ぜ、ギザギザをならす（FXAA）
//! @note   HDR のまま混ぜると明るい側だけが勝つので、周りの画素もトーンマップしてから比べて混ぜる
//--------------------------------------------------------------
vec3 AntiAliasedColor(vec2 uv, vec2 texel)
{
    const float kEdgeMin  = 0.05;          // これより小さい段差は輪郭とみなさない
    const float kEdgeRate = 0.15;          // 明るさに対する段差の割合の下限
    const float kSpanMax  = 8.0;           // 輪郭に沿ってたどる長さの上限（ピクセル）

    vec3  middle = DisplayColor(uv);
    float lumaM  = PerceivedLuma(middle);
    float lumaNW = PerceivedLuma(DisplayColor(uv + vec2(-0.5, -0.5) * texel));
    float lumaNE = PerceivedLuma(DisplayColor(uv + vec2(0.5, -0.5) * texel));
    float lumaSW = PerceivedLuma(DisplayColor(uv + vec2(-0.5, 0.5) * texel));
    float lumaSE = PerceivedLuma(DisplayColor(uv + vec2(0.5, 0.5) * texel));

    float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
    float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
    if(lumaMax - lumaMin < max(kEdgeMin, lumaMax * kEdgeRate))
        return middle;

    // 段差に沿う向き。縦横に近い輪郭ほど、遠くまでたどって混ぜる
    vec2  dir     = vec2((lumaSW + lumaSE) - (lumaNW + lumaNE), (lumaNW + lumaSW) - (lumaNE + lumaSE));
    float reduce  = max((lumaNW + lumaNE + lumaSW + lumaSE) * 0.03125, 0.0078125);
    float stretch = 1.0 / (min(abs(dir.x), abs(dir.y)) + reduce);
    dir           = clamp(dir * stretch, vec2_splat(-kSpanMax), vec2_splat(kSpanMax)) * texel;

    vec3  inner = 0.5 * (DisplayColor(uv - dir * 0.16667) + DisplayColor(uv + dir * 0.16667));
    vec3  outer = inner * 0.5 + 0.25 * (DisplayColor(uv - dir * 0.5) + DisplayColor(uv + dir * 0.5));
    float lumaO = PerceivedLuma(outer);

    // 遠くまでたどって別の物の色を拾ったときは、近い方だけを使う
    return (lumaO < lumaMin || lumaO > lumaMax) ? inner : outer;
}

void main()
{
    vec2 uv       = vec2(v_texcoord0.x, 1.0 - v_texcoord0.y);
    vec3 color    = (u_tonemapParams.z > 0.5) ? AntiAliasedColor(uv, u_tonemapParams.xy) : DisplayColor(uv);
    gl_FragColor  = vec4(color, 1.0);
}
