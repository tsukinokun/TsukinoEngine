//--------------------------------------------------------------
//! @file   ConstantBuffer.hpp
//! @brief  VS用定数バッファ構造体（行列）
//! @author 山﨑愛
//--------------------------------------------------------------
#pragma once
#include <cstddef>    // offsetof（u_material のレイアウト検査に使う）
#include <Tsukino/Core/Math/Matrix.hpp>
#include <hlsl++.h>
// 名前空間 : Tsukino::Renderer
namespace Tsukino::Renderer {
    //--------------------------------------------------------------
    //! カスケードシャドウの枚数
    //!  Scene.sh の TSUKINO_SHADOW_CASCADE_COUNT と一致させること。
    //!       CBufferScene の cascadeViewProj の要素数がこれで決まるため、
    //!       u_scene のレイアウトに直結する（ShadowPass::kCascadeCount もこれを使う）
    //--------------------------------------------------------------
    static constexpr unsigned int kShadowCascadeCount = 4;

    //--------------------------------------------------------------
    //! @struct CBufferScene
    //! @brief  u_scene 用：フレーム内で全オブジェクト共通のデータ
    //--------------------------------------------------------------
    struct CBufferScene {
        Tsukino::Core::Math::matrix view;
        Tsukino::Core::Math::matrix projection;
        Tsukino::Core::Math::matrix viewProj;
        Tsukino::Core::Math::matrix invViewProj;                             //!< viewProjの逆行列（スカイ・ポストエフェクト等で使用）
        Tsukino::Core::Math::matrix cascadeViewProj[kShadowCascadeCount];    //!< カスケードごとのライト空間ViewProjection（近→遠）
        hlslpp::float4              lightDir;                                //!< ライトの方向
        hlslpp::float4              lightColor;                              //!< ライト色と強度 xyz: 色(linear), w: 強度
        hlslpp::float4              cameraPos;                               //!< カメラのワールド座標 xyz: 座標, w: 未使用
        Tsukino::Core::Math::matrix prevViewProj;                            //!< 前フレームのViewProjection行列（速度バッファ生成用）

        //--------------------------------------------------------------
        // 以下はフレーム共通の「素材」。Rendererが毎フレーム自動で埋める。
        //
        // ここに置く理由: これが無かった頃は、時間を使う演出（水・フォグ・
        // 環境パーティクル・草）が全て自分専用の定数を1つずつ持ち、
        // その中に経過時間のコピーを持っていた。演出を足すたびに同じ値の写しが増えるので、
        // 時間や解像度のような共通の素材はここに集める。
        //
        // 末尾に足しているのは意図的。シェーダー側（Scene.sh）は vec4 の配列の
        // 何番目かで読むので、末尾に足しても前の要素の番号は変わらない
        //--------------------------------------------------------------
        hlslpp::float4 timeParams;      //!< x: 起動からの経過秒, y: 前フレームからの経過秒, z: sin(x), w: cos(x)
        hlslpp::float4 screenParams;    //!< xy: 描画領域の解像度(px), zw: その逆数(1/w, 1/h)
        hlslpp::float4
            shadowParams;    //!< x: シャドウマップの一辺(px), y: その逆数(=texelSize), z: シャドウパスが描画中のカスケード番号, w: 1/奥行き（ワールド距離→深度値の換算）
        hlslpp::float4 cascadeTexelWorld;    //!< xyzw: 各カスケードの1テクセルのワールド幅（シャドウバイアスの単位。カスケード4枚ぶん）
        hlslpp::float4 cascadeSplitFar;      //!< xyzw: 各カスケードが受け持つ奥行きの奥側（カメラのビュー空間 z。カスケードの選択に使う）

        //--------------------------------------------------------------
        // 遮り抜き（FrameConstants::SetOcclusionCutout）。注目したい物の手前にある遮り物を、
        // 画面上の円の中だけ網点で抜く。DrawCommand::occlusionCutoutが立っている物だけが対象
        //--------------------------------------------------------------
        hlslpp::float4 occlusionCutout0;    //!< xy: 円の中心（画面ピクセル）, z: 半径（ピクセル）, w: 1=有効 / 0=無効
        hlslpp::float4
            occlusionCutout1;    //!< x: 注目している物までのカメラからの距離, y: 手前とみなす余白, z: 円の中心で見えている割合（0で全部抜く）, w: 縁へ戻り始める位置（半径に対する割合）

        hlslpp::float4 qualityParams;    //!< 描画品質 x: 1=影を3x3で滑らかにする / 0=1タップ, yzw: 未使用
    };

    // u_scene のレイアウトはScene.shの #define（vec4 の配列の何番目か）と手で合わせるしかないので、機械的に見張る。
    // 先頭の行列を1本増減させると全メンバが動くので、要所のオフセットを固定する
    static_assert(sizeof(CBufferScene) == 752, "CBufferScene must stay 752 bytes to match Scene.sh (u_scene).");
    static_assert(offsetof(CBufferScene, qualityParams) == 736, "qualityParams must sit at byte 736 (right after occlusionCutout1).");
    static_assert(offsetof(CBufferScene, cascadeSplitFar) == 688, "cascadeSplitFar must sit at byte 688 (right after cascadeTexelWorld).");
    static_assert(offsetof(CBufferScene, occlusionCutout0) == 704, "occlusionCutout0 must sit at byte 704 (right after cascadeSplitFar).");
    static_assert(offsetof(CBufferScene, cascadeViewProj) == 256,
                  "cascadeViewProj must start at byte 256; a missing matrix before it shifts every cascade by 64 bytes.");
    static_assert(offsetof(CBufferScene, prevViewProj) == 560, "prevViewProj must sit at byte 560 (right after the cascade matrices).");
    static_assert(offsetof(CBufferScene, shadowParams) == 656, "shadowParams must sit at byte 656.");
    static_assert(offsetof(CBufferScene, cascadeTexelWorld) == 672, "cascadeTexelWorld must sit at byte 672; the shadow bias reads it per cascade.");

    //--------------------------------------------------------------
    //! @struct CBufferTransform
    //! @brief  u_transform 用：オブジェクトごとの固有データ
    //! @note   シェーダー側は Transform.sh。末尾に足す分には、今のシェーダーは無変更で動く。
    //--------------------------------------------------------------
    struct CBufferTransform {
        Tsukino::Core::Math::matrix world;
        Tsukino::Core::Math::matrix prevWorld;    //!< 前フレームのワールド行列（速度バッファ生成用）
        hlslpp::float4
            motionFlags;    //!< x: 1=前フレーム有効 / 0=速度ゼロ, y: 網点フェードの見えている割合（DrawCommand::ditherFade）, z: 1=遮り抜きの対象（DrawCommand::occlusionCutout。シャドウパスでは常に0）, w: 予約
    };

    //--------------------------------------------------------------
    //! @struct CBufferMaterial
    //! @brief  u_material 用：マテリアルごとの固有データ
    //! @note   Material.sh の `#define`（vec4 の配列 u_material の何番目のどの成分か）と一致させること。
    //!         気をつける点が2つある。
    //!         1つ目は hlslpp::float3 がSIMDレジスタ幅の16バイトを占めること。
    //!         emissive は u_material[1].xyz で、4番目の成分は使わない。
    //!         2つ目は float4 が16バイト境界を跨げないこと。metallic から alphaCutoff までの
    //!         4つのスカラーがちょうど1行（u_material[2]）を埋め、rimColor が48から始まる。
    //--------------------------------------------------------------
    struct CBufferMaterial {
        hlslpp::float4 baseColor;
        hlslpp::float3 emissive;    //!< xyz: 自発光色（hlslpp::float3は16バイト。余る4番目のレーンは使わない）
        float          metallic;
        float          roughness;
        float          specular;
        float          alphaCutoff;    //!< アルファテストのしきい値（0=無効）
        hlslpp::float4 rimColor;       //!< xyz: ふちの色, w: ふちの強さ
        hlslpp::float4 rimParams;      //!< x: ふちの鋭さ(pow指数), y: 全体の白発光量, zw: 予約
        hlslpp::float4 spriteFill = hlslpp::float4(
            0.0f,
            0.0f,
            0.0f,
            0.0f);    //!< スプライト専用の塗り。x: 塗り方(0=全体, 1=円形, 2=左右, 3=上下), y: 塗る割合, z: 円形は開始角(ラジアン)・左右上下は逆の端からなら1, w: 円形の向き(+1=時計回り, -1=反時計回り)
        hlslpp::float4 shading = hlslpp::float4(
            0.0f,
            0.5f,
            0.05f,
            0.0f);    //!< x: ShadingModel の番号(0=PBR, 1=Unlit, 2=Toon), y: トゥーンの境目, z: トゥーンのぼかし幅, w: トゥーンのハイライトの大きさ
        hlslpp::float4 toonShadeColor = hlslpp::float4(0.5f, 0.5f, 0.5f, 0.0f);    //!< xyz: トゥーンの暗い側に掛ける色, w: 予約
        hlslpp::float4 spriteUv       = hlslpp::float4(
            0.0f, 0.0f, 1.0f, 1.0f);    //!< スプライト専用。描く四角の UV(0〜1) を画像のどこに当てるか。xy: 始まり, zw: 幅と高さ（9 スライスの1枚ずつに使う）
        hlslpp::float4 spriteFog = hlslpp::float4(
            0.0f,
            0.0f,
            0.0f,
            0.0f);    //!< スプライト専用。Transparentパスでの霧の掛け方。x: 0=霧の色へ寄せる（半透明）, 1=光を弱める（加算。霧の色を足すと白く浮くため）, yzw: 予約
        hlslpp::float4 spriteMaskAxes = hlslpp::float4(
            1.0f, 0.0f, 0.0f, 1.0f);    //!< スプライト専用の切り抜き。描く四角の UV が1進むとマスクの UV がどれだけ進むか。xy: u の向き, zw: v の向き
        hlslpp::float4 spriteMaskOrigin = hlslpp::float4(
            0.0f, 0.0f, 0.0f, 0.0f);    //!< スプライト専用の切り抜き。xy: 描く四角の UV (0,0) に当たるマスクの UV, z: 1=切り抜く（マスクは AO の枠のテクスチャのアルファ）, w: 予約
    };

    // u_material のレイアウトはMaterial.sh側と手で合わせるしかないので、機械的に見張る。
    // 総サイズだけでは不十分な点に注意。hlslpp::float3が余分に食う4バイトと、
    // float4が16バイト境界まで送られる分は打ち消し合うことがあり、
    // 中身がずれていてもサイズだけは一致してしまう。だからオフセットも固定する。
    //
    // ただし守れるのはこちら側だけ。Material.sh の番号を書き違えても
    // 以下のアサートは全て通り、描画結果が静かに壊れる。片方を触ったら必ず両方見る
    static_assert(sizeof(CBufferMaterial) == 192, "CBufferMaterial must stay 192 bytes to match Material.sh (u_material).");
    static_assert(offsetof(CBufferMaterial, spriteMaskAxes) == 160, "spriteMaskAxes must start on the 16-byte boundary at 160.");
    static_assert(offsetof(CBufferMaterial, spriteMaskOrigin) == 176, "spriteMaskOrigin must start on the 16-byte boundary at 176.");
    static_assert(offsetof(CBufferMaterial, spriteUv) == 128, "spriteUv must start on the 16-byte boundary at 128.");
    static_assert(offsetof(CBufferMaterial, spriteFog) == 144, "spriteFog must start on the 16-byte boundary at 144.");
    static_assert(offsetof(CBufferMaterial, metallic) == 32, "metallic must sit at byte 32 (u_material[2].x in Material.sh).");
    static_assert(offsetof(CBufferMaterial, alphaCutoff) == 44, "alphaCutoff must fill the last slot before rimColor.");
    static_assert(offsetof(CBufferMaterial, rimColor) == 48, "rimColor must start on the 16-byte boundary at 48.");
    static_assert(offsetof(CBufferMaterial, rimParams) == 64, "rimParams must start on the 16-byte boundary at 64.");
    static_assert(offsetof(CBufferMaterial, spriteFill) == 80, "spriteFill must start on the 16-byte boundary at 80.");
    static_assert(offsetof(CBufferMaterial, shading) == 96, "shading must start on the 16-byte boundary at 96.");
    static_assert(offsetof(CBufferMaterial, toonShadeColor) == 112, "toonShadeColor must start on the 16-byte boundary at 112.");

    //--------------------------------------------------------------
    //! @struct CBufferSkinning
    //! @brief  u_bones 用：アニメーションするオブジェクトのボーン行列
    //--------------------------------------------------------------
    struct CBufferSkinning {
        hlslpp::float4x4 bones[128];    // hlslpp::float4x4 の配列（最大128本分）
    };

    //--------------------------------------------------------------
    //! @struct CBufferSkinningPrev
    //! @brief  u_bonesPrev 用：前フレームのボーン行列（速度バッファ生成用）
    //! @note   CBufferSkinning と同じレイアウト。モーションブラーが無効なときは
    //!         転送もバインドも行わない（スキン1体あたり8KBの転送を節約する）。
    //--------------------------------------------------------------
    struct CBufferSkinningPrev {
        hlslpp::float4x4 bones[128];
    };

    //--------------------------------------------------------------
    //! @struct CBufferMotionBlur
    //! @brief  u_motionBlur 用：モーションブラーパラメータ
    //! @note   速度バッファには「1フレームあたりの生のUV移動量」だけが入っている。
    //!         強度・シャッター補正はすべてここで掛ける（G-Bufferをタイミング
    //!         パラメータから独立させるため）。
    //--------------------------------------------------------------
    struct CBufferMotionBlur {
        float strength      = 1.0f;     //!< 速度ベクトルの倍率（攻撃時にアプリ側が上げる）
        float maxBlurRadius = 0.03f;    //!< UV単位のブラー長クランプ
        float shutterScale  = 1.0f;     //!< 可変フレームレート補正 (targetFps * deltaTime)
        int   sampleCount   = 8;        //!< サンプル数（1〜kMotionBlurMaxSamples）
    };

    //--------------------------------------------------------------
    //! @brief モーションブラーのサンプル数上限（MotionBlur.ps.sc と一致させること）
    //--------------------------------------------------------------
    static constexpr int kMotionBlurMaxSamples = 16;

    //--------------------------------------------------------------
    //! @struct CBufferBloom
    //! @brief  ブルームの1描画ぶんのパラメータ
    //! @note   縮小・拡大の段ごとに texelSize が変わるので、描くたびに書き換える。
    //!         float3 を使わず float を並べているのは、Bloom.sh の cbuffer と
    //!         バイト位置を確実に揃えるため（hlslpp::float3 は16バイトを食う）
    //--------------------------------------------------------------
    struct CBufferBloom {
        float texelSizeX = 0.0f;    //!< 読むテクスチャの1テクセルのUV幅
        float texelSizeY = 0.0f;    //!< 読むテクスチャの1テクセルのUV高さ
        float threshold  = 1.0f;    //!< 明部抽出の閾値（Prefilter のみ使う）
        float softKnee   = 0.5f;    //!< 閾値付近をなだらかにする幅（Prefilter のみ使う）
        float tintR      = 1.0f;    //!< 出力に掛ける色（Upsample のみ使う）
        float tintG      = 1.0f;
        float tintB      = 1.0f;
        float intensity  = 1.0f;    //!< 出力に掛ける強さ（Upsample のみ使う）
        float radius     = 1.0f;    //!< 拡大時のぼかし半径の倍率（Upsample のみ使う）
        float padding0   = 0.0f;
        float padding1   = 0.0f;
        float padding2   = 0.0f;
    };
    static_assert(sizeof(CBufferBloom) == 48, "CBufferBloom must stay 48 bytes to match Bloom.sh.");

    //--------------------------------------------------------------
    //! @struct CBufferSky
    //! @brief  u_sky 用：大気散乱パラメータ
    //--------------------------------------------------------------
    struct CBufferSky {
        //----------------------------------------------------------
        // 散乱パラメータ
        //----------------------------------------------------------
        float rayleighScattering;    //!< レイリー散乱の強さ
        float mieScattering;         //!< ミー散乱の強さ
        float mieAnisotropy;         //!< ミー散乱の異方性
        float sunIntensity;          //!< 太陽の強度

        //----------------------------------------------------------
        // 大気パラメータ
        //----------------------------------------------------------
        float atmosphereHeight;    //!< 大気の厚さ
        float planetRadius;        //!< 地球の半径
        float sunDiskSize;         //!< 太陽円盤の大きさ
        float padding0;            //!< 16バイトアライメント用

        //----------------------------------------------------------
        // 地面カラー・太陽方向
        //----------------------------------------------------------
        hlslpp::float4 groundColor;     //!< xyz: 地面カラー, w: 未使用
        hlslpp::float4 sunDirection;    //!< xyz: 太陽方向（正規化済み）, w: 未使用
    };

    //--------------------------------------------------------------
    //! @struct GPULight
    //! @brief  点光源・スポットライト1灯分のGPU転送用データ (64B)
    //! @note   Lighting.sh の GPULight と1バイト単位で一致させること
    //--------------------------------------------------------------
    struct GPULight {
        hlslpp::float4 positionRange;     //!< xyz: ワールド座標, w: 影響半径
        hlslpp::float4 colorIntensity;    //!< xyz: 色(linear), w: 強度
        hlslpp::float4 directionType;     //!< xyz: 方向（スポットのみ有効）, w: 0=Point, 1=Spot
        hlslpp::float4 spotParams;        //!< x: cos(内側角), y: cos(外側角), zw: 予約
    };

    //--------------------------------------------------------------
    //! @brief 同時に扱える点光源・スポットライトの上限数
    //--------------------------------------------------------------
    static constexpr unsigned int MAX_LIGHTS = 64;

    //--------------------------------------------------------------
    //! @struct CBufferLights
    //! @brief  u_lights 用：点光源・スポットライト配列（ディファードLightingパス用）
    //--------------------------------------------------------------
    struct CBufferLights {
        unsigned int lightCount = 0;
        unsigned int pad[3]{};
        GPULight     lights[MAX_LIGHTS]{};
    };

    //! 表面の色を元へ戻す球の数の上限です（SurfaceGrade.sh と揃えること）。
    static constexpr unsigned int MAX_SURFACE_GRADE_VOLUMES = 32;

    //! u_surfaceGrade 用：表面の色（アルベド）の補正です（SurfaceGrade.sh と1バイト単位で一致させること）。
    struct CBufferSurfaceGrade {
        hlslpp::float4 grade  = hlslpp::float4(1.0f, 1.0f, 1.0f, 1.0f);    //!< xyz: 掛ける色, w: 彩度
        hlslpp::float4 params = hlslpp::float4(0.0f, 0.0f, 0.0f, 0.0f);    //!< x: 有効（0/1）, y: 球の数, z: 戻す割合の絵が有効（0/1。LightingPass が設定する）
        hlslpp::float4 spheres[MAX_SURFACE_GRADE_VOLUMES]{};               //!< xyz: 中心, w: 半径
        hlslpp::float4 sphereParams[MAX_SURFACE_GRADE_VOLUMES]{};          //!< x: ぼかし幅, y: 戻す割合
        hlslpp::float4 maskRect = hlslpp::float4(0.0f, 0.0f, 0.0f, 0.0f);    //!< xy: 絵の左奥の XZ, zw: 1 / 大きさ
    };
    static_assert(sizeof(CBufferSurfaceGrade) == 16 * 67, "CBufferSurfaceGrade must match SurfaceGrade.sh (u_surfaceGrade).");

    //--------------------------------------------------------------
    //! @struct CBufferFog
    //! @brief  u_fog 用：フォグパラメータ
    //! @note   Fog.sh の CBufferFog と1バイト単位で一致させること。
    //!         距離フォグ・高さフォグ・ノイズ揺らぎをまとめて持つ。
    //--------------------------------------------------------------
    struct CBufferFog {
        hlslpp::float4 color;             //!< xyz: フォグ色(linear), w: 距離フォグ密度
        hlslpp::float4 distanceParams;    //!< x: 開始距離, y: 最大不透明度, z: 高さフォグ有効(0/1), w: モデルのシェーダーの中で掛けるか(0/1。FogPassが設定する)
        hlslpp::float4 heightParams;      //!< x: 基準高さ, y: 高さ減衰, z: 高さフォグ密度, w: 予約
        hlslpp::float4 sunColor;          //!< xyz: 太陽方向の散乱色, w: 散乱の鋭さ(pow指数)
        hlslpp::float4 noiseParams;       //!< x: ノイズスケール, y: ノイズ強度, z: 経過時間, w: ノイズ有効(0/1)
        hlslpp::float4 windParams;        //!< xyz: 風向き(正規化済み), w: 風速
        hlslpp::float4 originParams;      //!< xyz: 距離フォグの基準点, w: 有効(0/1)。0ならカメラ位置を使う
    };

    //--------------------------------------------------------------
    //! @struct CBufferSphereColorGrade
    //! @brief  u_sphereColorGrade 用：球形の色調補正ボリュームのパラメータ
    //! @note   SphereColorGrade.ps.sc の CBufferSphereColorGrade と1バイト単位で一致させること。
    //--------------------------------------------------------------
    struct CBufferSphereColorGrade {
        hlslpp::float4 sphere;        //!< xyz: 球の中心（ワールド）, w: 半径
        hlslpp::float4 tint;          //!< xyz: 内側で掛ける色（乗算。暗くするなら1未満）, w: 全体の効き（0〜1）
        hlslpp::float4 fogColor;      //!< xyz: 内側で寄せる霧の色(linear), w: 霧の濃さ（1/距離）
        hlslpp::float4 edgeColor;     //!< xyz: 境界に足す光の色(linear, HDR), w: 光の帯の幅
        hlslpp::float4 edgeParams;    //!< x: 境界のぼかし幅, yzw: 予約
    };

    //--------------------------------------------------------------
    //! 環境パーティクルの粒子数の上限
    //! @note AmbientParticleSystem がこの値でクランプする。
    //!       1粒 = 6頂点なので、上限では 393,216 頂点の単一Drawになる。
    //--------------------------------------------------------------
    static constexpr unsigned int kMaxAmbientParticles = 65536;

    //--------------------------------------------------------------
    //! u_ambientParticle 用：環境パーティクルのパラメータ
    //! @note AmbientParticle.vs.sc の CBufferAmbientParticle と
    //!       1バイト単位で一致させること（全メンバfloat4で96バイト）。
    //!       ピクセルシェーダーはこのバッファを使わない。色も輝度も
    //!       フェードも頂点シェーダーが計算し、補間値として渡すため。
    //--------------------------------------------------------------
    struct CBufferAmbientParticle {
        hlslpp::float4 volumeParams;    //!< xyz: ボリュームの一辺の長さ, w: 経過時間（秒）
        hlslpp::float4 fadeParams;      //!< x: 境界フェード開始比率(0〜1), y: 近接フェード距離, z: 乱数シード（整数値のfloat）, w: 予約
        hlslpp::float4 sizeParams;      //!< x: 最小サイズ（半径）, y: 最大サイズ（半径）, z: 最小輝度, w: 最大輝度
        hlslpp::float4 driftParams;     //!< xyz: 一定ドリフト速度（ワールド単位/秒）, w: 揺らぎの角速度（rad/秒）
        hlslpp::float4 swayParams;      //!< x: 揺らぎの振幅, y: 速度倍率の下限, z: 速度倍率の上限, w: きらめきの強さ(0〜1)
        hlslpp::float4 colorParams;     //!< xyz: 粒子色（linear）, w: 全体の強度
    };

    //--------------------------------------------------------------
    //! @struct CBufferIBL
    //! @brief  u_ibl 用：IBL（スカイ由来の環境光）パラメータ
    //! @note   IBL.sh の CBufferIBL と1バイト単位で一致させること。
    //!         irradiance/prefiltered specular/BRDF LUTの3枚は、定数ではなくテクスチャとして渡す。
    //--------------------------------------------------------------
    struct CBufferIBL {
        float specularMipCount = 1.0f;    //!< プレフィルタ済みスペキュラキューブマップのミップ数（roughness→lod変換に使用）
        float iblIntensity     = 1.0f;    //!< IBL全体の強度倍率
        float pad[2]{};                   //!< 16バイトアライメント用
    };

    //--------------------------------------------------------------
    //! @struct CBufferIBLBake
    //! @brief  u_iblBake 用：IBLベイク（キャプチャ/畳み込み/プレフィルタ）専用の一時パラメータ
    //! @note   起動時の一発ベイク中だけバインドする一時バッファ。SpecularPrefilter.ps.sc の
    //!         CBufferIBLBake と1バイト単位で一致させること。
    //--------------------------------------------------------------
    struct CBufferIBLBake {
        float        roughness   = 0.0f;    //!< このmipに割り当てられたラフネス [0,1]
        unsigned int sampleCount = 32;      //!< GGX重要度サンプリングのサンプル数（mipが荒いほど増やす）
        float        pad[2]{};              //!< 16バイトアライメント用
    };

}    // namespace Tsukino::Renderer
