//--------------------------------------------------------------
//! @file   SceneHelpers.hpp
//! @brief  シーンを作るときの定型（システムの登録・カメラ・ライト・基本図形・音）を1行で書くための関数
//--------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/Asset/AssetHandle.hpp>
#include <Tsukino/Engine/ECS/Scene.hpp>
#include <Tsukino/Core/ECS/Entity/Entity.hpp>
#include <Tsukino/Core/typedef.hpp>

#include <hlsl++.h>

#include <string>

namespace Tsukino::GraphicsCommon {
    struct MeshData;        // 前方宣言
    struct MaterialData;    // 前方宣言
}    // namespace Tsukino::GraphicsCommon

// 名前空間 : Tsukino::EngineIntegration
namespace Tsukino::EngineIntegration {
    struct EngineContext;    // 前方宣言

    //! CreatePrimitive で置く形（組み込みモデル。いずれも原点中心・大きさ 1）
    enum class PrimitiveShape : u8 {
        Cube,      //!< 立方体（1 x 1 x 1）
        Plane,     //!< 平面（XZ の 1 x 1、Y = 0、+Y 向き）
        Sphere,    //!< 球（直径 1）
    };

    //! CreatePrimitive で付ける物理の種類
    enum class PhysicsBody : u8 {
        None,         //!< 見た目だけ（当たり判定も剛体も付けない）
        Static,       //!< 動かない（床・壁）
        Dynamic,      //!< 重力と衝突で動く。位置は物理が毎フレーム上書きする
        Kinematic,    //!< 自分で TransformComponent::position を書き換えて動かす。物理はそこへ付いてくる
    };

    //--------------------------------------------------------------
    //! @brief 3D ゲームに要る組み込みシステムを、正しい順番でまとめて登録します。
    //! @param scene [in,out] 登録先のシーン
    //! @note  Script → Physics → Transform → Camera → Model → Light → Audio → Lifetime の順。
    //!        ScriptComponent・AudioComponent・LifetimeComponent もこれだけで動く。
    //!        ゲーム固有のシステムは scene.AddSystem(…, 優先度) で足す（小さいほど先。Script は -1、Physics は 0）
    //--------------------------------------------------------------
    void AddDefaultSystems(Tsukino::ECS::Scene& scene);

    //--------------------------------------------------------------
    //! @brief 注視点を見るメインカメラを置きます。
    //! @param scene  [in,out] 置き先のシーン
    //! @param eye    [in]     カメラの位置
    //! @param target [in]     見る点
    //! @return カメラのエンティティ
    //--------------------------------------------------------------
    Tsukino::ECS::Entity AddCamera(Tsukino::ECS::Scene& scene, const hlslpp::float3& eye, const hlslpp::float3& target);

    //--------------------------------------------------------------
    //! @brief 影を落とすディレクショナルライトを置きます（無いと通常のモデルは真っ暗）。
    //! @param scene     [in,out] 置き先のシーン
    //! @param direction [in]     光の向き
    //! @param intensity [in]     強さ
    //! @return ライトのエンティティ
    //--------------------------------------------------------------
    Tsukino::ECS::Entity AddDirectionalLight(Tsukino::ECS::Scene& scene,
                                             const hlslpp::float3& direction = hlslpp::float3(0.4f, -1.0f, 0.6f),
                                             float                 intensity = 3.0f);

    //--------------------------------------------------------------
    //! @brief 基本図形を置きます（Unity の GameObject.CreatePrimitive に当たる）。
    //! @param scene    [in,out] 置き先のシーン
    //! @param shape    [in]     形
    //! @param position [in]     位置（中心）
    //! @param scale    [in]     大きさ（Transform の scale。各辺の長さになる）
    //! @param body     [in]     物理の種類（None 以外なら、大きさに合った当たり判定と剛体も付ける）
    //! @return 置いたエンティティ（TransformComponent・ModelComponent、物理ありなら CollisionComponent・RigidbodyComponent）
    //! @note  当たり判定は scale から作る：Cube は各辺の半分、Sphere は scale の最大値を直径、
    //!        Plane は厚さ 1 の箱で上面を Y = position.y に合わせる（薄いとすり抜けるため）。
    //!        後から変えるなら CollisionComponent / RigidbodyComponent を直接書き換える
    //--------------------------------------------------------------
    Tsukino::ECS::Entity CreatePrimitive(Tsukino::ECS::Scene&  scene,
                                         PrimitiveShape        shape,
                                         const hlslpp::float3& position,
                                         const hlslpp::float3& scale = hlslpp::float3(1.0f, 1.0f, 1.0f),
                                         PhysicsBody           body  = PhysicsBody::None);

    //--------------------------------------------------------------
    //! @brief 既にあるエンティティ（Prefab から作ったものなど）に、基本図形の見た目と物理を付けます。
    //! @param scene  [in,out] エンティティのシーン
    //! @param entity [in]     付け先（TransformComponent が無ければ付ける。大きさはその scale を使う）
    //! @param shape  [in]     形
    //! @param body   [in]     物理の種類
    //! @note  既に付いている ModelComponent / CollisionComponent / RigidbodyComponent は上書きする
    //--------------------------------------------------------------
    void AttachPrimitive(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, PrimitiveShape shape, PhysicsBody body = PhysicsBody::None);

    //--------------------------------------------------------------
    //! @brief シーンのエンジンコンテキスト（AssetManager・AudioManager など）を取得します。
    //! @param scene [in] シーン
    //! @return エンジンコンテキスト
    //--------------------------------------------------------------
    EngineContext& GetEngineContext(Tsukino::ECS::Scene& scene);

    //--------------------------------------------------------------
    //! @brief アセットを読み込みます（モデル・音・テクスチャ・シェーダーなど、拡張子で種類が決まる）。
    //! @param scene [in] シーン
    //! @param path  [in] アセットのルートからの相対パス（例: "Assets/Sounds/hit.wav"）
    //! @return ハンドル（失敗すると無効なハンドル。理由はログに出る）
    //--------------------------------------------------------------
    Tsukino::Asset::AssetHandle LoadAsset(Tsukino::ECS::Scene& scene, const std::string& path);

    //! コードで作ったメッシュを、モデルのアセットとして登録します。
    //! @param  [in,out] scene    シーン
    //! @param  [in]     name     ほかと重ならない名前（同じ名前で登録し直すと置き換わる。表示中のモデルの形は変わらない）
    //! @param  [in]     mesh     メッシュ（MeshBuilder で作れる）
    //! @param  [in]     material マテリアル（albedoMap に画像のパスを書くと読み込む）
    //! @return モデルのハンドル（ModelComponent::modelHandle に入れる）
    Tsukino::Asset::AssetHandle CreateModelAsset(Tsukino::ECS::Scene&                         scene,
                                                 const std::string&                           name,
                                                 const Tsukino::GraphicsCommon::MeshData&     mesh,
                                                 const Tsukino::GraphicsCommon::MaterialData& material);

    //! モデルを置きます。
    //! @param  [in,out] scene    置き先のシーン
    //! @param  [in]     model    モデルのハンドル
    //! @param  [in]     position 位置
    //! @param  [in]     scale    大きさ
    //! @return 置いたエンティティ（TransformComponent・ModelComponent）
    Tsukino::ECS::Entity CreateModel(Tsukino::ECS::Scene&         scene,
                                     Tsukino::Asset::AssetHandle  model,
                                     const hlslpp::float3&        position,
                                     const hlslpp::float3&        scale = hlslpp::float3(1.0f, 1.0f, 1.0f));

    //--------------------------------------------------------------
    //! @brief 読み込んだ音を鳴らします。
    //! @param scene  [in] シーン
    //! @param sound  [in] LoadAsset で読んだ音（.wav / .mp3 / .flac）
    //! @param volume [in] 音量（0〜1）
    //! @param loop   [in] ループするか
    //! @param bus    [in] 属するバス（AudioManager::SetBusVolume でまとめて音量を変えられる）
    //! @return true: AudioManager::Play を呼んだ / false: 音ではない・読めていない（ログに理由を出す）
    //! @note  名前が PlaySound でないのは、Windows の mmsystem.h が PlaySound をマクロで定義しているため
    //--------------------------------------------------------------
    bool PlayAudio(Tsukino::ECS::Scene& scene, Tsukino::Asset::AssetHandle sound, float volume = 1.0f, bool loop = false, u8 bus = 0);

    //--------------------------------------------------------------
    //! @brief 画面 UI（スプライト・文字・クリック）に要る組み込みシステムを、正しい順番でまとめて登録します。
    //! @param scene [in,out] 登録先のシーン
    //! @note  AddDefaultSystems と一緒に呼ぶ（Transform・Camera・Script はそちらが登録する）。
    //!        Interaction(-6) → ScrollView(-5) → Slider・Toggle・ButtonSound(-4) → UITween(-3) → [Script(-1)] …
    //!        → Font(7) → Sprite(8) の順。マウスの判定が Script より前なので、onUpdate で同じフレームの
    //!        PointerTargetComponent::clicked を読める
    //--------------------------------------------------------------
    void AddDefaultUISystems(Tsukino::ECS::Scene& scene);

    //--------------------------------------------------------------
    //! @brief 画面 UI のカメラを置きます。
    //! @param scene               [in,out] 置き先のシーン
    //! @param referenceResolution [in]     UI を作る基準の解像度（UI の座標の幅と高さ）
    //! @return カメラのエンティティ
    //! @note  UI の座標は左上が (0, 0)、右下が referenceResolution。ウィンドウの大きさが違っても縦横比を保って
    //!        拡大し、真ん中に寄せる。(0, 0) を渡すと UI の座標 ＝ 画面のピクセル。
    //!        3D のメインカメラ（AddCamera）とは別に置く（isPrimary = false の正射影カメラ）
    //--------------------------------------------------------------
    Tsukino::ECS::Entity AddUICamera(Tsukino::ECS::Scene&  scene,
                                     const hlslpp::float2& referenceResolution = hlslpp::float2(1280.0f, 720.0f));

    //--------------------------------------------------------------
    //! @brief 単色の四角（板・ボタン・仮の絵）を画面 UI に置きます。
    //! @param scene     [in,out] 置き先のシーン
    //! @param position  [in]     左上の位置（UI の座標。parent があればその左上からのずれ）
    //! @param size      [in]     幅と高さ
    //! @param color     [in]     色（RGBA。A が 0 なら見えないが、clickable ならクリックは受ける）
    //! @param parent    [in]     親（entt::null なら無し）。親を動かすと子も付いてくる
    //! @param sortOrder [in]     前後（大きいほど手前。文字とも同じ軸で比べる）
    //! @param clickable [in]     true なら PointerTargetComponent を付ける（hovered・clicked を毎フレーム受け取る）
    //! @return 置いたエンティティ（TransformComponent・UIRectComponent・SpriteComponent、clickable なら PointerTargetComponent）
    //! @note  画像は組み込みの白（BuiltInTextures::white）。色は後から SpriteComponent::tintColor で変えられる。
    //!        基準点（UIRectComponent::pivot）は左上。真ん中で拡大させたいときは pivot と位置を自分で直す
    //--------------------------------------------------------------
    Tsukino::ECS::Entity CreateUIPanel(Tsukino::ECS::Scene&  scene,
                                       const hlslpp::float2& position,
                                       const hlslpp::float2& size,
                                       const hlslpp::float4& color,
                                       Tsukino::ECS::Entity  parent    = entt::null,
                                       int                   sortOrder = 0,
                                       bool                  clickable = false);

    //--------------------------------------------------------------
    //! @brief 文字を画面 UI に置きます。
    //! @param scene     [in,out] 置き先のシーン
    //! @param text      [in]     文字列（UTF-8。日本語可）
    //! @param position  [in]     左上の位置（UI の座標。parent があればその左上からのずれ）
    //! @param color     [in]     色（RGBA）
    //! @param parent    [in]     親（entt::null なら無し）
    //! @param sortOrder [in]     前後（大きいほど手前。板の上に出すなら板より大きくする）
    //! @param boxSize   [in]     (0, 0) なら position から左上揃えで書く。大きさを渡すと、その四角の真ん中に揃え、幅で折り返す
    //! @param scale     [in]     文字の拡大率（FontComponent::scale）
    //! @return 置いたエンティティ（TransformComponent・FontComponent、boxSize があれば UIRectComponent）
    //! @note  フォントは組み込みの日本語フォント。文字は後から FontComponent::text を書き換えれば変わる
    //--------------------------------------------------------------
    Tsukino::ECS::Entity CreateUIText(Tsukino::ECS::Scene&  scene,
                                      const std::string&    text,
                                      const hlslpp::float2& position,
                                      const hlslpp::float4& color     = hlslpp::float4(1.0f, 1.0f, 1.0f, 1.0f),
                                      Tsukino::ECS::Entity  parent    = entt::null,
                                      int                   sortOrder = 1,
                                      const hlslpp::float2& boxSize   = hlslpp::float2(0.0f, 0.0f),
                                      float                 scale     = 1.0f);
}    // namespace Tsukino::EngineIntegration
