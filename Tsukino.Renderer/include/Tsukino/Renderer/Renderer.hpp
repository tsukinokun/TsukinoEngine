//------------------------------------------------------------
//! @file	Renderer.hpp
//! @brief	レンダラークラスの宣言
//! @author 山﨑愛
//------------------------------------------------------------
#pragma once
#include <Tsukino/Renderer/MeshBuffer.hpp>
#include <Tsukino/Renderer/NativeHandles.hpp>
#include <Tsukino/Renderer/PipelineFactory.hpp>
#include <Tsukino/Renderer/RenderResources.hpp>
#include <Tsukino/Renderer/FrameConstants.hpp>
#include <Tsukino/Renderer/ShadowSettings.hpp>
#include <Tsukino/Renderer/DebugDraw.hpp>
#include <Tsukino/Renderer/SkyPass.hpp>
#include <Tsukino/Renderer/IBLBaker.hpp>
#include <Tsukino/Renderer/LightingPass.hpp>
#include <Tsukino/Renderer/AmbientParticlePass.hpp>
#include <Tsukino/Renderer/FogPass.hpp>
#include <Tsukino/Renderer/SphereColorGradePass.hpp>
#include <Tsukino/Renderer/MotionBlurPass.hpp>
#include <Tsukino/Renderer/BloomPass.hpp>
#include <Tsukino/Renderer/DrawCommandQueue.hpp>
#include <Tsukino/Renderer/ConstantBuffer.hpp>
#include <Tsukino/Renderer/GpuTiming.hpp>
#include <Tsukino/Renderer/RenderQuality.hpp>

#include <Tsukino/GraphicsCommon/Mesh/PrimitiveType.hpp>
#include <Tsukino/GraphicsCommon/Mesh/MeshData.hpp>
#include <Tsukino/GraphicsCommon/State/SamplerType.hpp>
#include <Tsukino/GraphicsCommon/Vertex/DebugVertex.hpp>

#include <array>
#include <memory>
#include <vector>

// 前方宣言（Effekseer の描画部品。使う側は EffekseerRendererCommon/EffekseerRenderer.Renderer.h を include する）
namespace EffekseerRenderer {
    class Renderer;    // NOLINT(cppcoreguidelines-virtual-class-destructor) Effekseer の型。参照カウントで破棄する作り
}

// 名前空間 : Tsukino::Renderer
namespace Tsukino::Renderer {
    class GraphicsContext;        // 前方宣言（描画デバイスと描く先の持ち主。Tsukino.Renderer の内部専用）
    class IPostWorldPass;         // 前方宣言（Worldパスの後に差し込む描画。実体は上位層が持つ）
    class DrawCommandExecutor;    // 前方宣言（描画コマンドの実行。Tsukino.Renderer の内部専用）
    class FullscreenPass;         // 前方宣言（フルスクリーン三角形の描画。同上）
    class TonemapPass;            // 前方宣言（トーンマップパス。同上）
    class ShadowPass;             // 前方宣言（シャドウマップパス。同上）
    class GpuProfiler;            // 前方宣言（パス単位のGPUタイマー。同上）
    class EffectRenderer;         // 前方宣言（Effekseer を描く部品の持ち主。同上）

    //------------------------------------------------------------
    //! @struct RendererShaderSet
    //! @brief  Renderer::Initialize に渡すビルトインシェーダー一式
    //! @note   位置引数の羅列が肥大化するのを防ぐための集約構造体。
    //!         各メンバの実体は Tsukino::BuiltIn::BuiltInShaders が読み込んだアセット。
    //------------------------------------------------------------
    struct RendererShaderSet {
        const Tsukino::Asset::ShaderAsset* debugVS            = nullptr;    //!< デバッグ線用VS
        const Tsukino::Asset::ShaderAsset* debugPS            = nullptr;    //!< デバッグ線用PS
        const Tsukino::Asset::ShaderAsset* tonemapVS          = nullptr;    //!< フルスクリーン三角形VS（Tonemap/Lighting共用）
        const Tsukino::Asset::ShaderAsset* tonemapPS          = nullptr;    //!< トーンマッピング用PS
        const Tsukino::Asset::ShaderAsset* shadowStaticVS     = nullptr;    //!< シャドウマップ用VS（スタティック）
        const Tsukino::Asset::ShaderAsset* shadowSkeletalVS   = nullptr;    //!< シャドウマップ用VS（スケルタル）
        const Tsukino::Asset::ShaderAsset* shadowPS           = nullptr;    //!< シャドウマップ用PS
        const Tsukino::Asset::ShaderAsset* lightingPS         = nullptr;    //!< ディファードLightingパス用PS（VSはtonemapVSを共用）
        const Tsukino::Asset::ShaderAsset* motionBlurPS       = nullptr;    //!< モーションブラーパス用PS（VSはtonemapVSを共用）
        const Tsukino::Asset::ShaderAsset* fogPS              = nullptr;    //!< フォグパス用PS（VSはtonemapVSを共用）
        const Tsukino::Asset::ShaderAsset* sphereColorGradePS = nullptr;    //!< 球形の色調補正パス用PS（VSはtonemapVSを共用）
        const Tsukino::Asset::ShaderAsset* bloomPrefilterPS   = nullptr;    //!< ブルームの明部抽出用PS（VSはtonemapVSを共用）
        const Tsukino::Asset::ShaderAsset* bloomDownsamplePS  = nullptr;    //!< ブルームの縮小用PS（同上）
        const Tsukino::Asset::ShaderAsset* bloomUpsamplePS    = nullptr;    //!< ブルームの拡大・合成用PS（同上）
        const Tsukino::Asset::ShaderAsset* ambientParticleVS  = nullptr;    //!< 環境パーティクル用VS（SV_VertexIDだけで板を生成する）
        const Tsukino::Asset::ShaderAsset* ambientParticlePS  = nullptr;    //!< 環境パーティクル用PS

        //! IBLベイク用PS（VSはtonemapVSを共用）。irradiance畳み込み・スペキュラプレフィルタ・
        //! BRDF LUT生成はいずれもフルスクリーン三角形へのPS一発で完結する
        const Tsukino::Asset::ShaderAsset* iblIrradiancePS        = nullptr;    //!< 拡散IBL用irradiance畳み込みPS
        const Tsukino::Asset::ShaderAsset* iblSpecularPrefilterPS = nullptr;    //!< 鏡面IBL用プレフィルタPS
        const Tsukino::Asset::ShaderAsset* iblBRDFLUTPS           = nullptr;    //!< split-sum用BRDF積分LUT生成PS
    };

    //------------------------------------------------------------
    //! @class	 Renderer
    //! @brief	 レンダラークラス
    //! @details bgfx でウィンドウに描画を行うクラス（描画 API は OS ごとに bgfx が選ぶ）。
    //!          各パスと共有資源を所有し、Render() でパスの順番を回す。
    //!          パスごとの設定は Get*() で担当のクラスを借りて行う
    //!          （例: GetFog().SetParameters()、GetLighting().SetLights()）
    //------------------------------------------------------------
    class Renderer {
    public:
        //------------------------------------------------------------
        //! @brief コンストラクタ
        //------------------------------------------------------------
        Renderer();

        //------------------------------------------------------------
        //! @brief デストラクタ
        //! @note  内部専用の部品を前方宣言だけで持っているため、定義は Renderer.cpp に置く
        //------------------------------------------------------------
        ~Renderer();

        //------------------------------------------------------------
        // レンダラーの初期化
        //! @param window  [in] 描画先のウィンドウ
        //! @param width   [in] 描画領域の幅
        //! @param height  [in] 描画領域の高さ
        //! @param shaders [in] ビルトインシェーダー一式
        //! @param deviceOptions [in] グラフィックスデバイスの作り方
        //! @return true: [in] 初期化成功, false: 初期化失敗
        //------------------------------------------------------------
        [[nodiscard]]
        bool Initialize(
            const NativeWindow& window, uint32_t width, uint32_t height, const RendererShaderSet& shaders, const GraphicsDeviceOptions& deviceOptions = {});

        //------------------------------------------------------------
        // 描画処理
        //! @param postWorldPass [in] Worldパスの後に差し込む追加描画（不要ならnullptr）
        //------------------------------------------------------------
        void Render(IPostWorldPass* postWorldPass = nullptr);

        //------------------------------------------------------------
        //! @brief 描画領域のリサイズ
        //! @param width  [in] 新しい幅（ピクセル）
        //! @param height [in] 新しい高さ（ピクセル）
        //! @note  ウィンドウの WM_SIZE から呼ばれる。スワップチェインと
        //!        画面サイズ依存のリソースを作り直す。
        //!        シャドウマップは固定解像度のため作り直さない。
        //------------------------------------------------------------
        void Resize(uint32_t width, uint32_t height);

        //------------------------------------------------------------
        // 描画先のウィンドウを付け直す
        //! @param window [in] 新しい OS のウィンドウ（Window::GetNativeHandle() の値）
        //! @note  Android では、アプリが裏から戻ると描画先のウィンドウが作り直される。表へ戻ったときに呼ぶ
        //------------------------------------------------------------
        void SetNativeWindow(void* window);

        //------------------------------------------------------------
        // 描画領域のクリアカラーを設定
        //! @param r [in] 赤成分 (0.0f - 1.0f)
        //! @param g [in] 緑成分 (0.0f - 1.0f)
        //! @param b [in] 青成分 (0.0f - 1.0f)
        //! @param a [in] アルファ成分 (0.0f - 1.0f)
        //------------------------------------------------------------
        void SetClearColor(float r, float g, float b, float a);

        //------------------------------------------------------------
        //! @brief  このフレームの描画コマンドキューを取得する
        //! @return 描画コマンドとマテリアルを受け付ける DrawCommandQueue
        //! @note   DrawCommand::material / materialData が指す実体は、必ずこのキューの
        //!         AllocMaterial() / AllocMaterialData() から取ること。System 側で持つと、
        //!         コマンドの寿命と食い違ってダングリングになる。
        //!         キューの中身は Render() の末尾で破棄される
        //------------------------------------------------------------
        [[nodiscard]]
        DrawCommandQueue& GetDrawQueue() noexcept {
            return m_drawQueue;
        }

        //------------------------------------------------------------
        //! @struct FrameStats
        //! @brief  1フレーム分の描画統計（負荷調査用）
        //! @note   Render()の先頭でリセットし、各パスの実行中に積む。
        //!         フレーム時間だけを見ても「ドローコールが多いのか、
        //!         1本あたりが重いのか」が分からないため、内訳を数える
        //------------------------------------------------------------
        struct FrameStats {
            u32 commandCount = 0;    //!< DrawCommandQueueに積まれたコマンド総数

            u32 shadowDrawCalls      = 0;    //!< Shadowパスのドロー数（GBufferと同じ形状をもう一度描いている）
            u32 shadowCasters        = 0;    //!< 影を落とす物（GBuffer パスで castsShadow が立っている物）の数
            u32 shadowCastersOutside = 0;    //!< うち、どのカスケードにも入らず影を落とせなかった物の数（影の範囲が足りない目安）
            u32 gbufferDrawCalls     = 0;    //!< GBufferパスのドロー数
            u32 worldDrawCalls       = 0;    //!< Worldパス（フォワード不透明・デバッグ線）のドロー数
            u32 transparentDrawCalls = 0;    //!< TransparentDepth + Transparent のドロー数
            u32 overlayDrawCalls     = 0;    //!< Overlayパス（UI・フォント）のドロー数

            u32 skinnedDrawCalls = 0;    //!< うちスキニングありのドロー数
            u64 triangleCount    = 0;    //!< 描画した三角形数（インデックス数 / 3 の総和）

            //! ボーン行列として定数バッファへ転送したバイト数。
            //! 1スキンドローあたり sizeof(CBufferSkinning) = 8KB を実ボーン数に関係なく
            //! 転送しているため、ここが跳ね上がるならその改善が効くという判断材料になる
            u64 boneBytesUploaded = 0;

            //! パスごとのGPU時間（パス名とミリ秒の固定配列）。
            //! GPU の結果を待たないため、2フレーム以上前のフレームの値が入る。
            //! 上のドロー数とは別のフレームの数字なので、厳密に突き合わせない
            GpuFrameTimings gpu;

            //------------------------------------------------------------
            //! @brief 全パスのドローコール数の合計を返す関数
            //------------------------------------------------------------
            [[nodiscard]]
            u32 TotalDrawCalls() const {
                return shadowDrawCalls + gbufferDrawCalls + worldDrawCalls + transparentDrawCalls + overlayDrawCalls;
            }
        };

        //------------------------------------------------------------
        //! @brief  シャドウパスでカスケードの範囲外を間引くかを設定する関数
        //! @param  [in] enabled true: 間引く（既定）, false: 全て描く
        //! @note   見た目を変えるための口ではなく、負荷を切り分けるための口。
        //!         同じビルドで「カスケード数ぶん全部描いた場合」と比較できるようにしてある。
        //!         見た目が変わるなら間引きすぎている
        //------------------------------------------------------------
        void SetShadowCullingEnabled(bool enabled);

        //------------------------------------------------------------
        //! @brief  カスケードシャドウの調整値（範囲・分割・解像度）を設定する関数
        //! @param  [in] settings 影の調整値。範囲外の値は使える範囲へ丸める
        //! @note   通常は DirectionalLightComponent::shadow を LightSystem が毎フレーム渡すので、
        //!         ゲームから直接呼ぶ必要は無い。設定は次に呼ばれるまで残る。
        //!         mapSize が変わったときだけシャドウマップを作り直す
        //------------------------------------------------------------
        void SetShadowSettings(const ShadowSettings& settings);

        //------------------------------------------------------------
        //! @brief  今のカスケードシャドウの調整値（丸めた後）を取得する関数
        //! @return 影の調整値
        //------------------------------------------------------------
        [[nodiscard]]
        const ShadowSettings& GetShadowSettings() const;

        //------------------------------------------------------------
        //! @brief  直前のフレームの描画統計を取得する関数
        //! @return 描画統計
        //------------------------------------------------------------
        [[nodiscard]]
        const FrameStats& GetFrameStats() const {
            return m_frameStats;
        }

        //------------------------------------------------------------
        //! @brief 垂直同期の有無を設定する関数
        //! @param enabled [in] true でVSync有効、false で無効
        //! @note  性能計測時に false にする。詳細は GraphicsContext::SetVSyncEnabled を参照
        //------------------------------------------------------------
        void SetVSyncEnabled(bool enabled);

        //------------------------------------------------------------
        //! @brief  垂直同期が有効かを取得する関数
        //------------------------------------------------------------
        [[nodiscard]]
        bool IsVSyncEnabled() const;

        //------------------------------------------------------------
        //! @brief  描画品質を設定する関数
        //! @param  [in] settings 描画品質（範囲外の値は使える範囲へ丸める）
        //! @note   どのタイミングで呼んでもよい。積まれている描画コマンドを捨てないよう、
        //!         実際の適用（描画先の作り直しなど）は次の Render() の先頭で行う。
        //!         textureMipSkip はここでは効かない（読み込み時に AssetManager へ渡す値）
        //------------------------------------------------------------
        void SetQuality(const RenderQualitySettings& settings);

        //------------------------------------------------------------
        //! @brief  今の描画品質を取得する関数
        //! @return 描画品質（丸めた後）
        //------------------------------------------------------------
        [[nodiscard]]
        const RenderQualitySettings& GetQuality() const noexcept {
            return m_quality;
        }

        //------------------------------------------------------------
        //! @brief  作成したデバイスのアダプタ情報を取得する関数
        //! @return アダプタ情報。品質の自動判定は RecommendRenderQuality に渡す
        //------------------------------------------------------------
        [[nodiscard]]
        const GraphicsAdapterInfo& GetAdapterInfo() const noexcept;

        //------------------------------------------------------------
        //! @brief  デバッグ用の線と三角形の描画を取得する
        //! @return 線・三角形を積んでまとめて描く DebugDraw
        //------------------------------------------------------------
        [[nodiscard]]
        DebugDraw& GetDebugDraw() noexcept {
            return m_debugDraw;
        }

        //------------------------------------------------------------
        //! @brief  描画で共有する資源を取得する
        //! @return 共通ステート・サンプラー・既定テクスチャ・テクスチャキャッシュ・
        //!         プリミティブメッシュ・PipelineFactory をまとめて持つ RenderResources
        //------------------------------------------------------------
        [[nodiscard]]
        RenderResources& GetResources() noexcept {
            return m_resources;
        }

        //------------------------------------------------------------
        //! @brief  フレーム単位のシーン定数（u_scene）を取得する
        //! @return カメラ行列・ライト・経過時間を持つ FrameConstants
        //------------------------------------------------------------
        [[nodiscard]]
        FrameConstants& GetFrameConstants() noexcept {
            return m_frameConstants;
        }

        //------------------------------------------------------------
        //! Effekseer のエフェクトを描く部品を取得します。
        //! @return Effekseer のレンダラー（作れなかったときは nullptr）。Renderer が持ち、Renderer より先に破棄しない
        //! @note   最初に呼んだときに作る（四角は1回に kEffectSquareMaxCount 個までまとめて描ける）。
        //!         描画 API ごとの中身は Renderer が選ぶので、使う側（EffectSystem）は描画 API を知らなくてよい。
        //!         Effekseer のマネージャーへ渡すスプライトなどのレンダラーは、これの Create*Renderer() で作る。
        //!         描く先・カメラ以外の準備（深度・歪みの背景）は、Render() が IPostWorldPass を呼ぶ前に済ませる
        //------------------------------------------------------------
        [[nodiscard]]
        ::EffekseerRenderer::Renderer* GetEffectRenderer();

        //! Effekseer が1回にまとめて描ける四角の数
        static constexpr int32_t kEffectSquareMaxCount = 20000;

        //------------------------------------------------------------
        //! @brief  ディファードライティングパスを取得する
        //! @return ディレクショナルライトと点光源・スポットライトを受け付ける LightingPass
        //------------------------------------------------------------
        [[nodiscard]]
        LightingPass& GetLighting() noexcept {
            return m_lightingPass;
        }

        //------------------------------------------------------------
        //! @brief  スカイ（大気散乱）パスを取得する
        //! @return パラメータとシェーダーを受け付ける SkyPass
        //------------------------------------------------------------
        [[nodiscard]]
        SkyPass& GetSky() noexcept {
            return m_skyPass;
        }

        //------------------------------------------------------------
        //! @brief  スカイ由来の環境光（IBL）のベイクを取得する
        //! @return 再ベイクの要求を受け付ける IBLBaker
        //------------------------------------------------------------
        [[nodiscard]]
        IBLBaker& GetIBL() noexcept {
            return m_iblBaker;
        }

        //------------------------------------------------------------
        //! @brief  環境パーティクル（火の粉・灰）パスを取得する
        //! @return パラメータと有効フラグを受け付ける AmbientParticlePass
        //------------------------------------------------------------
        [[nodiscard]]
        AmbientParticlePass& GetAmbientParticles() noexcept {
            return m_ambientParticlePass;
        }

        //------------------------------------------------------------
        //! @brief  フォグパスを取得する
        //! @return パラメータと有効フラグを受け付ける FogPass
        //------------------------------------------------------------
        [[nodiscard]]
        FogPass& GetFog() noexcept {
            return m_fogPass;
        }

        //------------------------------------------------------------
        //! @brief  球形の色調補正パスを取得する
        //! @return パラメータと有効フラグを受け付ける SphereColorGradePass
        //------------------------------------------------------------
        [[nodiscard]]
        SphereColorGradePass& GetSphereColorGrade() noexcept {
            return m_sphereColorGradePass;
        }

        //------------------------------------------------------------
        //! @brief  モーションブラーパスを取得する
        //! @return パラメータと有効フラグを受け付ける MotionBlurPass
        //------------------------------------------------------------
        [[nodiscard]]
        MotionBlurPass& GetMotionBlur() noexcept {
            return m_motionBlurPass;
        }

        //------------------------------------------------------------
        //! @brief  ブルームパスを取得する
        //! @return パラメータと有効フラグを受け付ける BloomPass
        //------------------------------------------------------------
        [[nodiscard]]
        BloomPass& GetBloom() noexcept {
            return m_bloomPass;
        }

    private:
        //------------------------------------------------------------
        //! @brief  保留している描画品質を各パスへ適用する関数
        //------------------------------------------------------------
        void ApplyQuality();

        //! @note 【この宣言順は破棄順序の設計であり、並べ替えてはならない】
        //!       以降の部品はすべて m_graphicsContext が持つデバイスを借りて資源を作るため、
        //!       デバイスを最後まで生かすよう先頭に置く
        std::unique_ptr<GraphicsContext> m_graphicsContext;    // グラフィックスコンテキスト（描画デバイスと描く先を管理）
        RenderResources                  m_resources;          // 描画で共有する資源（ステート・サンプラー・既定テクスチャ・テクスチャキャッシュ等）
        FrameConstants                   m_frameConstants;     // フレーム単位のシーン定数（u_scene）

        std::unique_ptr<DrawCommandExecutor> m_commandExecutor;    // 描画コマンドの実行（上の3つを借りるので、その後に宣言する）
        DebugDraw                            m_debugDraw;          // デバッグ用の線と三角形（同上）
        std::unique_ptr<FullscreenPass> m_fullscreenPass;    // フルスクリーン三角形の描画（ライティング・フォグ・モーションブラー・トーンマップ・IBLで共用）
        std::unique_ptr<TonemapPass>    m_tonemapPass;       // トーンマップパス（m_fullscreenPass を借りるので、その後に宣言する）
        std::unique_ptr<ShadowPass>     m_shadowPass;        // シャドウマップパス（m_commandExecutor を借りる）
        std::unique_ptr<GpuProfiler>    m_gpuProfiler;       // パス単位のGPUの時間（bgfx のビューごとの統計から読む）
        SkyPass                         m_skyPass;           // スカイ（大気散乱）パス
        IBLBaker                        m_iblBaker;          // スカイ由来の環境光（m_fullscreenPass と m_skyPass を借りるので、その後に宣言する）
        LightingPass                    m_lightingPass;      // ディファードライティング（m_shadowPass と m_iblBaker を借りるので、その後に宣言する）
        AmbientParticlePass             m_ambientParticlePass;     // 環境パーティクル
        FogPass                         m_fogPass;                 // フォグ（m_fullscreenPass を借りる）
        SphereColorGradePass            m_sphereColorGradePass;    // 球形の色調補正（同上）
        MotionBlurPass                  m_motionBlurPass;          // モーションブラー（同上）
        BloomPass                       m_bloomPass;               // ブルーム（同上）
        std::unique_ptr<EffectRenderer> m_effectRenderer;          // Effekseer を描く部品（GetEffectRenderer() で作る。デバイスを借りるので後ろに置く）

        std::array<float, 4> m_clearColor = {0.5f, 0.5f, 0.5f, 1.0f};    // 描画領域のクリアカラー (デフォルトはグレー)

        FrameStats m_frameStats;    // 1フレーム分の描画統計（Render()の先頭でリセットする）

        RenderQualitySettings m_quality{};               // 描画品質
        bool                  m_qualityDirty = false;    // 次の Render() の先頭で適用するか

        DrawCommandQueue m_drawQueue;    // 描画コマンドキュー

        //! Overlayパスの実行順を決めるための添字バッファ。
        //! DrawCommand本体ではなく添字を並べ替えるのは、DrawCommandがhlsl++の
        //! 16バイト境界型（matrix）を含み、並べ替えの一時バッファが拡張アライメント
        //! として弾かれるため（SpriteRenderSystem/FontRendererSystemと同じ理由）。
        //! メンバに持たせてclear()で使い回し、毎フレームの確保を避ける
        std::vector<u32> m_overlayOrder;
    };
}    // namespace Tsukino::Renderer
