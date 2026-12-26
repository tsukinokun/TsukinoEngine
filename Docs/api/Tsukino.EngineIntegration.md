# Tsukino.EngineIntegration の公開 API

**このファイルは自動生成です。直接編集しないでください。**

型の在処だけ知りたいときは `../api-index.md` を見る。

## 主要な型

ゲーム側から実際に触る型。メンバを全て展開している。

### Tsukino::EngineIntegration::EngineAPI

`Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/EngineAPI.hpp`

**公開関数**

| シグネチャ | 説明 |
|---|---|
| `EngineAPI(EngineContext &context)` | コンストラクタ |
| `void ChangeScene(std::unique_ptr< GameSceneBase > newScene)` | シーン遷移関数 |
| `void RegisterScene(const std::string &name, std::function< std::unique_ptr< GameSceneBase >()> factory)` | 名前で切り替えられるシーンを登録する |
| `bool ChangeScene(const std::string &name)` | 登録した名前のシーンへ遷移する |
| `bool ProcessMessages()` | メッセージ処理関数 |
| `void Update(float deltaTime)` |  |
| `void Render()` | 描画関数 |

### Tsukino::EngineIntegration::EngineContext

`Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/EngineContext.hpp`

**公開メンバ**

| メンバ | 説明 |
|---|---|
| `Tsukino::Renderer::Renderer * renderer` |  |
| `Tsukino::Core::Window * window` |  |
| `Tsukino::Input::InputSystem * inputSystem` |  |
| `Tsukino::Input::TextInputSystem * textInputSystem` |  |
| `Tsukino::Asset::AssetManager * assetManager` |  |
| `Tsukino::BuiltIn::BuiltInAssets * builtinAssets` |  |
| `GameSceneManager * gameSceneManager` |  |
| `Tsukino::Audio::AudioManager * audioManager` |  |
| `Tsukino::Engine::ECS::Prefab::PrefabFactory * prefabFactory` |  |
| `Tsukino::BuiltIn::ECS::EffectSystem * effectSystem` |  |
| `Tsukino::BuiltIn::ECS::PhysicsSystem * physicsSystem` |  |

### Tsukino::EngineIntegration::EngineIntegration

`Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/EngineIntegration.hpp`

**公開関数**

| シグネチャ | 説明 |
|---|---|
| `EngineIntegration()` | コンストラクタ |
| `~EngineIntegration()` | デストラクタ |
| `EngineIntegration(const EngineIntegration &)=delete` |  |
| `EngineIntegration & operator=(const EngineIntegration &)=delete` |  |
| `EngineIntegration(EngineIntegration &&)=delete` |  |
| `EngineIntegration & operator=(EngineIntegration &&)=delete` |  |
| `bool Initialize(int width, int height, const std::string &title="TsukinoEngine", Tsukino::Core::Window::WindowStyle style=Tsukino::Core::Window::WindowStyle::Default, const Tsukino::Renderer::GraphicsDeviceOptions &deviceOptions={})` | エンジンの初期化関数 |
| `EngineContext & GetContext()` | エンジン全体で共有されるクラスを取得する関数 |

### Tsukino::EngineIntegration::GameSceneBase

`Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/Scene/GameSceneBase.hpp`

**公開関数**

| シグネチャ | 説明 |
|---|---|
| `~GameSceneBase()=default` | デフォルトコンストラクタ |
| `void Initialize(Tsukino::EngineIntegration::EngineAPI &api, Tsukino::EngineIntegration::EngineContext *context)` | シーンの初期化インターフェース（外部から呼ばれる非仮想関数） |
| `void OnUpdate(Tsukino::EngineIntegration::EngineAPI &api, float deltaTime)=0` | シーンの更新インターフェース |
| `void OnExit()=0` | シーンの終了インターフェース |
| `Tsukino::ECS::Scene & GetScene()` | シーンへのアクセス |

### Tsukino::EngineIntegration::GameSceneManager

`Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/Scene/GameSceneManager.hpp`

**公開関数**

| シグネチャ | 説明 |
|---|---|
| `GameSceneManager()` | コンストラクタ |
| `~GameSceneManager()` | デストラクタ |
| `GameSceneManager(const GameSceneManager &)=delete` |  |
| `GameSceneManager & operator=(const GameSceneManager &)=delete` |  |
| `GameSceneManager(GameSceneManager &&)=delete` |  |
| `GameSceneManager & operator=(GameSceneManager &&)=delete` |  |
| `void Initialize(EngineContext *context)` | 初期化 |
| `void ChangeScene(std::unique_ptr< GameSceneBase > newScene)` | 次のシーンへの遷移を予約する |
| `void RegisterScene(const std::string &name, SceneFactory factory)` | 名前で切り替えられるシーンを登録する |
| `bool ChangeScene(const std::string &name)` | 登録した名前のシーンへの遷移を予約する |
| `void Update(Tsukino::EngineIntegration::EngineAPI &api, float deltaTime)` | シーンの更新 |
| `GameSceneBase * GetCurrentScene() const` | 現在アクティブなシーンを取得する |

## 全公開型の索引

メンバ名のみ。詳細が要るときはヘッダを開く。

- **Tsukino::BuiltIn::ECS::AmbientParticleSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/AmbientParticleSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::AnimationSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/AnimationSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::AnimationSystem::ChannelTableKey** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/AnimationSystem.hpp`
  - animation, skeleton, operator==()
- **Tsukino::BuiltIn::ECS::AnimationSystem::ChannelTableKeyHash** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/AnimationSystem.hpp`
  - operator()()
- **Tsukino::BuiltIn::ECS::AudioSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/AudioSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::BloomSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/BloomSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::BoneFollowColliderSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/BoneFollowColliderSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::BurstParticleSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/BurstParticleSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::CameraSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/CameraSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::ClipRangeTicks** — `Tsukino.EngineIntegration/src/ECS/System/AnimationSystem.cpp`
  - start, end
- **Tsukino::BuiltIn::ECS::EffectSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/EffectSystem.hpp`
  - EffectSystem(), ~EffectSystem(), Update(), RenderPostWorld(), PlayEffect(), StopEffect(), PauseHandle(), ResumeHandle(), IsPlaying(), SetPlaySpeed(), SendTrigger(), StopAllEffects(), IsInitialized(), Initialize(), Finalize()
- **Tsukino::BuiltIn::ECS::FogSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/FogSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::FontRendererSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/FontRendererSystem.hpp`
  - FontRendererSystem(), ~FontRendererSystem(), Update()
- **Tsukino::BuiltIn::ECS::FontRendererSystem::DrawEntry** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/FontRendererSystem.hpp`
  - atlas, text, position, origin, color, outlineColor, outlineWidth, scale, rotation, pixelSnap, rasterScale, sortOrder, hasClip, clipRect
- **Tsukino::BuiltIn::ECS::HeightmapGenerationSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/HeightmapGenerationSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::InteractionSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/InteractionSystem.hpp`
  - Update(), HitTest()
- **Tsukino::BuiltIn::ECS::LifetimeSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/LifetimeSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::LightSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/LightSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::ModelSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/ModelSystem.hpp`
  - ~ModelSystem(), Update()
- **Tsukino::BuiltIn::ECS::MotionBlurSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/MotionBlurSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::MotionVectorSnapshotSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/MotionVectorSnapshotSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::PhysicsSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/PhysicsSystem.hpp`
  - PhysicsSystem(), ~PhysicsSystem(), Update(), OverlapCapsule(), SetDebugDrawEnabled(), SetUnitsPerMeter(), SetContactTolerances()
- **Tsukino::BuiltIn::ECS::ScriptComponent** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/Script/ScriptComponent.hpp`
  - onStart, onUpdate, onCollisionEnter, started
- **Tsukino::BuiltIn::ECS::ScriptContext** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/Script/ScriptComponent.hpp`
  - scene, registry, engine, entity, time, Get(), TryGet(), Destroy(), DestroySelf()
- **Tsukino::BuiltIn::ECS::ScriptSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/ScriptSystem.hpp`
  - ScriptSystem(), Update()
- **Tsukino::BuiltIn::ECS::ScrollViewSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/ScrollViewSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::SkyAtmosphereSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/SkyAtmosphereSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::SphereColorGradeSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/SphereColorGradeSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::SpriteRenderSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/SpriteRendererSystem.hpp`
  - SpriteRenderSystem(), ~SpriteRenderSystem(), Update()
- **Tsukino::BuiltIn::ECS::SpriteRenderSystem::SpriteEntry** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/SpriteRendererSystem.hpp`
  - sortOrder, sequence, cmd
- **Tsukino::BuiltIn::ECS::TransformSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/TransformSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::UIButtonSoundSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/UIButtonSoundSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::UISliderSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/UISliderSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::UIToggleSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/UIToggleSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::UITweenSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/UITweenSystem.hpp`
  - Update()
- **Tsukino::BuiltIn::ECS::WorldAnchorSystem** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/WorldAnchorSystem.hpp`
  - Update()
- **Tsukino::EngineIntegration::EffectFileInterface** — `Tsukino.EngineIntegration/src/IO/EffectFileInterface.hpp`
  - SetBaseDirectory(), OpenRead(), OpenWrite()
- **Tsukino::EngineIntegration::EffectFileReader** — `Tsukino.EngineIntegration/src/IO/EffectFileInterface.hpp`
  - EffectFileReader(), Read(), Seek(), GetPosition(), GetLength()
- **Tsukino::EngineIntegration::EngineAPI** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/EngineAPI.hpp`
  - EngineAPI(), ChangeScene(), RegisterScene(), ChangeScene(), ProcessMessages(), Update(), Render()
- **Tsukino::EngineIntegration::EngineContext** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/EngineContext.hpp`
  - renderer, window, inputSystem, textInputSystem, assetManager, builtinAssets, gameSceneManager, audioManager, prefabFactory, effectSystem, physicsSystem
- **Tsukino::EngineIntegration::EngineIntegration** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/EngineIntegration.hpp`
  - EngineIntegration(), ~EngineIntegration(), EngineIntegration(), operator=(), EngineIntegration(), operator=(), Initialize(), GetContext()
- **Tsukino::EngineIntegration::GameSceneBase** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/Scene/GameSceneBase.hpp`
  - ~GameSceneBase(), Initialize(), OnUpdate(), OnExit(), GetScene()
- **Tsukino::EngineIntegration::GameSceneManager** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/Scene/GameSceneManager.hpp`
  - GameSceneManager(), ~GameSceneManager(), GameSceneManager(), operator=(), GameSceneManager(), operator=(), Initialize(), ChangeScene(), RegisterScene(), ChangeScene(), Update(), GetCurrentScene()
- **Tsukino::EngineIntegration::RendererPhysicsDebugDraw** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/Physics/RendererPhysicsDebugDraw.hpp`
  - RendererPhysicsDebugDraw(), DrawLine(), DrawTriangle()

## 列挙型

- **Tsukino::EngineIntegration::PhysicsBody** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/Scene/SceneHelpers.hpp` — CreatePrimitive で付ける物理の種類
  - `None` — 見た目だけ（当たり判定も剛体も付けない）
  - `Static` — 動かない（床・壁）
  - `Dynamic` — 重力と衝突で動く。位置は物理が毎フレーム上書きする
  - `Kinematic` — 自分で TransformComponent::position を書き換えて動かす。物理はそこへ付いてくる
- **Tsukino::EngineIntegration::PrimitiveShape** — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/Scene/SceneHelpers.hpp` — CreatePrimitive で置く形（組み込みモデル。いずれも原点中心・大きさ 1）
  - `Cube` — 立方体（1 x 1 x 1）
  - `Plane` — 平面（XZ の 1 x 1、Y = 0、+Y 向き）
  - `Sphere` — 球（直径 1）

## 型の別名

- `using Tsukino::BuiltIn::ECS::DirectionalLightSystem = LightSystem` — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/System/LightSystem.hpp` — 旧名（DirectionalLightSystem）のエイリアス

## 名前空間の関数

### Tsukino::BuiltIn::ECS — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/ECS/BoneLookup.hpp`

| シグネチャ | 説明 |
|---|---|
| `void ResolveBoneNodeIndex(Tsukino::EngineIntegration::EngineContext *ctx, Tsukino::ECS::Registry &registry, Tsukino::ECS::Entity modelEntity, const std::string &boneName, Tsukino::Asset::AssetHandle &resolvedAgainstModel, Tsukino::u32 &outNodeIndex)` | エンティティのModelComponentが指すモデルに対し、名前でボーンのnodeIndexを解決する。 resolvedAgainstModelが対象モデルと一致していれば何もしない（毎フレームの名前検索を避ける） |

### Tsukino::EngineIntegration — `Tsukino.EngineIntegration/include/Tsukino/EngineIntegration/Scene/SceneHelpers.hpp`

| シグネチャ | 説明 |
|---|---|
| `Tsukino::ECS::Entity AddCamera(Tsukino::ECS::Scene &scene, const hlslpp::float3 &eye, const hlslpp::float3 &target)` | 注視点を見るメインカメラを置きます。 |
| `void AddDefaultSystems(Tsukino::ECS::Scene &scene)` | 3D ゲームに要る組み込みシステムを、正しい順番でまとめて登録します。 |
| `void AddDefaultUISystems(Tsukino::ECS::Scene &scene)` | 画面 UI（スプライト・文字・クリック）に要る組み込みシステムを、正しい順番でまとめて登録します。 |
| `Tsukino::ECS::Entity AddDirectionalLight(Tsukino::ECS::Scene &scene, const hlslpp::float3 &direction=hlslpp::float3(0.4f, -1.0f, 0.6f), float intensity=3.0f)` | 影を落とすディレクショナルライトを置きます（無いと通常のモデルは真っ暗）。 |
| `Tsukino::ECS::Entity AddUICamera(Tsukino::ECS::Scene &scene, const hlslpp::float2 &referenceResolution=hlslpp::float2(1280.0f, 720.0f))` | 画面 UI のカメラを置きます。 |
| `void AttachPrimitive(Tsukino::ECS::Scene &scene, Tsukino::ECS::Entity entity, PrimitiveShape shape, PhysicsBody body=PhysicsBody::None)` | 既にあるエンティティ（Prefab から作ったものなど）に、基本図形の見た目と物理を付けます。 |
| `Tsukino::ECS::Entity CreateModel(Tsukino::ECS::Scene &scene, Tsukino::Asset::AssetHandle model, const hlslpp::float3 &position, const hlslpp::float3 &scale)` | モデルを置きます。 |
| `Tsukino::Asset::AssetHandle CreateModelAsset(Tsukino::ECS::Scene &scene, const std::string &name, const Tsukino::GraphicsCommon::MeshData &mesh, const Tsukino::GraphicsCommon::MaterialData &material)` | コードで作ったメッシュを、モデルのアセットとして登録します。 |
| `Tsukino::ECS::Entity CreatePrimitive(Tsukino::ECS::Scene &scene, PrimitiveShape shape, const hlslpp::float3 &position, const hlslpp::float3 &scale=hlslpp::float3(1.0f, 1.0f, 1.0f), PhysicsBody body=PhysicsBody::None)` | 基本図形を置きます（Unity の GameObject.CreatePrimitive に当たる）。 |
| `Tsukino::ECS::Entity CreateUIPanel(Tsukino::ECS::Scene &scene, const hlslpp::float2 &position, const hlslpp::float2 &size, const hlslpp::float4 &color, Tsukino::ECS::Entity parent=entt::null, int sortOrder=0, bool clickable=false)` | 単色の四角（板・ボタン・仮の絵）を画面 UI に置きます。 |
| `Tsukino::ECS::Entity CreateUIText(Tsukino::ECS::Scene &scene, const std::string &text, const hlslpp::float2 &position, const hlslpp::float4 &color=hlslpp::float4(1.0f, 1.0f, 1.0f, 1.0f), Tsukino::ECS::Entity parent=entt::null, int sortOrder=1, const hlslpp::float2 &boxSize=hlslpp::float2(0.0f, 0.0f), float scale=1.0f)` | 文字を画面 UI に置きます。 |
| `EngineContext & GetEngineContext(Tsukino::ECS::Scene &scene)` | シーンのエンジンコンテキスト（AssetManager・AudioManager など）を取得します。 |
| `Tsukino::Asset::AssetHandle LoadAsset(Tsukino::ECS::Scene &scene, const std::string &path)` | アセットを読み込みます（モデル・音・テクスチャ・シェーダーなど、拡張子で種類が決まる）。 |
| `bool PlayAudio(Tsukino::ECS::Scene &scene, Tsukino::Asset::AssetHandle sound, float volume=1.0f, bool loop=false, u8 bus=0)` | 読み込んだ音を鳴らします。 |
