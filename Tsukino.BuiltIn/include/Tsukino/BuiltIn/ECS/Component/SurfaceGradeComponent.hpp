//----------------------------------------------------------------------------
//! @file   SurfaceGradeComponent.hpp
//! @brief  物の表面の色をシーン全体で褪せさせ、球の中や絵の白い所だけ元へ戻すコンポーネント
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Renderer/GpuHandles.hpp>

#include <hlsl++.h>

// 名前空間 : Tsukino::BuiltIn::ECS
namespace Tsukino::BuiltIn::ECS {

    //! シーン全体の、表面の色（アルベド）の補正です。
    //! @note   ライティングの前の色に掛かるので、光の色・発光・影はそのまま残る。
    //!         PBR のマテリアルだけに掛かる。Unlit と Toon の物には掛からないので、
    //!         褪せさせたくない物（コマ・目印など）はそのどちらかにする。
    //!         シーンに複数あっても最初の1つだけが使われる。LightSystem が Renderer へ渡す
    struct SurfaceGradeComponent {
        bool           enabled    = true;                                // false なら何も変わらない
        float          saturation = 1.0f;                                // 彩度（0 で白黒、1 で元のまま）
        hlslpp::float3 tint       = hlslpp::float3(1.0f, 1.0f, 1.0f);    // 彩度を変えた後に掛ける色（セピアなど）
    };

    //! SurfaceGradeComponent の補正を打ち消して、元の色へ戻す球です。
    //! @note   中心は同じエンティティの TransformComponent の位置。重なった所はなめらかにつながる。
    //!         同時に使えるのは Renderer::MAX_SURFACE_GRADE_VOLUMES 個まで
    struct SurfaceGradeVolumeComponent {
        float radius   = 0.0f;    // 半径（0 なら無効）
        float softness = 1.0f;    // 境界をなめらかに切り替える幅（内側へ向かって）
        float strength = 1.0f;    // 戻す割合（0〜1）
    };

    //! SurfaceGradeComponent の補正を打ち消す割合を、上から見た絵で指定します。
    //! @note   絵は RenderResources::CreateTexture() で作り（赤が 0 で褪せたまま、255 で元の色。R8 など）、
    //!         UpdateTexture() で書き換える。作った側が破棄すること。数の上限が無いので、広い地面に向く。
    //!         シーンに複数あっても最初の1つだけが使われる。球とは一緒に使える
    struct SurfaceGradeMaskComponent {
        Tsukino::Renderer::TextureHandle texture;                                  // 戻す割合の絵
        hlslpp::float2                   origin = hlslpp::float2(0.0f, 0.0f);    // 絵の左上の画素に当たる、ワールドの XZ の最小
        hlslpp::float2                   size   = hlslpp::float2(0.0f, 0.0f);    // 絵が覆う XZ の大きさ（右が +X、下が +Z）
    };
}    // namespace Tsukino::BuiltIn::ECS
