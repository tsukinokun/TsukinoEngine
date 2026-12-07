//--------------------------------------------------------------
//! @file   SurfaceGrade.sh
//! @brief  表面の色（アルベド）の補正
//! @note   定数（C++ の CBufferSurfaceGrade）は vec4 の配列 u_surfaceGrade
//--------------------------------------------------------------
#ifndef TSUKINO_SURFACE_GRADE_SH
#define TSUKINO_SURFACE_GRADE_SH

#define TSUKINO_MAX_SURFACE_GRADE_VOLUMES 32
#define TSUKINO_SURFACE_GRADE_VEC4_COUNT 67    // sizeof(CBufferSurfaceGrade) / 16

#include "TextureStages.sh"

SAMPLER2D(s_surfaceGradeMask, STAGE_SURFACE_GRADE_MASK);    // r: 元の色へ戻す割合（上から見た絵）

uniform vec4 u_surfaceGrade[TSUKINO_SURFACE_GRADE_VEC4_COUNT];

#define surfaceGradeColor            u_surfaceGrade[0]         // xyz: 掛ける色, w: 彩度
#define surfaceGradeParams           u_surfaceGrade[1]         // x: 有効, y: 球の数, z: 戻す割合の絵が有効
#define surfaceGradeSphere(_i)       u_surfaceGrade[2 + (_i)]    // xyz: 中心, w: 半径
#define surfaceGradeSphereParams(_i) u_surfaceGrade[2 + TSUKINO_MAX_SURFACE_GRADE_VOLUMES + (_i)]    // x: ぼかし幅, y: 戻す割合
#define surfaceGradeMaskRect         u_surfaceGrade[2 + 2 * TSUKINO_MAX_SURFACE_GRADE_VOLUMES]           // xy: 絵の左奥の XZ, zw: 1 / 大きさ

//--------------------------------------------------------------
//! @brief  表面の色を補正する
//! @param  albedo   [in] 元の色
//! @param  worldPos [in] ワールド座標
//! @return 補正した色
//--------------------------------------------------------------
vec3 ApplySurfaceGrade(vec3 albedo, vec3 worldPos)
{
    if(surfaceGradeParams.x < 0.5)
        return albedo;

    // 球ごとの「戻しきれずに残る割合」を掛け合わせると、重なった所に継ぎ目が出ない
    float faded = 1.0;
    int   count = int(surfaceGradeParams.y + 0.5);
    for(int i = 0; i < TSUKINO_MAX_SURFACE_GRADE_VOLUMES; ++i) {
        if(i >= count)
            break;
        vec4  sphere = surfaceGradeSphere(i);
        vec4  params = surfaceGradeSphereParams(i);
        float inside = 1.0 - smoothstep(sphere.w - max(params.x, 1e-3), sphere.w, distance(worldPos, sphere.xyz));
        faded *= 1.0 - inside * saturate(params.y);
    }

    if(surfaceGradeParams.z > 0.5) {
        vec2 uv = (worldPos.xz - surfaceGradeMaskRect.xy) * surfaceGradeMaskRect.zw;
        if(all(greaterThanEqual(uv, vec2_splat(0.0))) && all(lessThanEqual(uv, vec2_splat(1.0))))
            faded *= 1.0 - texture2DLod(s_surfaceGradeMask, uv, 0.0).r;
    }

    float luma   = dot(albedo, vec3(0.2126, 0.7152, 0.0722));
    vec3  graded = mix(vec3_splat(luma), albedo, vec3_splat(surfaceGradeColor.w)) * surfaceGradeColor.rgb;
    return mix(albedo, graded, vec3_splat(faded));
}

#endif    // TSUKINO_SURFACE_GRADE_SH
