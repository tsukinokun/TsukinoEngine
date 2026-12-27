//-------------------------------------------------------------
//! @file   FontComponent.hpp
//! @brief  FontComponentクラスの宣言
//! @author 山﨑愛
//-------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/Asset/AssetRef.hpp>

#include <hlsl++.h>
#include <cstdint>
#include <string>
// 名前空間 : Tsukino::BuiltIn::ECS
namespace Tsukino::BuiltIn::ECS {
    //-------------------------------------------------------------
    //! @enum   HorizontalAlign
    //! @brief  テキストの水平方向の基準位置
    //-------------------------------------------------------------
    enum class HorizontalAlign : std::uint8_t {
        Left = 0,    // 描画位置が文字列の左端
        Center,      // 描画位置が文字列の中央
        Right,       // 描画位置が文字列の右端
    };

    //-------------------------------------------------------------
    //! @enum   VerticalAlign
    //! @brief  テキストの垂直方向の基準位置
    //-------------------------------------------------------------
    enum class VerticalAlign : std::uint8_t {
        Top = 0,    // 描画位置が文字列の上端
        Middle,     // 描画位置が文字列の中央
        Bottom,     // 描画位置が文字列の下端
    };

    //-------------------------------------------------------------
    //! @struct FontComponent
    //! @brief  フォント描画に必要な情報を管理するコンポ
    //! @note   文字の大きさは scale × ワールドの拡大率（TransformComponent::scale.x を親まで合成したもの。
    //!         FontRendererSystemがworldMatrixから読む）。UI の部品の子にした文字は scale で大きさを決め、
    //!         Transform の拡大率は部品の動き（押したときの縮みなど）を受け継ぐのに使う。
    //!         同じエンティティに UIRectComponent があれば、揃えはその四角の中で行い、
    //!         maxWidth が 0 なら四角の幅に収める
    //-------------------------------------------------------------
    struct FontComponent {
        std::string              text;                     // 描画するテキスト（UTF-8）
        Tsukino::Asset::AssetRef fontHandle;               // フォントアセット（未設定なら既定フォント）。Prefab JSONではパス文字列で書ける
        hlslpp::float4           color  = {1, 1, 1, 1};    // フォントの色（linear）。見た目の色は Core::Math::Color::SrgbToLinear で変換して渡す
        hlslpp::float2           origin = {0, 0};          // 回転の中心点などの微調整用

        // 揃え位置。既定値(Left/Top)は従来どおり「描画位置＝文字列の左上」になる。
        // 実際の反映はFontRendererSystemが文字列を計測してoriginへ加算する形で行う
        HorizontalAlign horizontalAlign = HorizontalAlign::Left;    // 水平方向の基準位置
        VerticalAlign   verticalAlign   = VerticalAlign::Top;       // 垂直方向の基準位置

        // 縁取り。明るい背景の上でも文字が読めるようにするためのもの。
        // outlineWidthが0より大きいときだけ、本体の下に周りへずらした文字が描かれる
        hlslpp::float4 outlineColor = {0, 0, 0, 1};    // 縁取りの色（linear）
        float          outlineWidth = 0.0f;            // 縁取りの太さ（ピクセル単位。0で無効）

        // 枠に収める幅。文字列の幅（スケール適用後）がこれを超えるときは、収まるところまで
        // 文字全体を縮めて描く（高さも一緒に縮む）。揃え位置はそのまま保たれる
        float maxWidth = 0.0f;    // 描画幅の上限（ピクセル単位。0で制限なし。UIRectComponent があれば四角の幅）
        // 文字の大きさの倍率。ワールドの拡大率に掛ける（UIRectComponent の四角はこれでは変わらない）
        float scale = 1.0f;

        // 文字を1つずつ整数の画素にそろえるか（回転していないときだけ効く）。止まった文字はくっきりするが、
        // ゆっくり動く・大きさが変わる文字では、文字ごとに別々のタイミングで1画素ずつ跳ねる。動かす文字は false にする
        bool pixelSnap = true;

        // 描画順（小さいほど先に描かれる）。RenderPass::Overlayへ積まれる文字は
        // SpriteComponent::sortOrderと同じ1本の軸として比較されるため、
        // 画面固定UIの重なりはスプライトと文字の種類を問わずここの値だけで決まる
        int sortOrder = 0;
    };
}    // namespace Tsukino::BuiltIn::ECS
