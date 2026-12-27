# Making a game with TsukinoEngine

Everything needed to write game code is here. **Write from this file alone; do not open engine headers, .cpp files or recipes first.**
Only if something is missing, see "Looking further" at the end. Never read `External/` (Jolt, entt, bgfx, ...).

## Starting a game repository

Add the engine as a submodule at `External/TsukinoEngine` and use the `premake5.lua` from README.md ("自作ゲームからエンジンを使う");
add `targetdir ("bin/%{cfg.buildcfg}")`, `files { "src/**.cpp", "src/**.hpp" }`, `includedirs { "src" }`.
`build.bat`: same as the engine's, but run `External\TsukinoEngine\vendor\premake5.exe vs2022` from the game root on every build
(new files are picked up) and build `.build\<Game>.sln`. The first game build compiles the whole engine again (10–15 min); later builds take seconds.
Debug runs with the game root as working directory. Add `.build/ bin/ bin-int/ packages/ Logs/ Cache/` to `.gitignore` (`Cache/` is the asset import cache). `main` (one file, include `<SDL3/SDL_main.h>` there only):

```cpp
int main(int, char*[]) {
    Tsukino::Core::Log::SetLogFile("Logs/Game.log");             // first, or warnings are invisible outside a debugger
    Tsukino::EngineIntegration::EngineIntegration engine;        // <Tsukino/EngineIntegration/EngineIntegration.hpp>
    if(!engine.Initialize(1280, 720, "Title")) return EXIT_FAILURE;
    Tsukino::EngineIntegration::EngineAPI api(engine.GetContext());   // <Tsukino/EngineIntegration/EngineAPI.hpp>
    api.ChangeScene(std::make_unique<MyScene>());
    auto last = std::chrono::steady_clock::now();
    while(api.ProcessMessages()) {
        auto now = std::chrono::steady_clock::now();
        float dt = std::min(std::chrono::duration<float>(now - last).count(), 1.0f / 15.0f);   // measured, clamped
        last = now;
        api.Update(dt);
        api.Render();
    }
    return 0;
}
```

In Release, assets are found next to the exe, but `DataTable`, `JsonFile` and `FileSystem` read relative paths from the working directory, which
differs when started from a shortcut. Put `std::filesystem::current_path(Tsukino::IO::FileSystem::GetAssetRootPath().ToStdPath());` first in `main`.

Check a run without a person: add a `--frames=N` argument that breaks the loop, then read the log; screenshots with
`Tools/Diagnostics/capture-window.ps1 -Exe <exe> -Cwd <game root> -Out Logs/shot.png [-Arg "..."] [-Wait 10]`.

## Writing a scene (no custom System classes or extra headers needed)

A scene derives from `GameSceneBase`: build it in `OnInitialize(EngineAPI&)`, and `OnUpdate(EngineAPI&, float dt)` calls `m_scene.Update(dt);`.
Entity behaviour goes in `ScriptComponent` lambdas.

```cpp
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/EngineIntegration/ECS/Script/ScriptComponent.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>   // built-ins: Tsukino/BuiltIn/ECS/Component/<Type>.hpp
#include <Tsukino/Core/Log.hpp>
using namespace Tsukino::EngineIntegration;   // SceneHelpers functions and enums
using namespace Tsukino::BuiltIn::ECS;        // built-in components, ScriptComponent, ScriptContext

void MyScene::OnInitialize(Tsukino::EngineIntegration::EngineAPI&) {
    auto& registry = m_scene.GetRegistry();
    AddDefaultSystems(m_scene);                       // all built-in systems in the right order (Script, Audio, Lifetime included)
    AddCamera(m_scene, hlslpp::float3(0, 5, -10), hlslpp::float3(0, 1, 0));
    AddDirectionalLight(m_scene);                     // without it models render black
    CreatePrimitive(m_scene, PrimitiveShape::Plane, hlslpp::float3(0, 0, 0), hlslpp::float3(20, 1, 20), PhysicsBody::Static);

    Tsukino::ECS::Entity ball = CreatePrimitive(m_scene, PrimitiveShape::Sphere, hlslpp::float3(0, 3, 0), hlslpp::float3(1, 1, 1), PhysicsBody::Dynamic);
    auto sound   = LoadAsset(m_scene, "Assets/Sounds/hit.wav");
    auto& script = registry.AddComponent<ScriptComponent>(ball);
    script.onStart          = [](ScriptContext& ctx) { /* once, on the first update */ };
    script.onUpdate         = [timer = 0.0f](ScriptContext& ctx, float dt) mutable { timer += dt; };   // lambda state persists
    script.onCollisionEnter = [sound](ScriptContext& ctx, Tsukino::ECS::Entity other) { PlayAudio(ctx.scene, sound); };
}
```

- `ScriptContext`: `scene` `registry` `engine` (EngineContext&) `entity` (self) `time` (seconds) `Get<T>()` `TryGet<T>()` (nullptr if absent) `Destroy(e)` `DestroySelf()`.
- To use another entity, capture its `Entity` by value (`[ball](…)`) and check `ctx.registry.IsValid(ball)` first.
- Lambdas may create entities, add components and destroy (deferred).
- Values to read from outside (counts etc.): make them scene members and capture `this`.
- A header that only needs `Entity`: `<Tsukino/Core/ECS/Entity/Entity.hpp>`. Sources are plain UTF-8 (no BOM needed; `/utf-8` is set).

## Functions (`Tsukino/EngineIntegration/Scene/SceneHelpers.hpp`, namespace `Tsukino::EngineIntegration`)

Namespaces: `Scene` `Entity` `Registry` `EntityRef` are `Tsukino::ECS`; `AssetHandle` `AssetRef` are `Tsukino::Asset`; `float3` `float4` `quaternion` are `hlslpp`.
`MeshBuilder` `MeshData` `MaterialData` are `Tsukino::GraphicsCommon` (`Tsukino/GraphicsCommon/Mesh/MeshBuilder.hpp`: `AddBox` `AddLathe` `AddRibbon` `AddGrid`, then `Build()`).
Read hlslpp components with `float(v.x)`; build values with `hlslpp::float4(r, g, b, a)` (no `hlslpp::store` needed).

```cpp
void           AddDefaultSystems(Scene&);   // Script -1, Physics 0, Transform 1, Camera 2, Model 3, Light 4, Audio 5, Lifetime 6
Entity         AddCamera(Scene&, const float3& eye, const float3& target);
Entity         AddDirectionalLight(Scene&, const float3& direction = {0.4,-1,0.6}, float intensity = 3);
Entity         CreatePrimitive(Scene&, PrimitiveShape /*Cube|Plane|Sphere*/, const float3& position, const float3& scale = {1,1,1},
                               PhysicsBody = PhysicsBody::None /*None|Static|Dynamic|Kinematic*/);   // model + collider sized to scale + rigidbody
void           AttachPrimitive(Scene&, Entity, PrimitiveShape, PhysicsBody = None);   // for existing entities (e.g. from a Prefab); uses Transform scale
AssetHandle    CreateModelAsset(Scene&, const std::string& name /*unique*/, const MeshData&, const MaterialData&);   // mesh made in code (MeshBuilder)
Entity         CreateModel(Scene&, AssetHandle model, const float3& position, const float3& scale = {1,1,1});
EngineContext& GetEngineContext(Scene&);   // assetManager audioManager renderer inputSystem prefabFactory builtinAssets (in lambdas: ctx.engine)
AssetHandle    LoadAsset(Scene&, const std::string& path);   // "Assets/…"; on failure handle.IsValid() is false and the log says why
bool           PlayAudio(Scene&, AssetHandle sound, float volume = 1, bool loop = false, u8 bus = 0);   // true if played; volume per bus: audioManager->SetBusVolume(bus, v)
```

Also: `scene.CreateEntity()` / `scene.DestroyEntity(e)` (deferred) / `registry.AddComponent<T>(e)` `GetComponent<T>(e)` `HasComponent<T>(e)`
`try_get<T>(e)` `RemoveComponent<T>(e)` `IsValid(e)` / `for(auto e : registry.View<A, B>())` (do not add or remove A/B while iterating) /
custom system `scene.AddSystem(std::make_shared<S>(), priority)` (`Tsukino::ECS::ISystem::Update(Registry&, float)`) /
keys `ctx.engine.inputSystem->IsKeyDown(Tsukino::Input::KeyCode::Space)` (`IsKeyPressed` = this frame only) /
background `GetEngineContext(scene).renderer->SetClearColor(r, g, b, 1)` / quit `GetEngineContext(scene).window->RequestClose()` / web page `Core::Window::OpenUrl("https://...")` (only when the player presses something) / log `Tsukino::Core::Log::Info/Warn/Error(std::string)`.

## Main components (namespace `Tsukino::BuiltIn::ECS`)

| Type | Main fields |
|---|---|
| `TransformComponent` | `float3 position` `quaternion rotation` `float3 scale` `EntityRef parent` `bool dirty` `worldMatrix` (read-only) |
| `ModelComponent` | `AssetRef modelHandle` `bool visible` `float opacity` |
| `CollisionComponent` | `ColliderType type` (`Box`/`Sphere`/`Capsule`) `float3 extent` (half size) `float3 offsetPosition` `bool isSensor` |
| `RigidbodyComponent` | `RigidbodyType type` (`Static`/`Dynamic`/`Kinematic`) `mass` `friction` `restitution` `gravityFactor` `float3 force` `freezeRotationX/Y/Z` `isGrounded` (read-only) |
| `ImpulseRequestComponent` | `float3 impulse` `float3 angularImpulse` (applied once on the next physics update, then removed) |
| `LifetimeComponent` | `float remaining` (seconds; destroyed at 0) |
| `CustomShaderComponent` | `AssetRef pixelShader` `AssetRef vertexShader` `std::array<float4, 4> params` (assign `LoadAsset` results to `AssetRef`) |
| `MaterialPropertyBlockComponent` | `std::optional<float4> baseColor` `std::optional<float3> emissive` `metallic` `roughness` (just a colour change: no shader needed) |
| `SurfaceGradeComponent` | `float saturation` `float3 tint` (fades every PBR surface in the scene; one per scene; Unlit and Toon materials keep their colour) |
| `SurfaceGradeVolumeComponent` | `radius` `softness` `strength` (sphere at the Transform position that undoes the fade; up to 32) |
| `SurfaceGradeMaskComponent` | `TextureHandle texture` `float2 origin` `float2 size` (top-down image over XZ that undoes the fade, for any number of places; make it with `RenderResources::CreateTexture`) |

## Behaviour you cannot guess

- After changing `position` / `rotation` / `scale`, set `dirty = true` or nothing updates. Left-handed (+X right, +Y up, +Z forward), 1 unit = 1 m.
- Built-in models are centred, size 1 (Plane is 1×1 on XZ, facing up). Resize with scale.
- Collider `extent` is half size and ignores scale. CreatePrimitive derives it from scale (Cube: scale/2; Sphere: max scale is the diameter;
  Plane: a 1-thick box whose top is at position.y). Fix extent yourself if you change scale later. `isSensor` detects overlap without pushing.
- **Dynamic** bodies fall (gravity -9.81) and physics overwrites their position every frame. Move them with ImpulseRequestComponent or `force`.
  `linearVelocity` is read back from physics; writing it does nothing. `restitution` defaults to 0; rotation is frozen on all axes by default.
- **Kinematic** bodies: write `position` yourself (and `dirty = true`); physics follows.
- **Collision events** (onCollisionEnter) fire for Dynamic×Static, Dynamic×Dynamic, Kinematic×Dynamic, and Dynamic or Kinematic × sensor.
  **Not for Kinematic×Static or Kinematic×Kinematic** (make the target a sensor). Once when contact starts; there is no exit event.
  If both have a ScriptComponent, each gets one call (`other` is the other entity). Called synchronously during the physics update.
- **Shadows reach only `shadow.distance` from the camera** (`DirectionalLightComponent::shadow`, default 150 = 1 unit is 1 m).
  If the world is larger or the camera is far from what it looks at, raise `distance` (and `splitStart` to about the camera's
  distance to the subject); otherwise most of the scene casts no shadow, and the log warns `ShadowPass: N of M shadow casters
  are outside every cascade`. In a Prefab: `"shadow": { "distance": 1400, "splitStart": 400 }`.
- **Destroy is deferred**: `IsValid` stays true for the rest of the frame. Keep your own count. Never call `Registry::DestroyEntity` (immediate) in a system.

## 2D / screen UI (sprites, text, clicks)

Screen UI needs both system sets, a UI camera, and is placed in **UI coordinates: top-left (0,0), bottom-right = reference resolution**
(the window is fitted keeping the aspect ratio). Panels and text are ordinary entities; parent them to move them together.

```cpp
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>

AddDefaultSystems(m_scene);                       // still needed: Transform, Camera, Script, Audio
AddDefaultUISystems(m_scene);                     // Interaction -6 … UITween -3, Font 7, Sprite 8
AddUICamera(m_scene, hlslpp::float2(1280, 720));  // no AddCamera / light needed for a 2D-only game
Entity card  = CreateUIPanel(m_scene, hlslpp::float2(40, 450), hlslpp::float2(180, 220), hlslpp::float4(0.3f, 0.4f, 0.35f, 1),
                             entt::null, /*sortOrder*/ 2, /*clickable*/ true);
CreateUIText(m_scene, "ジン", hlslpp::float2(0, 10), hlslpp::float4(1, 1, 1, 1), card, /*sortOrder*/ 3,
             /*boxSize: centre + wrap inside*/ hlslpp::float2(180, 50), /*scale*/ 0.7f);
// every frame, after m_scene.Update(dt) or in a ScriptComponent:
if(registry.GetComponent<PointerTargetComponent>(card).clicked) { /* … */ }
```

```cpp
void   AddDefaultUISystems(Scene&);
Entity AddUICamera(Scene&, const float2& referenceResolution = {1280,720});   // {0,0}: UI coordinates = pixels
Entity CreateUIPanel(Scene&, const float2& topLeft, const float2& size, const float4& color,
                     Entity parent = entt::null, int sortOrder = 0, bool clickable = false);   // white built-in texture tinted by color
Entity CreateUIText(Scene&, const std::string& text, const float2& topLeft, const float4& color = {1,1,1,1},
                    Entity parent = entt::null, int sortOrder = 1, const float2& boxSize = {0,0}, float scale = 1);
```

- Positions are the **top-left corner**, relative to the parent's top-left when there is a parent (helpers set `UIRectComponent::pivot` to 0,0).
- **Front/back is `sortOrder` only** (higher = in front), shared by sprites and text. Give text a higher `sortOrder` than its panel or it is hidden.
- **A sprite with no texture draws nothing.** For plain colours use `CreateUIPanel` (or `builtinAssets->textures.white` + `tintColor`).
  Images: `sprite.textureHandle = LoadAsset(scene, "Assets/Textures/x.png")` (png/jpg are converted and cached on first load).
- Change colour later with `SpriteComponent::tintColor`, text with `FontComponent::text` / `color`. Text uses the built-in Japanese font.
- **Colours are linear**, not the sRGB values a colour picker shows: `tintColor` / font `color` are converted to sRGB on output, so
  picked values look washed out (0.16 shows as about 0.44). Convert each channel with `std::pow(c, 2.2f)` (alpha unchanged).
- `PointerTargetComponent` (`hovered` `clicked` `pressed` `hoverEntered` `hoverExited`) is written by InteractionSystem for the topmost
  sprite under the mouse only: a panel in front (e.g. a dimming overlay) blocks clicks to everything behind it
  (`SpriteComponent::raycastTarget = false` lets clicks through). Clicks on a child sprite go to the nearest ancestor with the component.
- `clicked` is true only in the frame the button went down. Destroying and re-creating UI in response is fine (destroy is deferred).
- Other UI parts (code only, not in Prefab JSON): `UITweenComponent` `UIButtonFeedbackComponent` `UIToggleComponent` `UISliderComponent`
  `ScrollViewComponent` `UIClipComponent` `UICanvasGroupComponent` (alpha of a subtree) — see their headers via `Docs/api-index.md`.
- `UIClipComponent` clips to the **rectangle** only, so a glow sweeping over a button also lights the transparent margins of
  its image. To draw only inside the image's shape, set `SpriteComponent::maskSource = button` on the glow sprite (screen
  space only; the mask's whole image is used, its 9-slice / fill / uvRect are ignored). It also hides everything outside the
  button, so no `UIClipComponent` is needed.

### Pixel art and textures rewritten at run time

```cpp
#include <Tsukino/Renderer/Renderer.hpp>          // RenderResources comes from here
#include <Tsukino/Renderer/RenderResources.hpp>
using Tsukino::GraphicsCommon::TextureFormat;
auto& resources = GetEngineContext(m_scene).renderer->GetResources();
Tsukino::Renderer::TextureHandle canvas = resources.CreateTexture(64, 48, TextureFormat::RGBA8_sRGB, pixels.data(), 64 * 4);
auto& sprite    = registry.GetComponent<SpriteComponent>(CreateUIPanel(m_scene, {0, 0}, {256, 192}, {1, 1, 1, 1}));
sprite.texture  = canvas;                          // used instead of textureHandle
sprite.sampling = SpriteSampling::Point;           // keeps pixels square when enlarged (default Linear blurs)
resources.UpdateTexture(canvas, x, y, 1, 1, rgba, 4);   // any rectangle, any time; the sprite needs no change
resources.DestroyTexture(canvas);                  // yours to free
```

- Use `RGBA8_sRGB` for ordinary image bytes. Only textures from `CreateTexture` can be updated; ones loaded from files cannot.
- To read a file's pixels on the CPU: `Tsukino::Asset::LoadImagePixels("Assets/a.jpg", image)` in
  `<Tsukino/Engine/Asset/Texture/ImageFile.hpp>` (RGBA8, sRGB). `ResizeImagePixels` crops and shrinks with area averaging. Both skip the asset cache;
  pass the result to `CreateTexture`. To only show a file, use `LoadAsset` instead.
- To remove UI at once from `OnUpdate` before `m_scene.Update` (outside systems), `registry.DestroyEntity(e)` is allowed;
  `scene.DestroyEntity` leaves it on screen for one more frame.

## Desktop companion (small window that stays on the desktop)

```cpp
engine.Initialize(300, 240, "Pet", Tsukino::Core::Window::WindowStyle::Popup);   // no border
window.SetTopmost(true);
window.SetTaskbarVisible(false);                   // no taskbar button (Windows); call before the first Render
window.SetGlobalMouseCallback([&](Tsukino::Input::KeyCode button, bool pressed) { /* clicks anywhere on the PC */ });
window.SetGlobalKeyPressCallback([&] { /* some key was pressed anywhere on the PC */ });
```

- `Window::GetBounds` / `SetBounds` (screen coordinates), `GetWorkArea()` / `GetWorkArea(bounds)` (the screen minus the taskbar; clamp a saved
  position with the second one), `GetCursorScreenPosition`, `GetDisplayScale` (1.5 at 150%: multiply sizes by it, windows are in pixels).
- Dragging a borderless window: on press remember the cursor and `GetBounds()`, then `SetBounds` by the cursor's movement.
- After `SetBounds` changes the size, call `api.ProcessMessages()` once before `Update` / `Render`, or that frame is stretched.
- Save power: call `api.Update` + `api.Render` only when something changed, and sleep about 30 ms per loop. **Skip both or neither**
  (`Update` queues the draw commands that `Render` consumes). **Draw 3 frames after each change**: a rendered frame reaches the screen
  only when the next one starts, and a resize takes one more. In skipped loops call `inputSystem->Update()` so key presses do not repeat.
- `SetGlobalMouseCallback` runs inside `ProcessMessages`, reports buttons only (no position, no keyboard) and does not slow other apps.
  `SetGlobalKeyPressCallback` works the same way for the keyboard. It is for counting: it never tells which key, and a held key counts once.
  Input to windows running as administrator may not arrive. Pass `nullptr` to stop.
- The first click on an unfocused window is swallowed unless `SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1")` is set before `Initialize`.
- `WindowStyle::ClickThrough` installs global mouse **and keyboard** hooks; a plain rectangular companion does not need it.
  Its background is **not see-through** at present: the final tonemap pass writes alpha 1, so a cleared area shows black.

## Custom shader

1. Put `Assets/Shaders/<name>.ps.sc` in place and add one line `tsukino_shaders("Assets/Shaders")` directly under `project "Game"` in the game's
   `premake5.lua` (outside any filter, e.g. after `tsukino_link()`). Shaders compile during the build; syntax errors show as build errors.
2. Minimal shader (keep the `$input` line as is; it matches the built-in vertex shader):
   ```glsl
   $input v_worldPos, v_normal, v_texcoord0, v_curClip, v_prevClip
   #include <bgfx_shader.sh>
   uniform vec4 u_user0[4];
   void main() { gl_FragColor = u_user0[0]; }
   ```
3. On an entity with a ModelComponent: `registry.AddComponent<CustomShaderComponent>(e).pixelShader = LoadAsset(scene, "Assets/Shaders/<name>.ps.sc");`.
   `params[0..3]` reach `u_user0[0..3]` (update every frame if needed, e.g. from `ctx.time` in onUpdate). No lighting or shadows.

## Prefab (JSON): one file with a reference, complete example

`Assets/Prefabs/Pair.json` (keys are entity names, then component type names; `"#Name"` refers to another entity in the same file):

```json
{ "Entities": {
    "Center": { "Components": {
        "TransformComponent": { "position": {"x":0,"y":1,"z":0}, "rotation": {"x":0,"y":0,"z":0,"w":1}, "scale": {"x":1,"y":1,"z":1} } } },
    "Mover": { "Components": {
        "TransformComponent": { "position": {"x":2,"y":1,"z":0}, "rotation": {"x":0,"y":0,"z":0,"w":1}, "scale": {"x":1,"y":1,"z":1} },
        "OrbitComponent": { "center": "#Center", "radius": 1.5 } } } } }
```

```cpp
#include <Tsukino/Engine/ECS/Prefab/PrefabFactory.hpp>   // needed to use prefabFactory (EngineContext only forward-declares it)
#include <Tsukino/Core/ECS/EntityRef/EntityRef.hpp>
#include <cereal/cereal.hpp>
struct OrbitComponent { Tsukino::ECS::EntityRef center; float radius = 1.0f; };
template <class Archive> void load(Archive& archive, OrbitComponent& c) {   // same namespace as the type; every field read here must be in the JSON
    archive(cereal::make_nvp("center", c.center), cereal::make_nvp("radius", c.radius));
}
// in OnInitialize
auto& factory = *GetEngineContext(m_scene).prefabFactory;
factory.RegisterComponent<OrbitComponent>("OrbitComponent");   // before InstantiateGroup; built-ins are registered by type name
auto entities = factory.InstantiateGroup("Assets/Prefabs/Pair.json", registry);   // name -> Entity
AttachPrimitive(m_scene, entities["Center"], PrimitiveShape::Cube);   // visuals can be added in code instead of JSON
// entities["Mover"]'s OrbitComponent::center now refers to Center
```

- `EntityRef` resolves `"#Name"` only for types with a `load`. It converts to `Entity` (pass it to `IsValid` etc.); set it in code with `c.center = entity;`.
- `{}` attaches a component with defaults. A string value instead of an object is read as a file path. A single prefab: `factory.Instantiate(path, registry)`
  with `{"Components": {…}}`. Missing fields are logged as errors. Built-in component JSON fields: `Docs/components.md`.

## Game rules and data (`Tsukino/Core`, no scene needed)

| Header | Use |
|---|---|
| `Math/Random.hpp` | `Core::Math::Random r(seed); r.NextInt(1, 6); r.NextFloat(); r.Shuffle(v); r.NextWeighted(weights);` same seed = same sequence everywhere; serializable |
| `Container/Graph.hpp` | `Core::Graph<Node, Edge>`: `AddNode` `AddEdge` `Links(n)` `Distances(start)` `ShortestPath(a, b, costOfEdge)` |
| `State/StateMachine.hpp` | `Core::StateMachine<Enum, Context>`: `Configure(state, {onEnter, onUpdate, onExit})` `Start` `RequestChange` `Update` `Restore` |
| `IO/DataTable.hpp` | `IO::DataTable<Row>`: `Load("Assets/Data/Items.json", "items")` then `Find(id)`; mistakes fail with the row's id (`Error()`). `Append` adds rows from another file |
| `Testing/UnitTest.hpp` | `TEST(Name) { CHECK(x == 1); }` and `return Tsukino::Core::Testing::RunAll(argc, argv);` in a `ConsoleApp` with `tsukino_link()` |

A `DataTable` row needs `std::string id` and a free `load(Archive&, Row&)` in its own namespace that reads every field **except** `id`.
Use `TryLoadJson` (`IO/JsonFile.hpp`) instead for settings whose fields may be omitted.

## Looking further (only if not covered above)

1. `Docs/api-index.md` (every public type → header) → that one header / `Docs/components.md`
2. Working samples: `Tsukino.Sandbox/src/Recipes/RecipeScene.cpp`, `PrefabRecipe.cpp`. Engine .cpp files last.
