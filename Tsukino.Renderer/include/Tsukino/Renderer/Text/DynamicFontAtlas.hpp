//------------------------------------------------------------
//! @file	DynamicFontAtlas.hpp
//! @brief	グリフのオンデマンドラスタライズ（stb_truetype）と動的テクスチャアトラスの宣言
//! @author 山﨑愛
//------------------------------------------------------------
#pragma once
#include <Tsukino/Renderer/DrawCommand.hpp>
#include <Tsukino/Renderer/GpuHandles.hpp>

#include <hlsl++.h>

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

// 名前空間 : Tsukino::Renderer
namespace Tsukino::Renderer {
    class RenderResources;    // 前方宣言

    //------------------------------------------------------------
    //! @class  DynamicFontAtlas
    //! @brief  グリフを実行時にオンデマンドでラスタライズし、GPUテクスチャアトラスへキャッシュするクラス
    //! @note   事前ベイクを行わないため、日本語のような文字種が膨大な言語でも
    //!         実際に描画で使われた文字分のコストしかかからない。
    //!         グリフはグレースケールのアンチエイリアスで、実際に描く大きさ（pixelSize × scale を整数に丸めたもの）で
    //!         ラスタライズする。基準の大きさで作って拡大・縮小すると、縁がぼやけたり段々になったりするため
    //------------------------------------------------------------
    class DynamicFontAtlas {
    public:
        //------------------------------------------------------------
        //! @brief  コンストラクタ
        //! @param  resources     [in] アトラスのテクスチャを作る先（アトラスより長生きさせること）
        //! @param  fontData      [in] ttf/otfの生データ（アトラスが写しを持つ）
        //! @param  fontDataSize  [in] fontDataのバイト数
        //! @param  pixelSize     [in] グリフをラスタライズする基準ピクセルサイズ
        //------------------------------------------------------------
        DynamicFontAtlas(RenderResources& resources, const uint8_t* fontData, size_t fontDataSize, float pixelSize);

        //------------------------------------------------------------
        //! @brief  デストラクタ
        //------------------------------------------------------------
        ~DynamicFontAtlas();

        // コピー禁止（GPUリソースを保持するため）
        DynamicFontAtlas(const DynamicFontAtlas&)            = delete;
        DynamicFontAtlas& operator=(const DynamicFontAtlas&) = delete;

        //------------------------------------------------------------
        //! @brief  文字列を、グリフ1つにつき1枚のスプライトにして並びへ足す関数
        //! @param  outSprites   [in,out] スプライトの追加先（DrawCommandQueue::PushSprites へ渡す）
        //! @param  text         [in] 描画するテキスト（UTF-8）
        //! @param  position     [in] 描画位置（ピクセル）
        //! @param  color        [in] 文字色
        //! @param  origin       [in] 原点（左上からのオフセット、微調整用。スケール適用前の値）
        //! @param  scale        [in] 追加スケール（Transformのワールドスケールなど）。この大きさに合わせてグリフをラスタライズする
        //! @param  outlineColor [in] 縁取りの色（outlineWidthが0より大きいときのみ使用）
        //! @param  outlineWidth [in] 縁取りの太さ（ピクセル単位、スケール適用後の値。0で無効）
        //! @param  rotation     [in] 回転（ラジアン。画面上で時計回りが正）。position を軸に文字列全体を回す
        //! @param  pixelSnap    [in] 回転なしのとき、グリフを1つずつ整数ピクセルにそろえるか（動く文字では false にする）
        //! @param  rasterScale  [in] グリフの画像を作る大きさを決める倍率（0 なら scale と同じ）。
        //!                      大きさがゆれる文字では、ゆれの中心の値を渡すと、段の境目をまたいでも画像が切り替わらない
        //! @note   縁取りは本体より先に足すので、並べた順に描けば縁取りが本体の下に入る
        //------------------------------------------------------------
        void AppendStringSprites(std::vector<SpriteQuad>& outSprites,
                                 std::string_view         text,
                                 hlslpp::float2           position,
                                 hlslpp::float4           color,
                                 hlslpp::float2           origin,
                                 float                    scale,
                                 hlslpp::float4           outlineColor = hlslpp::float4(0.0f, 0.0f, 0.0f, 0.0f),
                                 float                    outlineWidth = 0.0f,
                                 float                    rotation     = 0.0f,
                                 bool                     pixelSnap    = true,
                                 float                    rasterScale  = 0.0f);

        //------------------------------------------------------------
        //! @brief  文字列の描画サイズを取得する関数
        //! @param  text    [in] 計測する文字列（UTF-8）
        //! @return スケール適用前（pixelSize基準）の幅と高さ
        //! @note   AppendStringSpritesのoriginはスケール適用前の値として扱われるため、
        //!         中央揃えは origin = MeasureString(...) * 0.5f でそのまま書ける。
        //!         文字送りはフォントの設計値から求めるため、描く大きさが変わっても結果は変わらない。
        //!         未キャッシュの文字のメトリクスを読み込んでキャッシュするためconstにはできない
        //------------------------------------------------------------
        [[nodiscard]]
        hlslpp::float2 MeasureString(std::string_view text);

        //------------------------------------------------------------
        //! @brief  改行時の行送り量を取得する関数（スケール適用前）
        //------------------------------------------------------------
        [[nodiscard]]
        float GetLineHeight() const noexcept {
            return m_lineHeight;
        }

        //------------------------------------------------------------
        //! @brief  ベースラインから上端までの距離を取得する関数（スケール適用前）
        //------------------------------------------------------------
        [[nodiscard]]
        float GetAscent() const noexcept {
            return m_ascent;
        }

    private:
        //------------------------------------------------------------
        //! 1文字分のメトリクス（描く大きさによらない）です。
        //------------------------------------------------------------
        struct GlyphMetrics {
            int   glyphIndex = 0;       // フォント内のグリフ番号
            float advanceX   = 0.0f;    // 次の文字へのペン送り量（pixelSize基準）
        };

        //------------------------------------------------------------
        //! 1グリフを1つの大きさでラスタライズしたもの（アトラス上の位置）です。
        //------------------------------------------------------------
        struct GlyphImage {
            TexelRect atlasRect{};         // アトラスページ内の矩形（ピクセル座標）
            int       page     = 0;        // 所属ページのインデックス
            float     bearingX = 0.0f;     // ペン位置からのインクの左オフセット（ラスタライズした大きさのピクセル）
            float     bearingY = 0.0f;     // ベースラインからのインクの上オフセット（ラスタライズした大きさのピクセル）
            bool      hasInk   = false;    // 実体のあるグリフか（全角スペース等はfalse）
        };

        //------------------------------------------------------------
        //! @struct Page
        //! @brief  アトラスの1ページ分のGPUリソースとシェルフパッカーの状態
        //------------------------------------------------------------
        struct Page {
            TextureHandle texture;            // ページのテクスチャ（RenderResources が持つ）
            uint32_t      cursorX     = 0;    // 現在のシェルフ内での書き込みX位置
            uint32_t      cursorY     = 0;    // 現在のシェルフのY位置
            uint32_t      shelfHeight = 0;    // 現在のシェルフの高さ
        };

        static constexpr uint32_t kPageSize = 1024;    // 1ページあたりの一辺のピクセル数

        // グリフ矩形の右下に入れる余白のピクセル数。
        // 余白が無いと隣のグリフのインクが真横に接し、バイリニアサンプリングが
        // それを拾って文字の左右端に縦棒状のゴミとして現れる
        static constexpr uint32_t kGlyphPadding = 1;

        // グリフの矩形に含める、周りの透明なふちのピクセル数。
        // ふちが無いと、半端な位置に描いたときインクが四角の端で硬く切れ、動かすと縁がちらつく
        static constexpr int kGlyphBorder = 1;

        static constexpr int kMinRasterSize = 6;      // ラスタライズする大きさの下限（ピクセル）
        static constexpr int kMaxRasterSize = 256;    // ラスタライズする大きさの上限（ピクセル。これより大きく描くときは拡大する）

        //------------------------------------------------------------
        // ラスタライズする大きさの段（等比で 2^(1/4) ≒ 1.19 倍ずつ。32px を基準に上下へ伸ばす）。
        // 描く大きさをそのまま整数に丸めてラスタライズすると、拡大率が動く文字
        // （ボタンのホバー・ポップする数字など）はフレームごとに新しい大きさになり、
        // そのたびに全文字を作り直してアトラスへ転送することになる。
        // 段に切り上げてから縮小して描けば、作る大きさは数段に収まり2回目以降はキャッシュに当たる。
        // 段より細かい差は縮小（0.84〜1 倍）で埋めるため、拡大によるぼやけは起きない
        //------------------------------------------------------------
        static constexpr float kRasterSizeBase = 32.0f;
        static constexpr float kRasterSizeStep = 1.18920712f;

        //------------------------------------------------------------
        //! 描く大きさから、ラスタライズする大きさ（段に切り上げた値）を求めます。
        //! @param  [in] drawSize 描く大きさ（ピクセル）
        //! @return ラスタライズする大きさ（ピクセル。kMinRasterSize〜kMaxRasterSize）
        //------------------------------------------------------------
        static int ToRasterSize(float drawSize);

        //------------------------------------------------------------
        //! 文字のメトリクスをキャッシュから取得し、無ければフォントから読み込んでキャッシュします。
        //! @param  [in] codepoint 対象の文字
        //! @return 文字のメトリクス
        //------------------------------------------------------------
        const GlyphMetrics& GetGlyphMetrics(char32_t codepoint);

        //------------------------------------------------------------
        //! グリフを指定の大きさでキャッシュから取得し、無ければラスタライズしてキャッシュします。
        //! @param  [in] codepoint  対象の文字
        //! @param  [in] rasterSize ラスタライズする大きさ（ピクセル。kMinRasterSize〜kMaxRasterSize）
        //! @return ラスタライズしたグリフ
        //------------------------------------------------------------
        const GlyphImage& GetOrRasterizeGlyph(char32_t codepoint, int rasterSize);

        //------------------------------------------------------------
        //! 1文字分ペンを進めます（AppendStringSpritesとMeasureStringで送り量を共通化するためのもの）。
        //! @param  [in]     ch      対象の文字
        //! @param  [in,out] penX    行内のX送り（スケール適用前）
        //! @param  [in,out] penY    行のY送り（スケール適用前）
        //! @param  [in,out] maxPenX これまでの行の最大X送り（スケール適用前）
        //! @return 改行なら false
        //------------------------------------------------------------
        bool AdvancePen(char32_t ch, float& penX, float& penY, float& maxPenX);

        //------------------------------------------------------------
        //! @brief  新しいアトラスページを作成する関数
        //------------------------------------------------------------
        bool CreatePage();

        //------------------------------------------------------------
        //! @brief  指定サイズの矩形をアトラスに確保する関数（必要なら新しいページを作成する）
        //! @return 確保できた場合 true
        //------------------------------------------------------------
        bool AllocateRect(uint32_t width, uint32_t height, int& outPage, uint32_t& outX, uint32_t& outY);

        RenderResources* m_resources = nullptr;    // ページのテクスチャを作る先（非所有の参照）

        struct Font;                     // フォントのデータと stb_truetype の状態（.cpp で定義）
        std::unique_ptr<Font> m_font;    // 同上。読めなかったときは nullptr

        float m_pixelSize  = 0.0f;    // グリフをラスタライズする基準ピクセルサイズ
        float m_scale      = 1.0f;    // フォントデザイン単位 → ピクセルへの変換係数
        float m_lineHeight = 0.0f;    // 改行時の行送り量（ピクセル、m_pixelSize基準）
        float m_ascent     = 0.0f;    // ベースラインから上端までの距離（ピクセル、m_pixelSize基準）

        std::vector<Page>                          m_pages;
        std::unordered_map<uint32_t, GlyphMetrics> m_metricsCache;    // 文字ごとのメトリクス（キーは文字コード）
        std::unordered_map<uint64_t, GlyphImage>   m_glyphCache;      // ラスタライズしたグリフ（キーは「大きさ << 32 | 文字コード」）
    };

}    // namespace Tsukino::Renderer
