# Changelog

All notable changes to TsukinoEngine are recorded here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the
project follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html) — with the
carve-out for `Tsukino.Renderer` described under **API stability** in the README.

## [Unreleased]

### Fixed

- **Builds printed "is not recognized" errors on a Japanese Windows.** `find-msbuild.cmd` had UTF-8 comments that cmd misread in
  code page 932. The comments are ASCII now; the search order is unchanged. The same goes for `build.bat`.
- **`build.bat` failed after a game in the same tree was built.** Both write the same project files with different paths. It now runs
  premake every time, which also picks up new source files.
- **Clicks and key taps shorter than a frame were lost.** A key pressed and released between two `InputSystem::Update` calls never
  showed up in `IsKeyPressed` / `IsKeyReleased`. Both are now true for that frame (`IsKeyDown` stays false). Normal presses are unchanged.
- **Two gamepad slots could read the same gamepad.** After one was unplugged, its slot opened another one that was already in
  use. A slot now opens only a gamepad no other slot has, and a newly connected one goes to the lowest free slot, so a gamepad
  plugged back in returns to its slot.
- **`SpriteComponent::uvRect` was ignored.** A sprite now shows only that part of its image (left, top, right, bottom), so
  frames can be kept in one image. The drawn size does not change; not combined with the 9-slice.
- **Overlapping sprites with the same `sortOrder` could swap** whenever the number of sprites changed. They now keep the order
  in which they were collected.
- **Moving text had hard, crawling edges.** Glyphs now carry a transparent border.

### Added

- **Sprites can draw textures made at run time.** `SpriteComponent::texture` takes a handle from `RenderResources::CreateTexture` and is
  drawn instead of `textureHandle`; hit tests, masks and scroll bars use its size too (`RenderResources::TryGetTextureSize`).
- **Crisp pixel art.** `SpriteComponent::sampling = SpriteSampling::Point` (default `Linear`, as before; optional in Prefab JSON).
- **Reading an image's pixels on the CPU.** `Asset::LoadImagePixels` and `Asset::ResizeImagePixels` (`Asset/Texture/ImageFile.hpp`). Before,
  a game had to load a texture asset with a special import rule and copy its pixels before the first draw.
- **Windows for desktop companions.** `Window::GetBounds` / `SetBounds`, `GetWorkArea`, `GetDisplayScale`,
  `GetCursorScreenPosition` and `SetTaskbarVisible`.
- **Mouse buttons from the whole PC.** `Window::SetGlobalMouseCallback` (off by default, Windows only) uses Raw Input, so unlike the
  `ClickThrough` hooks it does not watch the keyboard or delay other applications.
- **Counting key presses on the whole PC.** `Window::SetGlobalKeyPressCallback` (off by default, Windows only) says that a key was
  pressed, never which one. A held key counts once.
- **GAMEDEV.md** explains desktop companions, textures rewritten at run time and reading a file's pixels.
- **`ModelComponent::castShadow`** (on by default). Turn it off for small parts that would only cast noisy shadows on the
  surface right below them.
- **Anti-aliasing for the 3D scene.** `RenderQualitySettings::antiAliasing` (off by default) smooths edges with FXAA in the
  tonemap pass. UI and text are drawn afterwards and stay sharp.
- **`FontComponent::pixelSnap`** (on by default). Turn it off for text that floats or breathes, so that letters do not hop by
  one pixel at different times.
- **Closing the window from the game.** `Window::RequestClose()` makes the next `ProcessMessages` return false (a "Quit" button).
- **Opening a web page.** `Window::OpenUrl(url)` opens the default browser (http and https only).
- **`DataTable::Append`** adds the rows of another file, so a large table can be split.
- **`PlayAudio` takes a bus**, so its sounds follow `AudioManager::SetBusVolume`.

- **Weighted choice.** `Random::NextWeighted(weights)` picks an index in proportion to its weight (drop tables, random events).

- **Faded worlds that regain their colour.** `SurfaceGradeComponent` (scene-wide saturation and tint) and
  `SurfaceGradeVolumeComponent` (up to 32 spheres that bring the original colour back). Unlike `SphereColorGradeComponent`, it
  changes the albedo before lighting, so light colours and emission stay; only PBR materials are affected.
  `SurfaceGradeMaskComponent` does the same with a top-down image (no limit on the number of places).
- **Meshes built in code.** `GraphicsCommon/Mesh/MeshBuilder.hpp` (box, lathe, ribbon, grid), and in `SceneHelpers.hpp`
  `CreateModelAsset` (register a mesh and a material as a model) and `CreateModel` (place a model).

- **`capture-window.ps1` captures the whole window on scaled displays** (the right and bottom used to be cut off above 100%).

- **Building blocks for game rules in `Tsukino.Core`.**
  - `Math/Random.hpp`: PCG32. The same seed gives the same sequence on every OS and compiler (ranges do not go through the
    `std::` distributions), and the state can be copied, compared and serialized.
  - `Container/Graph.hpp`: nodes and edges that carry values, hop distances (`Distances`) and Dijkstra (`ShortestPath`).
  - `State/StateMachine.hpp`: an enum-keyed state machine. Transitions are requested and applied after the current handler;
    `Restore` sets the state without `onEnter`.
  - `IO/DataTable.hpp`: a table of JSON rows looked up by id. Unlike `TryLoadJson`, a missing field, a wrong type or a
    duplicate id fails and names the file and row.
- **Unit tests.** `Testing/UnitTest.hpp` (`TEST`, `CHECK`, `RunAll`) and the `Tsukino.Tests` console project (premake,
  standalone builds only): run `bin/<config>/Tsukino.Tests.exe`.

- **Sprites cut out by another sprite's shape.** `SpriteComponent::maskSource` names an entity whose sprite alpha masks this
  sprite (screen space; rotation and scale are followed, 9-slice pieces too). `UIClipComponent` only clips to a rectangle, so
  a light sweeping over a button used to light the transparent margins of its image. The mask is read from the AO texture slot
  in `Sprite.ps.sc`, and `CBufferMaterial` grows from 160 to 192 bytes (`spriteMaskAxes`, `spriteMaskOrigin`; `Material.sh`
  now has 12 vec4s). Custom shaders that declare `u_material` themselves instead of including `Material.sh` must follow.

- **A warning when the shadow range does not fit the scene.** `ShadowSettings::distance` defaults to 150 (1 unit = 1 m), so
  in a larger world most casters fall outside every cascade and the scene silently loses its shadows. `ShadowPass` now logs
  `ShadowPass: N of M shadow casters are outside every cascade (shadow distance D) ...` once when more than half of the
  casters stay outside for about two seconds (again after `distance` or `splitStart` changes), and
  `Renderer::FrameStats` gains `shadowCasters` and `shadowCastersOutside`. Which cascades a caster overlaps is now worked out
  once per frame and shared by the count and the draw loop.

- **`Tools/lint`.** `format.py` formats the engine with `.clang-format` while keeping each file's BOM and line endings
  (`--check` only reports). `clang_tidy.py` configures CMake with Ninja for `compile_commands.json`, strips the PCH flags,
  analyses hlsl++ as its scalar build and runs `.clang-tidy` over the engine in parallel. `diff_ignoring_format.py` shows only
  what changed between two commits apart from formatting. `.git-blame-ignore-revs` lists the formatting commit.

- **`Tools/Diagnostics/capture-window.ps1`** starts an executable, waits, saves its window to a PNG with PrintWindow and stops it
  by process id.

- **ASTC textures for phones, and caches cooked per device.** `TextureFormat` gains `ASTC4x4` / `ASTC6x6` (and `_sRGB`),
  encoded by bimg (astc-encoder) and drawn natively where the GPU supports them (decoded to RGBA8 otherwise, e.g. Direct3D
  11).
  - `TextureImportRules::SetTarget` / `AssetManager::SetTextureTarget(TextureTarget::Mobile)` maps the requested block
    formats when importing: BC1 → ASTC 6×6, BC3 / BC4 / BC5 / BC7 → ASTC 4×4. Texture import rules, embedded model
    textures and cubemaps all follow it, and an existing cache in the other format is re-imported. Android and iOS builds
    default to `Mobile`.
  - `AssetManager::SetCacheFolderName("Cache-Mobile")` writes the caches to another folder, so a desktop can cook the phone
    caches next to its own; ship that folder as `Cache`.
  - ASTC encoding is slow in Debug builds (the Sandbox models took about two minutes); cook in Release.

- **CMake build for Windows, macOS, iOS and Android.** The root `CMakeLists.txt` builds every engine module, the vendored
  libraries (SDL3, bgfx / bimg / bx and `shaderc`, Jolt, Effekseer, miniaudio) and the Sandbox. A game adds the engine
  with `add_subdirectory` and links `Tsukino::Engine`; `cmake/Tsukino.cmake` provides `tsukino_add_app` (executable, app
  bundle or Android `libmain.so`, with the assets copied next to it in Release) and `tsukino_add_shaders` (compiles a
  folder of `.sc` files for this OS at build time). See `Platforms/README.md`. The premake build keeps working on Windows.
  - Shaders compile for any format from any host: `cmake/TsukinoShaders.cmake` calls `shaderc` with the target OS of each
    format (`s_5_0` → `dxbc`, `metal`, `spirv`, `300_es` → `essl`). Every built-in shader (50, Effekseer included)
    compiles for all four with `--Werror`. `Tools/Shaders/CMakeLists.txt` (used by premake) shares the same function;
    it also fixes a folder's own `varying.def.sc` being ignored.
  - Cross builds (iOS, Android) take a host `shaderc` through `TSUKINO_SHADERC`.
  - Assimp is optional: a CMake package (vcpkg, Homebrew) or, on Windows, premake's NuGet `AssimpCpp`. Without it the
    model importer is left out (`TSUKINO_WITHOUT_MODEL_IMPORTER`); ship the `.tsm` / `.ktx` caches instead.
  - `Platforms/Android` is a Gradle project (SDL's Java layer + the app's CMake build, Vulkan, arm64-v8a).
- **Mobile support in the engine (not yet tried on a device).**
  - `Window::SetLifecycleCallback` / `IsInBackground()` (`AppLifecycle::WillEnterBackground`, `DidEnterForeground`,
    `LowMemory`). `EngineIntegration` suspends audio and `EngineAPI::Render` skips frames while in the background, and
    `Renderer::SetNativeWindow` re-attaches the window when the app returns (Android recreates it).
  - `Window::GetSafeArea()` returns the rectangle not covered by notches or the home bar, in pixels.
  - Textures in a block-compressed format the GPU cannot sample (BC on most phones) are decoded to RGBA8 on upload.
  - On Android assets are read from the APK root, and on phones Debug builds also read the packaged assets (desktop
    Debug still reads the source tree).

- **bgfx as an optional rendering backend (work in progress).** `premake5 vs2022 --renderer=bgfx` (or the
  `TSUKINO_RENDERER=bgfx` environment variable for build scripts that run premake without arguments) builds
  `Tsukino.Renderer` from `src/Bgfx` instead of `src/DX11`, builds bgfx / bimg / bx with CMake through a `bgfx-cmake`
  utility project, and makes `tsukino_link()` link them. The public headers are the same for both backends. For now the
  bgfx renderer only initialises bgfx (Direct3D 11 on Windows) and clears the window to the clear colour; draw
  commands are dropped. The default stays `dx11`, and nothing changes for projects that do not pass the option.
  bgfx, bx, bimg and bgfx.cmake are new submodules (`External/`), pinned to the commits bgfx.cmake
  `v1.168.9624-612` expects; clone with `--recursive` or run `git submodule update --init` after pulling.
- **bgfx renderer draws sprites, text and lines; built-in shaders compiled at build time (bgfx mode only).**
  - The `bgfx-cmake` project also builds bgfx's shader compiler `shaderc` (once, in Release). Its dependencies
    (glslang, SPIRV-Tools, SPIRV-Cross, tint) come from `External/bgfx/3rdparty`, so the build stays offline. The first
    build takes a few more minutes. `BGFX_CONFIG_MAX_TEXTURES` is raised to 16384.
  - A new `bgfx-shaders` utility project runs `Tools/Shaders/CMakeLists.txt`, which compiles
    `Tsukino.BuiltIn/Assets/Shaders/bgfx/*.vs.sc` / `*.ps.sc` with bgfx.cmake's `bgfx_compile_shaders` into
    `Shaders/bgfx/dxbc/<name>.sc.bin` (`s_5_0`). Only changed shaders are recompiled. The output sits in the built-in
    asset folder, so `tsukino_release_payload()` already copies it.
  - In bgfx mode `BuiltInShaders` loads `Shaders/bgfx/dxbc/X.vs.sc.bin` instead of `Shaders/X.vs.hlsl` when the
    compiled file exists, and falls back to the HLSL otherwise. Ported so far: `Sprite`, `Sprite3D`, `DebugLine`, and
    the new `SpriteBatch` (replaces DirectXTK `SpriteBatch` for `DrawKind::Sprites`).
  - Each constant buffer is sent as one `vec4[N]` uniform with the `ConstantBuffer.hpp` struct as-is
    (`UniformBlock<T>`, Renderer-internal); the `.sc` side names the members with `#define` (`Scene.sh`, `Transform.sh`,
    `Material.sh`).
  - `RenderResources` creates real bgfx textures (RGBA8 / BGRA8 / float / BC formats, full mip chains) and mesh
    buffers, and `PipelineFactory` builds bgfx programs and states. Pipelines whose shaders are not bgfx binaries yet
    are skipped with one warning.
  - `premake` now defines `TSUKINO_RENDERER_BGFX` for every project in bgfx mode (it was the Renderer project only).
- **bgfx renderer draws 3D models (bgfx mode only).** The frame now follows the DX11 order: opaque models into a 6-target
  G-Buffer (same formats as DX11), deferred lighting (sun, point and spot lights) into an RGBA16F HDR buffer, forward
  World / TransparentDepth / Transparent passes, tonemap to the back buffer, then the Overlay pass.
  - Ported shaders: `ModelStatic.vs`, `Model.vs` (skinning; bone indices and weights go in a second vertex stream as
    floats, because bgfx has no 32-bit integer vertex type), `GBuffer.ps`, `Lighting.ps`, `Model.ps`, `ScreenModel.ps`,
    `Tonemap.vs` (fullscreen triangle from a 3-vertex transient buffer instead of `SV_VertexID`) and `Tonemap.ps`, with
    shared `PBR.sh`, `Toon.sh`, `IBL.sh`, `Lighting.sh`, `ForwardModel.sh`, `Dither.sh` and `Tonemap.sh`.
  - bgfx has 16 texture stages, so the DX11 slots t8–t19 are renumbered (`TextureStages.sh` / `BgfxStage`).
  - UI-layer 3D models (`cameraOverride`) get a fresh depth buffer whenever their `sortOrder` changes, by moving on to
    the next bgfx view (bgfx cannot clear in the middle of a view).
- **bgfx renderer: render scale, adapter info, generated mips and GPU pass timings (bgfx mode only).**
  - `RenderQualitySettings::renderScale` works: the bgfx `GraphicsContext` creates the G-Buffer, depth, HDR and
    post-process targets at the scaled size (`GetSceneWidth()` / `GetSceneHeight()`) and recreates them on resize and
    when the scale changes. The 3D views are set up every frame because the target handles change. Tonemap samples
    linearly (like DX11) to stretch the scene to the back buffer. World `screenParams` and the occlusion cutout use the
    scene size, as in DX11.
  - `Renderer::GetAdapterInfo()` reads the adapter name, dedicated / shared memory, software and unified-memory flags
    from DXGI on Windows (Direct3D 11 backend), so `RecommendRenderQuality` picks the same level as in DX11 mode.
    Other backends still report only the renderer name and bgfx's vendor / device IDs.
  - Single-mip textures with `generateMips` get a full mip chain built on the CPU (2×2 box filter, averaged in linear
    space for sRGB formats) for 8-bit uncompressed formats, since bgfx cannot generate mips for ordinary textures.
  - `GetFrameStats().gpu` is filled from bgfx's per-view profiler (`BGFX_DEBUG_PROFILER`), summed per `GpuPass`.
  - (Effekseer effects and `BakedFont`, the last items missing here, have since been ported and removed respectively.)
- **Game shaders compiled at build time with `tsukino_shaders()` (bgfx mode only).**
  - `tsukino_shaders(dir)`, called under a project, compiles `<dir>/*.vs.sc` / `*.ps.sc` before the build into
    `<dir>/dxbc/<name>.sc.bin`. A `varying.def.sc` in the folder is used if there is one, otherwise the built-in one;
    `#include` searches the folder and then the built-in `Shaders/bgfx`, so game shaders can include `Scene.sh` and the
    other built-in headers. It does nothing in DX11 mode. The output is a build product: add it to `.gitignore`.
  - The built-in shaders use the same function (`bgfx-shaders` project), and `Tools/Shaders/CMakeLists.txt` takes the
    folder as `TSUKINO_SHADER_DIR`. This replaces `tsukino_bgfx_shader_commands()`.
  - `AssetManager::Load("<dir>/Water.ps.sc")` loads the compiled binary (`ShaderLoader::ToBinaryPath`); `.sc` files are
    not imported or cached at run time.
  - In bgfx mode nothing compiles HLSL at run time any more: `ShaderImporter` (`D3DCompileFromFile`) is not built or
    registered, `BuiltInShaders` loads only `Shaders/bgfx/*.sc` (the HLSL fallback is gone), and `Tsukino.Engine` no
    longer includes `d3dcompiler.h`. DX11 mode still compiles HLSL at run time until the DX11 renderer is removed.
- **Effekseer effects are drawn in bgfx mode.** A new Effekseer backend on bgfx lives in `Tsukino.Renderer/src/Bgfx/Effekseer`
  and is built on `EffekseerRendererCommon`, like Effekseer's own DX11 backend.
  - It implements Effekseer's graphics device (vertex / index buffers, vertex layouts, textures) and renderer, so sprites,
    ribbons, rings, tracks and models use Effekseer's common code unchanged. Per-frame vertices go through bgfx transient
    vertex buffers. Textures that ask for generated mips get a CPU-built chain (`MipChain`), like other bgfx textures.
  - Effekseer's standard shaders (unlit, lit and distortion, plain and advanced, for sprites and models) are ported to
    `.sc` in `Tsukino.BuiltIn/Assets/Shaders/bgfx/Effekseer`, compiled by `tsukino_shaders()` with their own
    `varying.def.sc`. Models are drawn up to 10 per instanced draw, so the model constants fit the vertex uniform limits of
    mobile GPUs.
  - When a frame has an `IPostWorldPass`, tonemap writes into an RGBA8 target at the scene resolution that shares the
    scene depth; effects are drawn on top of it (hidden by nearer geometry, as in DX11), then the image is stretched to
    the back buffer before the Overlay pass. The image before the effects is copied as the distortion background and the
    scene depth is copied for soft particles, so distortion and soft particles work (DX11 mode passes neither). Frames
    without an `IPostWorldPass` render exactly as before.
  - Not supported in bgfx mode: GPU particles (DX11 mode does not enable them either) and custom materials (`.efkmat`);
    loading a custom material logs one warning and its nodes are not drawn.
- **bgfx renderer draws motion blur (bgfx mode only).** `MotionBlur.ps` is ported to `.sc`.
  - Draws now send the previous frame's world matrix and bone matrices and set `motionFlags.x`, so the G-Buffer
    velocity target is filled when motion blur is enabled and the command has previous-frame data.
  - The bgfx `GraphicsContext` gains a post-process intermediate buffer (RGBA16F). Motion blur reads the HDR buffer
    and writes there; bloom and tonemap then read (and bloom composites into) that buffer instead of the HDR buffer.
  - `RenderQualitySettings::motionBlur` works in bgfx mode.
- **bgfx renderer draws fog, the sphere colour grade and ambient particles (bgfx mode only).**
  - Fog: `Fog.ps` is ported with the shared `Fog.sh` (`CBufferFog` arrives as `u_fog`), drawn as a premultiplied
    over-blend into the HDR buffer after the world pass. Transparent models (`ForwardModel.sh`) and world-space sprites
    (`Sprite.ps`) apply their own fog in the shader during the transparent pass; because bgfx uniforms are per draw,
    every model and sprite draw receives the fog constants (all zero outside the transparent pass).
  - Sphere colour grade: `SphereColorGrade.ps` is ported. DX11 applies `dest * multiply + add` in one draw with
    dual-source blending; bgfx has no dual-source blending (and some mobile graphics APIs lack it), so the bgfx
    version draws the same shader twice, a multiply draw and then an add draw (`edgeParams.y` selects the output).
  - Ambient particles: `AmbientParticle.vs` / `.ps` are ported. The particles are still generated from the vertex
    index without a vertex buffer (`gl_VertexID` with `bgfx::setVertexCount`).
- **Instance buffers and user constant buffers work in bgfx mode.** The C++ side is unchanged
  (`RenderResources::CreateInstanceBuffer` / `UpdateInstanceBuffer` / `CreateUserConstantBuffer` /
  `UpdateUserConstantBuffer` / `DestroyBuffer`, `DrawCommand::instanceData` / `userConstantBuffer`); only the shader
  side differs from DX11:
  - Per-instance data arrives in the vertex shader as bgfx instance data, `i_data0`–`i_data15` (declared in
    `varying.def.sc`), instead of a `StructuredBuffer`. One instance must be a multiple of 16 bytes and at most
    256 bytes; `CreateInstanceBuffer` returns an invalid handle otherwise.
  - A user constant buffer arrives as `uniform vec4 u_user0[N]` (`CBSlot::User0`) or `u_user1[N]` (`CBSlot::User1`),
    the same way the engine's own constant buffers do, and is limited to 1024 bytes.
  - The contents are kept on the CPU and sent with each draw, in the main passes and in the shadow pass.
- **bgfx renderer draws bloom (bgfx mode only).** `BloomPrefilter.ps`, `BloomDownsample.ps` and `BloomUpsample.ps` are
  ported to `.sc` with the shared `Bloom.sh` (`CBufferBloom` arrives as `u_bloom`). The pass keeps up to six RGBA16F
  mip targets, recreated when the screen size or the mip limit changes, and uses one view per step (prefilter, each
  downsample, each upsample, and the additive composite into the HDR buffer) between the transparent and tonemap
  views. `RenderQualitySettings::bloomMipCount` works in bgfx mode.
- **bgfx renderer bakes the ambient light from the sky (bgfx mode only).** `IBLBaker` captures the sky into a cube map,
  convolves the diffuse irradiance, prefilters the specular cube (6 mips) and renders the BRDF table, as in DX11.
  - bgfx needs one view per render target, so the bake uses one view per cube face and mip (49 views in front of the
    shadow views; `BgfxView::Ibl*`). They only draw on the frame that bakes, and the result is read by the lighting
    view of the same frame.
  - Ported shaders: `BRDFIntegrate.ps`, `IrradianceConvolve.ps`, `SpecularPrefilter.ps`, with the shared sampling code
    in `IBLBake.sh`. The bake parameters arrive as `u_iblBake` (the sample count as a float).
  - Until the cubes are baked (and when the bake targets cannot be created) the ambient term is zero, through 1×1
    black placeholder textures.
- **bgfx renderer draws the sky (bgfx mode only).** `Sky.vs` / `Sky.ps` are ported to `.sc` (`CBufferSky` arrives as
  `u_sky`). The sky is a fullscreen triangle in its own view between the G-Buffer and lighting views: that view clears
  the HDR buffer to the clear colour and draws the sky, and lighting then overwrites only the pixels that have
  geometry. `RenderQualitySettings::drawSky` works in bgfx mode.
- **Fixed: a newly added `.sc` shader was not converted until the second build.** The `bgfx-shaders` step now runs
  CMake's `ZERO_CHECK` target first, so the shader list is re-globbed before the conversion in the same build
  (now in `tsukino_shaders()`).
- **bgfx renderer draws cascaded shadows (bgfx mode only).** The shadow map is a D32F texture array with one layer and
  one bgfx view per cascade, sampled through a comparison sampler (`SAMPLER2DARRAYSHADOW`) by the deferred lighting
  pass and by forward models.
  - Ported shaders: `ShadowMapStatic.vs`, `ShadowMap.vs` (skinning), `ShadowMap.ps` (alpha cutout and dither fade); the
    PCF sampling of `PBR.hlsli` is now in `PBR.sh`.
  - The cascade math (split depths, bounding spheres, texel-snapped light projections, caster culling) moved out of the
    DX11 `ShadowPass` into the backend-neutral `ShadowCascades` (Renderer-internal) and is shared by both backends.
  - `SetShadowSettings`, `SetShadowCullingEnabled` and the shadow part of `RenderQualitySettings` (map size limit,
    cascade count, soft filter) now work in bgfx mode.
  - The shadow sampler clamps at the edge instead of using a border colour (not available on every mobile graphics
    API); the shader never samples outside a cascade, so only the outermost PCF texel differs. Instanced casters and
    casters with a user constant buffer still wait for those buffers in bgfx mode.

- **VC++ runtime in the Release payload (`tsukino_release_payload()`).** `vcruntime140.dll`, `vcruntime140_1.dll` and
  `msvcp140.dll` are copied next to the exe from the toolset's Redist folder, so a build runs on a PC without the
  Visual C++ Redistributable. The build fails if one of them is missing.
- **Text input and IME (`TextInputSystem`, `EngineContext::textInputSystem`, `Window::SetMessageFilter`).**
  `Begin(maxLength)` / `End()` switch text input on and off; while it is on, `GetText()` returns the
  committed string and `GetComposition()` the string being converted, so a game draws the composition
  itself (the default IME composition window is suppressed). The IME is detached outside text input,
  so game keys are no longer turned into `VK_PROCESSKEY`. `Window::SetMessageFilter` receives every
  window message and can stop the default handling; `MessageCallback` only sees keyboard and mouse
  messages, so it could not carry IME messages. `tsukino_link()` now links `imm32`.
- **Running without a dedicated GPU (`RenderQuality.hpp`, `Renderer::SetQuality`, `RenderQualityGovernor`).**
  `RenderQualityLevel` (`High` / `Medium` / `Low` / `Minimum`) maps to a `RenderQualitySettings` preset through
  `GetRenderQualityPreset`: internal render scale (3D only, the UI stays at native resolution), a shadow map size cap,
  the number of cascades actually drawn, 3x3 or single-tap PCF, the bloom mip count, motion blur, whether the sky is
  drawn every frame, and how many top texture mips to drop. `High` matches the previous rendering.
  `RecommendRenderQuality` picks a starting level from `Renderer::GetAdapterInfo()`, and `RenderQualityGovernor` reports
  when the frame interval has stayed over budget so a game can step the level down.
- **WARP fallback (`GraphicsDeviceOptions`).** The device is created on the high-performance hardware adapter at
  feature level 11_0 (all built-in shaders are shader model 5), then falls back to WARP. Debug builds retry without the
  debug layer when it is not installed. `GraphicsDevicePreference::ForceSoftware` starts directly on WARP.
- **Texture import rules (`AssetManager::SetTextureImportRule`, `SetTextureMipSkip`).** Textures under a path can be
  imported with a pre-generated mip chain and block compression, and can drop their top mips at load time. Textures
  without a rule are imported as before. A cache that no longer matches its rule is re-imported
  (`IAssetImporter::IsCacheOutdated`). BC7 uses the quick mode and is still slow on the CPU, so ship the `Cache` folder
  rather than having players import many textures on first launch.

- **Cascade shadow settings per scene (`ShadowSettings`, `DirectionalLightComponent::shadow`,
  `Renderer::SetShadowSettings`).** The shadow distance, where the split formula starts, the split
  lambda, the shadow map resolution and how far beyond a cascade toward the light casters are caught
  used to be constants in `ShadowPass`. They now live in `ShadowSettings`, which
  `DirectionalLightComponent` carries as `shadow` and `LightSystem` hands to the renderer every frame.
  In a Prefab it is written as `"shadow": { "distance": ..., "splitStart": ..., "splitLambda": ...,
  "mapSize": ..., "casterMargin": ... }`; the block and every field in it are optional. Values are
  clamped to a usable range (`mapSize` to a power of two between 512 and 8192), and the shadow map is
  recreated only when `mapSize` changes (on failure the previous map is kept). The cascade count stays
  fixed at `kShadowCascadeCount` because it is tied to the b0 layout.

- **Scenes switched by name (`EngineAPI::RegisterScene` / `ChangeScene(name)`).** Register a factory
  per name; `ChangeScene(name)` builds a fresh scene from it and books the switch (an unknown name logs
  a warning and returns false). `GameSceneManager` also subscribes to the current scene's
  `SceneChangeRequestedEvent`, so a system without access to `EngineAPI` can switch scenes by
  publishing that event with the scene name. The event was declared before but nothing handled it.

- **Burst particles (`BurstEmitter::Emit`, `BurstParams`, `BurstParticleComponent` +
  `BurstParticleSystem`).** `Emit` creates a number of world-space sprite particles at once around a
  point, randomizing speed, direction, life, size, color and start delay within the ranges in
  `BurstParams`; `BurstParticleSystem` moves them with gravity and drag, shrinks and fades them over
  their life and destroys them at the end. `BurstParamsSerialization.hpp` reads `BurstParams` with every
  field optional, so effect presets can live in JSON. Place the system before `TransformSystem`.

- **Slider and toggle controls (`UISliderComponent` + `UISliderSystem`, `UIToggleComponent` /
  `UIToggleGroupComponent` + `UIToggleSystem`, `UIToggleUtility`).** They hold only the value and the
  input; the look stays with the game. A slider is grabbed by a click on its pointer target and, until
  the left button is released, takes its value from the mouse position measured along the local X axis
  of its `track` entity (so a tilted or swaying track still works), with `dragStarted` / `dragEnded` /
  `changed` flags and an optional `changeThreshold`. A toggle flips on each click, or, when its `group`
  points at an entity with `UIToggleGroupComponent`, becomes the only one on in that group (radio
  buttons); `changed` marks the toggles and group that changed this frame. `UIToggleUtility::GetSelected`
  and `Select` read and set a group from code. Place both systems after `InteractionSystem`.

- **Horizontal and vertical sprite fill (`SpriteFillMode::Horizontal` / `Vertical`,
  `SpriteComponent::fillReverse`).** Draws only `fillAmount` of the sprite from one edge (left or bottom,
  or right / top with `fillReverse`) without stretching the image, for bars and loading lines that used
  to resize the rect and `uvRect` by hand. `Sprite.ps.hlsl` cuts the rest with a one-pixel soft edge;
  any fill mode now skips nine-slicing, as Radial already did.

- **`HotReload` / `HotReloadable<T>` (reload tuning files while the game runs).** `HotReload::Watch`
  registers a file and a reload function; `EngineAPI::Update` calls `HotReload::Poll` before the scene
  update, so values never change in the middle of a frame. `HotReloadable<T>(path, loader)` keeps a
  value loaded from a file and replaces it only when a reload succeeds (a broken save keeps the old
  value). JSON reloads log the changed fields. Active only when `TSUKINO_ENABLE_HOT_RELOAD` is defined
  (Debug by default). (Added earlier without a changelog entry.)

- **`LifetimeComponent` + `LifetimeSystem` and `TransformUtility::DestroyHierarchy`.**
  `DestroyHierarchy(registry, root)` queues the entity and every Transform descendant for destruction,
  building the parent → children table with one pass over the transforms (children only point at
  their parent). `LifetimeComponent::remaining` counts down in `LifetimeSystem`, which destroys the
  entity and its descendants when it reaches zero, for notices and popups that should disappear on
  their own.

- **`Tsukino::Core::Sequencer` (call functions after a delay).** `Schedule(delay, fn)` books a callback,
  `Update(deltaTime)` advances its clock and calls everything that is due in time order (booking order
  for ties; callbacks may book more), `Clear` cancels all and `IsBusy` tells whether any are left.
  The caller chooses which clock drives it by what it passes to `Update`. Header-only, in
  `Core/Time/Sequencer.hpp`.

- **Deferred events (`EventBus::Enqueue` / `FlushQueued` / `ClearQueued`).** `Enqueue` keeps a copy of
  the event and publishes it later; `Scene::Update` calls `FlushQueued` after all systems have run
  and before the destroy queue is flushed, so handlers can still read the entities. Events enqueued
  while flushing wait for the next flush. Useful for publishing the same event type from inside its
  own handler (which `Publish` asserts on) and for keeping UI reactions out of the middle of a system
  update. `Scene::Shutdown` drops anything still queued.

- **Tween presets in `UITweenUtility` (`SlideIn`, `SlideOut`, `FadeIn`, `FadeOut`, `Punch`).** One call
  slides an element in from an offset while fading it in (OutBack by default), slides it out while
  fading it out, fades it alone, or punches its scale. They use tags from `UITweenUtility::Tag`
  (`0xFFFFFF00` and up), so a game should keep its own tween tags below that range.

- **Button sounds (`UIButtonSoundComponent` + `UIButtonSoundSystem`) and hover edges on
  `PointerTargetComponent`.** `PointerTargetComponent` gains `hoverEntered` / `hoverExited`, set by
  `InteractionSystem` on the frame the pointer starts or stops hovering. `UIButtonSoundComponent`
  holds a hover sound and a click sound (`AssetRef`, so Prefab JSON can give paths), their volumes
  and the audio bus; `UIButtonSoundSystem` plays them (click wins when both happen in one frame) and
  stays silent while a `UIButtonFeedbackComponent` on the same entity is not `interactable`. Place the
  system after `InteractionSystem`.

- **Audio buses (`AudioManager::SetBusVolume` / `GetBusVolume`).** `Play` takes an optional bus
  (`AudioBus`, 0–7; the game decides what each bus means, such as music or effects). A sound's
  volume is its own volume × its bus volume, with the master volume on top. Changing a bus volume
  applies at once to the sounds already playing on it, so a settings screen can turn all effects or
  the looping BGM up or down live. `AudioComponent::bus` picks the bus for component-driven sounds.

- **`Tsukino::IO::LoadOptional` / `TryLoadJson` / `TrySaveJson` (JSON files whose fields may be left out).**
  `LoadOptional(archive, name, value)` (`Core/IO/CerealOptional.hpp`) reads one named field and leaves
  `value` untouched when the field is missing, so a `load` written with it accepts older or partial
  files. `TryLoadJson<T>(path, key, out)` (`Core/IO/JsonFile.hpp`) reads into a copy of `out` and only
  assigns it back when the whole read succeeds; a missing or broken file logs a warning and keeps the
  defaults instead of throwing. `TrySaveJson` writes the same layout and creates missing folders. The
  built-in component serializers (Camera, Font, Model, Sprite, Transform, UIRect) now use
  `LoadOptional` instead of their own try/catch copies.

- **`AudioManager::SetVolume` (change the volume of a sound that is already playing).** Applies the
  new 0–1 volume to every instance of that asset currently playing (all overlaps), and does nothing
  when it isn't playing. Lets a settings screen turn the looping BGM up or down live instead of
  restarting it. The master volume still applies on top.

- **`AssetLoadQueue` (load assets on a worker thread).** Enqueue paths, `Start()`, then poll
  `Progress()` / `IsFinished()` from the main thread to drive a loading screen. One worker thread
  calls `AssetManager::Load` for each path (initializing COM for WIC first) and keeps going past
  failures; `.tmat` loads pull their textures in too. `TakeLoaded()` hands the finished handles back
  so the main thread can pre-upload textures with `RenderResources::GetTextureSRV` under a time
  budget. The destructor cancels and joins.

- **`CameraUtility` (screen ↔ world conversion for picking).** `ScreenPointToRay` builds a world-space
  ray through a pixel from `CameraComponent::invViewProjMatrix` (reverse-Z aware, perspective or
  orthographic), `WorldToScreenPoint` projects back to viewport pixels, and `IntersectPlane` /
  `IntersectRect` hit-test a plane or a rectangle placed by a world matrix (returning the hit UV, which
  is handy for tilting a hovered card toward the cursor). Header-only, in
  `Tsukino.BuiltIn/include/Tsukino/BuiltIn/ECS/Camera/CameraUtility.hpp`.

- **Gamepad input (XInput) and an action-mapping layer.** `Tsukino::Input::Gamepad` polls one
  XInput slot per frame (radial dead zone, 0–1 triggers, auto-stopping vibration, reconnect checks
  once a second for empty slots). `InputSystem` owns four of them and adds `PollGamepads`,
  `IsButtonDown/Pressed/Released(GamepadButton)` (any pad), `GetLeftStick/GetRightStick/GetStick`,
  `SetGamepadVibration`/`StopGamepadVibration` and `GetLastInputDevice()`, which follows whichever
  device was touched last so games can switch on-screen prompts. `EngineAPI::Update` polls pads before
  the scene update and treats them as neutral while the window is unfocused; `ClearAllKeys` also stops
  vibration. `GamepadButton` includes `LeftTrigger`/`RightTrigger` and hysteresis-based
  `LeftStickUp/Down/Left/Right` for menu navigation. `InputActionMap` / `InputBinding` /
  `InputAxisBinding` bind keys, buttons and the wheel to game-defined action ids, and `InputNames.hpp`
  converts between names, codes and display labels for data-driven bindings. `xinput.lib` is linked
  from `Gamepad.cpp`.

- **`DrawCommand::shadowPipeline` (per-draw shadow pipeline override).** Objects whose
  vertex shader moves vertices (wind-swayed foliage, procedurally placed grass) used to cast
  shadows from the fixed `ShadowMapStatic.vs.hlsl`, so the shadow stayed still, or they had
  to turn shadows off. A command can now supply its own shadow pipeline, built from a matching
  shadow VS plus the built-in `ShadowMap.ps.hlsl`, and `ExecuteShadow` uses it instead. b1 and
  the game's b12 constant buffer are bound during shadow draws as well, so the shadow VS sees
  the same parameters. Cutout and dithered fade keep working through the built-in shadow PS.
  `nullptr` (the default) keeps the built-in pipelines.

- **`DrawCommand::ditherFade` (dithered "screen-door" fade).** Objects that pop in at the
  edge of a draw distance (or switch LOD) can now fade in without going translucent.
  `ditherFade` is the visible fraction (default `1.0` = drawn normally). The executor
  passes it in `CBufferTransform::motionFlags.y` and now also binds b1 to the pixel shader.
  `GBuffer.ps.hlsl` and `ShadowMap.ps.hlsl` discard pixels against a 4×4 Bayer threshold
  (`Dither.hlsli` → `ClipDither`), so the object, its depth and its shadow fade together and
  stay in the deferred path. There is no TAA, so the pattern is visible while fading; put the
  fade band where fog already softens it.

- **Alpha-tested (cutout) shadows.** The shadow pass used to ignore `alphaCutoff`, so
  cutout geometry such as leaf cards cast solid quad shadows. `ExecuteShadow` now binds the
  command's albedo texture (t0), sampler (s0) and material constants (b2) to the pixel
  shader. The shadow VSs pass the UV through, and `ShadowMap.ps.hlsl` clips with the same
  test as `GBuffer.ps.hlsl`. Commands without material constants get a zero material
  (cutoff 0), and opaque materials skip the texture fetch, so ordinary shadows cost the same.

- **`UITween::unscaledTime` and `UnscaledTimeContext`.** Games commonly pass
  `deltaTime = 0` to every system while paused (or shrink it during slow motion), which
  also froze menu tweens and button feedback. A scene can now publish the real elapsed time
  each frame with `registry.SetContext<UnscaledTimeContext>(realDeltaTime)`. `UITweenSystem`
  advances tweens flagged `unscaledTime` and all `UIButtonFeedbackComponent`s with it. Without
  the context, everything advances with the system's `deltaTime` exactly as before.

- **`Tsukino::Core::Math::Spring::Step`** (`Spring.hpp`). Advances a damped harmonic
  oscillator (position, velocity → target) by an exact analytic step, for `float` and vector
  types. Unlike an implicit-Euler spring, the motion is identical at any frame rate and stays
  stable for large `deltaTime`. Use it for camera follow/shake or any value that should
  overshoot and settle.

- **Screen-UI motion: `UIMotionComponent`, `UICanvasGroupComponent`, `UITweenComponent`,
  `UIButtonFeedbackComponent` and `UITweenSystem`.** Until now, UI could only change
  instantly. Every system that animated something (pop-ins, fades, hover feedback) had to
  overwrite `TransformComponent` / colours itself, which fought the systems that already
  write those values every frame.
  - `UIMotionComponent` is a visual-only offset / pivoted scale / rotation.
    `TransformSystem` multiplies it after the local matrix when it builds `worldMatrix`, and
    never touches `position` / `scale` / `localMatrix` / `dirty`. Children, text size (taken
    from the world scale) and pointer hit tests (`InteractionSystem` uses `worldMatrix`)
    follow it automatically. `source` mirrors another entity's motion, for example a label
    that is a separate entity from its button, or the loose parts of a panel.
  - `UICanvasGroupComponent::alpha` multiplies the alpha of the entity and its descendants,
    walking ancestors the same way as `UIVisibilityComponent`. It applies to screen sprites,
    text and its outline, and screen models (including the `anchor`'s ancestors). Nearly
    transparent groups are skipped by the renderers and by the pointer hit test.
  - `UITweenComponent` holds `UITween` entries. Each entry has a property (offset / scale /
    rotation / alpha), from/to, duration, delay, ease, loop (`Once` / `Loop` / `PingPong`),
    `repeatDelay`, `holdAtEnd` and a replaceable `tag`. Play and stop them through
    `UITweenUtility::Play / Stop / IsPlaying`. Tweens on the same property are combined:
    scale and alpha multiply, offset and rotation add.
  - `UIButtonFeedbackComponent` reads `PointerTargetComponent` to grow the button on hover,
    shrink it while pressed and punch it on click. It does nothing while `interactable` is
    false.
  - `UITweenSystem` drives all of the above. Place it after `InteractionSystem` and after
    the systems that start tweens, and before `TransformSystem`.
  - The Sandbox's `SceneSample1` shows button feedback on the sprite and a breathing tween
    on the text.

- **`Tsukino::Core::Math::Easing`** (`Easing.hpp`). It provides the standard easing curves
  (quad / cubic / back / elastic / bounce / sine, plus a decaying `Punch`),
  `Evaluate(EaseType, t)` and a frame-rate independent `Damp`.

- **`tsukino_icon(iconPath)` premake helper for the application icon.** Call it in the
  executable's project after `location`; it generates `TsukinoAppIcon.rc` next to the
  project (`TSUKINO_APP_ICON ICON "<abs path>"`) and adds it to `files`, so the `.ico`
  becomes the exe's icon in Explorer. `Window::Create` now loads that resource for
  `hIcon` / `hIconSm` (sized via `SM_CXICON` / `SM_CXSMICON`), so the title bar,
  taskbar and Alt+Tab match. Projects that do not call it keep the Windows default icon.
  A missing `.ico` only warns at premake time. The `.rc` is rewritten only when its
  content changes, so regenerating does not force a relink. The Sandbox uses it with
  `image/Icon.ico` (the face from `image/Logo.png`).

- **`PhysicsWorld::SetUnitsPerMeter` / `PhysicsSystem::SetUnitsPerMeter`.** Jolt's defaults
  (gravity 9.81, a 2 cm speculative contact distance, 2 cm penetration slop, sleep and
  restitution velocity thresholds) assume 1 unit = 1 m, while the engine's own convention is
  1 unit = 1 cm. In a cm scene gravity was 1/100 of real (samples compensated with
  `gravityFactor`) and contacts were only created once bodies were 1/100 as close, so thin or
  fast bodies sank several units into floors before being pushed out. Calling
  `SetUnitsPerMeter(100)` scales gravity and every length/velocity tolerance in
  `JPH::PhysicsSettings` from Jolt's defaults (not from the current values, so repeated calls
  do not compound). The default stays 1, so existing scenes are unchanged.

- **`PhysicsWorld::MoveKinematic`**, a wrapper over `BodyInterface::MoveKinematic`.

- **Jolt trace and assert messages now reach `Log`.** Jolt's default `Trace` handler wrote
  nothing and stopped on a breakpoint, so a Debug build simply crashed with `0x80000003`
  and no hint of the cause. `Trace` now goes to `Log::Warn` and failed asserts to
  `Log::Error` (asserts still break into the debugger).

- **`FogComponent` can anchor distance fog to a custom world point instead of the
  camera.** New fields `useCustomDistanceOrigin` / `distanceOrigin` (not serialized —
  runtime-only, meant to be written every frame by app-layer code, same convention as
  `density`). With a TPS-style camera that orbits around a followed character, distance
  fog measured from the camera made a fixed-position object drift in and out of the fog
  band as the camera swung around it, even though its distance to the character never
  changed. `Fog.ps.hlsl` now computes the distance-fog term from `originParams.xyz` when
  `originParams.w > 0.5`, falling back to `cameraPos` otherwise; height fog and the noise
  wobble are unaffected and still integrate along the camera's view ray. `CBufferFog`
  gained a 7th `float4` (`originParams`) appended at the end, so existing byte offsets are
  unchanged.

### Changed

- **Visual Studio and CMake are found in one place, and a missing CMake says so.** `Tools/premake/find-msbuild.cmd` picks a
  Visual Studio that has the C++ CMake tools first (VS2022, then the latest), then any VS2022 or latest one; both `build.bat`
  files (the engine's and a game's) call it instead of carrying their own copy. The SDL3, bgfx and shader projects call
  `Tools/premake/find-cmake.cmd`, which tries the building Visual Studio, then any Visual Studio with the CMake tools, then
  `cmake` on PATH, and otherwise fails with `error TSUKINO0001`. Before, a Visual Studio 2022 without the CMake tools was
  chosen first and the build stopped at the SDL3 project with only `exited with code 1`.

- **The Sandbox's lit scene sets its shadow range.** Its camera sits about 540 units from the subject, so with the
  default `shadow.distance` of 150 most characters cast no shadow (the new warning caught it). It now uses 1400 / 400.

- **premake: `enablepch "Off"` instead of the deprecated `flags { "NoPCH" }`**, so generating the projects prints no
  warnings.

- **The engine no longer needs Windows-only code outside a few guarded features.**
  - Breaking: `Window::GetHWND()` is removed; use `GetNativeHandle()`, which now returns the handle bgfx needs on each OS
    (Windows `HWND`, macOS `NSWindow`, iOS `CAMetalLayer` of an SDL Metal view, Android `ANativeWindow`). Apple windows
    are created with `SDL_WINDOW_METAL`.
  - The renderer picks one graphics API per OS (Direct3D 11 / Metal / Vulkan) and `ShaderLoader::GetBinaryDirectoryName()`
    returns the matching compiled-shader folder (`dxbc` / `metal` / `spirv`).
  - `EngineIntegration` no longer initialises COM (it was for WIC and XAudio2, which are gone; miniaudio initialises COM
    itself).
  - `WindowsLean.hpp` does nothing outside Windows, and the module `pch.h` files include it instead of `<Windows.h>`.
  - The physics debug-draw toggle (F5, `TSUKINO_DEBUG_COLLISION_DRAW`) reads the engine `InputSystem` instead of
    `GetAsyncKeyState`. `CollisionComponent.hpp` no longer includes `DirectXMath.h`.
  - The Sandbox entry point is a standard `main(argc, argv)` through `SDL3/SDL_main.h` (SDL supplies `WinMain` on Windows
    and the platform entry on iOS / Android); applications should do the same.
- **Textures are decoded, mipmapped and compressed with bimg instead of DirectXTex / WIC, and cached as KTX.**
  - `.png` / `.jpg` / `.tga` / `.bmp` / `.dds` / `.ktx` sources are imported to `Cache/<path>.ktx`; `TextureLoader` reads
    `.ktx`. KTX keeps the colour space, mips and block format, and also holds the mobile formats (ASTC / ETC2) later.
    The old `Cache/*.dds` files are no longer read: delete `Cache/` once (the first start re-imports; about 100 s in
    Debug for ChronoSort).
  - Embedded model textures are written as `<model>_<n>.ktx`. They are now tagged sRGB correctly: the old DDS files
    lost the sRGB flag (legacy header), so base colours were read as linear and looked washed out.
  - Cubemaps (`.cubemap` → `.tcc`) hold a KTX cube with mips (BC1).
  - Block compression uses libsquish's range fit (bimg `Quality::Fastest`); a cluster-fit search was about 7× slower on
    the first import. bimg cannot encode BC7, so a `BC7` import rule produces BC3 (with a warning).
  - `CubemapAsset::ddsData` is renamed `data`. New `FileSystem::ReadBinaryHead(path, maxBytes)` reads just a header.
  - The DirectXTex submodule is removed; `bimg_encode` is built by the `bgfx-cmake` step and linked by `tsukino_link()`.
- **Paths are UTF-8, and files are read through SDL.**
  - `Path` holds UTF-8 and gains `ToStdPath()` (a `std::filesystem::path` built from UTF-8) and a `const char*`
    constructor; `ToWString()` and the `operator/(const std::string&)` overload are removed (strings still convert to
    `Path` implicitly). Paths with non-ASCII characters now open on Windows, where `std::ifstream(path.string())` read
    them as the ANSI code page.
  - `FileSystem::ReadBinary` / `ReadText` use `SDL_LoadFile`, so on Android they also read assets packed in the APK.
    `ReadText` normalises line endings to `\n`. New `WriteBinary` / `WriteText` (create missing folders) and
    `GetUserDataPath(organization, application)` (`SDL_GetPrefPath`: the per-user folder for saves and settings).
    `Exists` also finds files that only SDL can open (APK assets).
  - The asset loaders (shaders, effects, dynamic fonts, materials, models), `PrefabFactory`, `TryLoadJson` /
    `TrySaveJson` and the log file go through `FileSystem` / `ToStdPath()` instead of opening `std::fstream` with
    `path.string()`.
- **Text is UTF-8 `std::string` everywhere, and glyphs are rasterized with stb_truetype instead of DirectWrite.**
  - Breaking: `FontComponent::text`, `DynamicFontAtlas::AppendStringSprites` / `MeasureString` (now `std::string_view`),
    `TextInputSystem::GetText` / `SetText` / `GetComposition`, `GetKeyDisplayName` / `GetGamepadButtonDisplayName`
    (now `const char*`) and `GetBindingDisplayName` take and return UTF-8 instead of `std::wstring` / `wchar_t`.
    Characters outside the Basic Multilingual Plane are no longer dropped. `TextInputSystem::Begin(maxLength)` counts
    code points.
  - New `Tsukino/Core/Utf8.hpp` (`Utf8::DecodeNext`, `Append`, `CountCodepoints`, `PopBack`) for walking UTF-8 text.
  - `FontComponent::text` is now read from and written to Prefab JSON (optional `"text"` key).
  - `DynamicFontAtlas` uses stb_truetype (already in `External/bgfx/3rdparty/stb`, compiled into the Renderer with
    `STBTT_STATIC`), which reads TrueType and CFF `.otf` fonts. The metrics (ascent, line height, advances) come from
    the same font tables, so layout is unchanged; glyph edges can differ slightly from DirectWrite. `.dfont` files are
    read as UTF-8. Nothing links `dwrite` any more.
- **Audio is played with miniaudio instead of DirectXTK Audio (XAudio2).** `.wav`, `.mp3` and `.flac` are played as
  they are: there is no import step, no `.xwb` wave bank and no `Tools/XWBTool.exe` any more, and the old `Cache/*.xwb`
  files can be deleted. miniaudio is a new submodule (`External/miniaudio`, 0.11.25); run `git submodule update --init`.
  - `AudioAsset` now holds only `filePath`; `XWBEntry`, `metadata`, `waveBankPath` and `waveIndex` are removed, and so are
    `AudioImporter` and the `#index` fragment for picking a sound out of a wave bank.
  - `AudioManager` keeps its API. Each bus is a miniaudio sound group, `.wav` files are decoded once and shared, and
    `.mp3` / `.flac` are streamed. Files are read through `FileSystem`, so the paths are UTF-8.
  - New `AudioManager::Suspend()` / `Resume()` stop and restart the audio output (for an app moving to the background).
  - DirectXTK is no longer used anywhere.
- **bgfx is the only rendering backend** (the Direct3D 11 renderer is removed; see Removed).
  - `GraphicsDeviceOptions::preference` works with bgfx. On Windows, `Auto` picks the high-performance adapter
    through DXGI and passes its vendor / device ID to bgfx, falling back to WARP if no hardware device can be created;
    `ForceSoftware` starts on WARP. Other platforms use the default adapter, and `ForceSoftware` logs a warning there.
- **Effekseer is created by the renderer, and `IPostWorldPass` no longer exposes the graphics API.**
  `Renderer::GetEffectRenderer()` returns the Effekseer renderer for the active backend (created on first use, owned by
  the renderer); `EffectSystem` takes its renderer from there instead of creating `EffekseerRendererDX11` itself.
  `IPostWorldPass::RenderPostWorld` takes only the view and projection matrices; the renderer prepares the target, the
  depth and the distortion background before calling it. `Renderer::GetNativeGraphicsContext()` and
  `NativeGraphicsContext` are removed. In bgfx mode `EffekseerRendererDX11` and `d3dcompiler` are no longer built or
  linked, and no module but `Tsukino.Renderer` (DX11 mode) includes `EffekseerRendererDX11.h`.

- **The DX11 implementation of `Tsukino.Renderer` moved to `Tsukino.Renderer/src/DX11/`.** Only backend-neutral sources
  (`DebugDraw`, `RenderQualityGovernor`, `Text/DynamicFontAtlas`) stay directly under `src/`. Nothing changes for code
  that only includes the public headers.

- **The public headers of `Tsukino.Renderer` no longer contain D3D11, DXGI, DirectXTK or DirectWrite types** (so a second
  backend can sit behind the same API). Headers that only the renderer uses (`GraphicsContext`, `PipelineState`,
  `DX11Texture2D` / `DX11TextureCube`, `InstanceBuffer`, `UserConstantBuffer`, `Shader`, `ShaderLoader`) moved to
  `Tsukino.Renderer/internal/`, which other modules cannot include. The passes, `FrameConstants`, `RenderResources` and
  `MeshBuffer` keep their D3D objects in a nested `Gpu` struct that only the renderer defines; their settings API
  (`SetEnabled`, `SetParameters`, `SetWorldCamera` and so on) is unchanged. Every public header now compiles without
  `<windows.h>` or `<d3d11.h>`.

  Migration:
  - `Renderer::Initialize(HWND, ...)` becomes `Initialize(NativeWindow{window.GetNativeHandle()}, ...)`
    (`Renderer/NativeHandles.hpp`).
  - `Renderer::GetDevice()` / `GetContext()` are removed. Code that has to talk to D3D11 directly (the Effekseer
    integration) calls `GetNativeGraphicsContext()` and casts `device` / `context` back to `ID3D11Device*` /
    `ID3D11DeviceContext*`. `IPostWorldPass::RenderPostWorld` receives the same `NativeGraphicsContext` instead of an
    `ID3D11DeviceContext*`.
  - `CreateMeshBuffer(device, meshData)` becomes `renderer.GetResources().CreateMesh(meshData)`. `MeshBuffer` keeps its
    counts and bounds; its vertex and index buffers are no longer visible.
  - `Material.hpp`, `PipelineFactory.hpp`, `MeshBuffer.hpp`, `DepthMode.hpp` and `CullMode.hpp` moved from
    `Tsukino/Renderer/DX11/` to `Tsukino/Renderer/`. `PipelineState` is only forward-declared in public headers; keep it
    behind the `std::shared_ptr<PipelineState>` that `PipelineFactory::Create` returns.
  - Baked `.spritefont` fonts are loaded with `Tsukino::Renderer::BakedFont::Create(resources, data, size)`
    (`Renderer/Text/BakedFont.hpp`) instead of `RenderResources::CreateSpriteFont`, which is gone from the public API
    together with `CreateSpriteBatch`, `GetCommonStatesTK`, the D3D sampler getter and `RegisterExternalTexture`.

- **Textures and buffers are passed around as handles instead of D3D11 pointers** (so the renderer can move off
  D3D11). `TextureHandle` and `BufferHandle` (`Renderer/GpuHandles.hpp`) are 16-bit indices into tables owned by
  `RenderResources`. `Material`, `DrawCommand::instanceData` / `userConstantBuffer` and `SpriteQuad::texture` take
  handles, and `Material::SetSampler` takes a `SamplerType`. `RenderResources` can now create and update textures
  (`CreateTexture` / `UpdateTexture` / `DestroyTexture`) and instance / user constant buffers
  (`CreateInstanceBuffer` / `UpdateInstanceBuffer` / `CreateUserConstantBuffer` / `UpdateUserConstantBuffer` /
  `DestroyBuffer`). `DynamicFontAtlas` keeps its pages there, so it no longer needs a device context.

  Migration:
  - `resources.GetTextureSRV(asset)` becomes `resources.GetTexture(asset)` (returns a `TextureHandle`). To upload a
    texture ahead of drawing, call `resources.UploadTexture(asset)`. `GetWhiteTextureSRV()` / `GetFlatNormalTextureSRV()`
    become `GetWhiteTexture()` / `GetFlatNormalTexture()`.
  - `material.SetSampler(resources.GetSampler(SamplerType::X))` becomes `material.SetSampler(SamplerType::X)`.
    `Material::GetTextures()` returns the handle array and `GetSampler()` an `std::optional<SamplerType>`.
  - `CreateInstanceBuffer(device, ...)` / `CreateUserConstantBuffer(device, ...)` with their `Update*` helpers become the
    `RenderResources` methods of the same names, which return and take a `BufferHandle`. Put that handle in
    `DrawCommand::instanceData` / `userConstantBuffer`.
  - `DynamicFontAtlas(device, ...)` becomes `DynamicFontAtlas(renderer.GetResources(), ...)`, and `AppendStringSprites` /
    `MeasureString` lose their `ID3D11DeviceContext*` parameter.
  - `GraphicsContext::SetMaterial` and `SpriteRenderer::Draw` take the `RenderResources` to look the handles up in.

- **Texture formats and vertex types no longer use DXGI / DirectXMath** (so the asset and mesh data can move off
  D3D11). `TextureAsset::format` and `TextureImportRule::compressedFormat` are now
  `Tsukino::GraphicsCommon::TextureFormat` (`GraphicsCommon/Texture/TextureFormat.hpp`). The vertex structs
  (`DebugVertex`, `VertexPUV`, `VertexPNUV`) use `Float2` / `Float3` / `Float4` (`GraphicsCommon/Vertex/PackedFloat.hpp`)
  with the same memory layout. `FontAsset.hpp` no longer includes `<d3d11.h>`. Cached DDS files keep their content and
  are not re-imported. A DDS in a pixel format the engine does not list is converted to RGBA8 on load (with a warning).

  Migration:
  - `rule.compressedFormat = DXGI_FORMAT_BC1_UNORM;` becomes `rule.compressedFormat = TextureFormat::BC1;`
    (`DXGI_FORMAT_UNKNOWN` becomes `TextureFormat::Unknown`). sRGB is still chosen by the importer from the file name.
  - Code that read `TextureAsset::format` as a `DXGI_FORMAT` compares against `TextureFormat` values instead.
  - Brace initialisation of vertices (`{{x, y, z}, {u, v}}`) is unchanged. Code that passed the members to DirectXMath
    (`XMLoadFloat3(&v.position)`) copies them into an `XMFLOAT3` first. Code that relied on these headers to pull in
    `<DirectXMath.h>` or `<d3d11.h>` includes them itself.

- **`DrawCommand::customDraw` is removed; text and debug lines are regular draw kinds** (so the renderer can move off
  D3D11). A draw command now has a `kind`: `DrawKind::Mesh` (the default, unchanged), `DrawKind::Sprites` (a list of
  `SpriteQuad`: texture, source rect, position, colour, rotation, origin and scale, drawn in order in screen pixels with
  straight alpha) or `DrawKind::Lines` (a line list of `DebugVertex`, depth-tested and opaque). Push them with
  `DrawCommandQueue::PushSprites` / `PushLines`, which copy the data into the queue. `hasClipRect` / `clipRect` now
  apply to every kind, so text inside a scrolling `UIClipComponent` no longer needs its own scissor handling.
  `FontRendererSystem` and the physics debug draw use these; text and collision wireframes look the same as before.

  Migration:
  - A `customDraw` lambda has no replacement that hands out the `ID3D11DeviceContext`. Build `SpriteQuad`s or line
    vertices and push them with `PushSprites` / `PushLines` instead, or draw a mesh with a `Material`.
  - `DebugDraw::Flush()` is replaced by `DebugDraw::Submit(renderer.GetDrawQueue())`, called during `Update` (it pushes
    one `DrawKind::Lines` command into the `World` pass by default). Lines left unsubmitted are dropped at the end of
    `Renderer::Render()`. `DebugDraw::Initialize` is gone (it no longer owns GPU resources), and triangles are submitted
    as their three edges.
  - `DynamicFontAtlas::DrawString(SpriteBatch*, ...)` is replaced by `AppendStringSprites(std::vector<SpriteQuad>&, ...)`
    with the same remaining parameters.

- **The window, input, IME and gamepads run on SDL3** (first step toward macOS, iOS, Android and the web).
  SDL 3.4.18 is a submodule (`External/SDL`). The engine's premake script builds it with the CMake that ships with
  Visual Studio (falling back to `cmake` on PATH) through a `SDL3` utility project, and `tsukino_link()` links
  `SDL3-static` and the Windows libraries it needs, so games keep their premake setup. `Tsukino.Core` no longer
  includes `windows.h` in its precompiled header or public headers.

  Migration:
  - `Window::SetMessageCallback` / `SetMessageFilter` (Win32 messages) are replaced by
    `Window::SetInputCallback`, which receives an `Input::InputEvent` (key, mouse, wheel, text, IME composition, touch).
    `Window::InvokeCallback` is removed; `EnqueueInput` now takes an `InputEvent`.
  - `Window::GetHWND()` still returns the HWND on Windows (`nullptr` elsewhere); new code should use
    `GetNativeHandle()` or `GetSDLWindow()`.
  - `TextInputSystem::Attach` takes the `Window*` and `HandleMessage` becomes `HandleEvent(const InputEvent&)`.
    `GetText()` / `GetComposition()` / `SetText()` are unchanged.
  - `KeyCode` keeps the Windows virtual-key values, so saved key bindings still load. Keys outside the enum are
    no longer passed through except Insert, Delete, Caps Lock and the numeric keypad.
  - Gamepads use SDL's gamepad API instead of XInput, so non-Xbox controllers work too. Button names follow the Xbox
    layout (A is the bottom face button).
  - `InputSystem::GetTouches()` lists the fingers on the screen. One finger also arrives as the mouse.
  - `ClickThrough` windows keep their behaviour on Windows (low-level hooks and `WS_EX_TRANSPARENT`).
  - In Release, `FileSystem::GetAssetRootPath()` uses `SDL_GetBasePath()`, which returns the exe folder as UTF-8.
- `GraphicsContext::GetWidth` / `GetHeight` are replaced by `GetSceneWidth` / `GetSceneHeight` and
  `GetBackBufferWidth` / `GetBackBufferHeight`. `CBufferScene` gained `qualityParams` (752 bytes; keep `Scene.hlsli` in sync).
- While the render scale is below 1, Effekseer effects are drawn without scene depth, so they are no longer hidden by
  nearer geometry (the scene depth buffer is not the same size as the back buffer).
- `RenderResources::GetTextureSRV` takes a non-const `TextureAsset`, and releases its CPU pixels after the GPU upload.
- `AssetLoadQueue` loads on one worker per CPU core minus one instead of a single thread, so paths may finish out of order.
- **Default cascade shadow values are now generic (1 unit = 1 m), not tuned for one game.** A scene
  that does not write `shadow` gets `distance` 150, `splitStart` 0 (split from the camera near plane),
  `splitLambda` 0.75, `mapSize` 2048 and `casterMargin` 100. The previous built-in values (1400 / 400 /
  0.88) were tuned for one game's distant TPS camera; a project that relied on them must now write them
  in its directional light's Prefab. The orthographic depth of the light projection is no longer a
  fixed 3000 + 3000: it is derived each frame from the largest cascade's radius, plus `casterMargin`
  on the light side. `FrameConstants::Initialize` no longer takes the shadow map size and depth range;
  `ShadowPass` sets them through `SetShadowMapParams`.

- **`Registry::SetContext` replaces an existing value by destroying and re-creating it.** It used to
  assign a temporary over the old value, which required `T` to be assignable, so types with reference
  members or non-copyable, non-movable types (scene-owned helper objects) could not be kept in the
  registry context. References to the old value are invalid after a replacement, as before.

- **`Tsukino.EngineIntegration` compiles with `/bigobj`.** `EngineIntegration.cpp` pulls in every
  built-in component's serializer for Prefab registration and passed the default section limit.

- **`DynamicFontAtlas` rasterizes glyphs at stepped sizes.** Text whose scale animates (button hover,
  popping numbers) used to hit a new integer pixel size almost every frame, re-rasterizing every
  glyph with DirectWrite and uploading it to the atlas, which showed up as hitches. Sizes are now
  rounded up to a geometric ladder (`kRasterSizeBase` = 32 px, `kRasterSizeStep` = 2^(1/4)) and
  drawn scaled down by at most ~16%, so an animation touches only a few sizes and reuses the cache.

- **Cascaded shadow maps now split the camera frustum by depth.** Cascades used to be
  concentric squares around the camera's look-at point, sized by the practical split scheme
  formula but blind to where the camera was looking. `ShadowPass::UpdateCascades` now runs at the
  start of `Renderer::Render`, unprojects the main camera's frustum from `invViewProj`, splits it
  along view-space depth (practical split scheme, `kSplitLambda`), wraps each slice in a bounding
  sphere and fits a texel-snapped orthographic projection around it, so shadows stay stable while
  the camera moves or turns. Shaders pick the cascade by view depth against the new
  `CBufferScene::cascadeSplitFar` (b0 grows from 720 to 736 bytes; `occlusionCutout0/1` move by 16).
  **Breaking:** `LightingPass::SetDirectionalLight` loses its `focusPoint` parameter, and
  `FrameConstants::SetDirectionalLight` is split into `SetDirectionalLight(lightDir, lightColor)` and
  `SetShadowCascades(...)`. `kShadowDistance` is now a view depth from the camera instead of a radius
  around the look-at point, and `ComputeCascadeHalfExtents` / `kSplitNear` are gone. Computing the
  cascades at render time also removes a one-frame lag in scenes that run `LightSystem` before
  `CameraSystem`.

- **`CBufferMaterial` (b2) now lives in one place.** The struct was hand-written in
  `GBuffer.ps.hlsl`, `Model.ps.hlsl` and `Sprite.ps.hlsl`; all three now
  `#include "Material.hlsli"`, which also holds `EvaluateRimGlow`. The rim-glow formula
  had been copy-pasted into the forward and deferred paths and had already drifted apart.

  `alphaCutoff` becomes a named field instead of riding in `rimParams.z`. That removes
  the ordering trap in `ModelSystem`, where the cutoff had to be written *after* the
  rim-glow block or a highlighted model silently lost its alpha test. `rimColor` and
  `rimParams` keep their meaning and their byte offsets.

- **`Renderer` is split into passes** (QUALITY_REPORT C-4). `Renderer` now owns the
  parts and runs them in order; `Renderer.cpp` went from 2,556 to about 420 lines.
  Rendering output is unchanged: frame stats and captured frames were compared against
  the previous build after every step.

  Settings move from `Renderer` to the class that uses them, reached through an accessor.
  This is a breaking change to the `Tsukino.Renderer` API, as allowed by the carve-out in
  the README.

  | Before | After |
  |---|---|
  | `PushDrawCommand` / `AllocMaterial` / `AllocMaterialData` | `GetDrawQueue().Push` / `AllocMaterial` / `AllocMaterialData` |
  | `GetPipelineFactory` / `GetSampler` / `GetTextureSRV` / `GetWhiteTextureSRV` / `GetFlatNormalTextureSRV` / `GetPrimitiveMesh` / `GetCommonStatesTK` / `CreateSpriteFont` / `CreateSpriteBatch` | `GetResources().` same name |
  | `SetWorldCameraMatrix` / `SetOverlayCameraMatrix` / `AdvanceFrameTime` | `GetFrameConstants().SetWorldCamera` / `SetOverlayCamera` / `AdvanceTime` |
  | `DrawDebugLine` / `DrawDebugTriangle` / `FlushDebugDraw` | `GetDebugDraw().DrawLine` / `DrawTriangle` / `Flush` |
  | `SetDirectionalLight` / `SetLights` | `GetLighting().SetDirectionalLight` / `SetLights` |
  | `SetSkyParameters` / `SetSkyPipeline` | `GetSky().SetParameters` / `SetPipeline` |
  | `RequestIBLRecapture` | `GetIBL().RequestRecapture` |
  | `SetFogParameters` / `SetFogEnabled` | `GetFog().SetParameters` / `SetEnabled` |
  | `SetMotionBlurParameters` / `SetMotionBlurEnabled` | `GetMotionBlur().SetParameters` / `SetEnabled` |
  | `SetAmbientParticleParameters` / `SetAmbientParticleEnabled` | `GetAmbientParticles().SetParameters` / `SetEnabled` |

  `Initialize`, `Render`, `Resize`, `SetClearColor`, `GetDevice`, `GetContext`,
  `GetFrameStats` and the VSync accessors are unchanged.

### Fixed

- **Flat ground no longer sinks into its own shadow.** The slope-scaled depth bias in
  `PBR.hlsli` covered only the ±1 texel of the 3x3 PCF taps, but the linear comparison sampler also
  reads the neighboring texel, so the footprint reaches ±1.5 texels per axis (about 2.1 diagonally).
  On a surface tilted against the light the depth across that reach could exceed the bias, and
  depending on where the cascade landed a whole tabletop fell into shadow, flickering as the camera
  moved. `kShadowSlopeBias` goes from 1.0 to 2.5 texels per tan so the bias covers the full footprint.

- **Textures were displayed too bright (sRGB lost in the DDS cache).** `TextureImporter` forced sRGB
  on load but saved the cache with the legacy DDS header, which cannot store sRGB, so every PNG/JPG
  came back as UNORM. Colors were then gamma-encoded twice on the way to the sRGB back buffer
  (a 172 red showed as 215). The cache is now written with the DX10 header so the sRGB format
  survives. Data textures whose file name ends in `_n`, `_normal`, `_nrm`, `_mr`, `_orm`, `_ao`,
  `_metallic`, `_roughness`, `_height`, `_disp` or `_mask` are kept linear. Delete `Cache/` once
  so existing textures are re-imported.

- **Kinematic bodies push instead of teleporting.** `PhysicsSystem` moved every Kinematic
  body with `SetPositionAndRotation` and then also set a velocity derived from last frame's
  position, so during `Step` the body travelled the same distance a second time and was
  snapped back on the next frame. Because a teleport is not a contact, each frame started
  with the Kinematic body already overlapping whatever it was pushing; thin bodies (coins
  in front of a pusher) were resolved downward and ended up underneath or behind it. The
  sync now calls `PhysicsWorld::MoveKinematic`, which sets the velocity that reaches the
  Transform position at the end of the step. A Kinematic body that is moved a long way in
  one frame now sweeps through and pushes what is in between, instead of appearing there.
  The per-entity `m_prevPositions` map is gone.

- **The Jolt world no longer overflows with a few hundred touching bodies.** It was created
  with 1,024 body pairs and 1,024 contact constraints. A bed of ~230 small bodies, each
  touching several neighbours, exceeded that and Jolt stopped on an assert in Debug
  (Release silently dropped contacts). Limits are now 4,096 bodies and 16,384 body pairs /
  contact constraints, and the temp allocator grows from 10 MB to 32 MB to hold them.

- **FBX Phong materials are converted instead of discarded.** `ModelImporter` asked assimp
  only for `metallicFactor` / `roughnessFactor` and ignored the return value, so every FBX —
  which is to say almost every model, since FBX carries Phong materials and has no PBR
  factors — silently baked the same `metallic 0 / roughness 0.5 / specular 0.5`. Every
  character in a project came out with identical surface parameters, and nothing said so.

  The importer now checks the return value and, when no PBR factors are present, derives
  roughness from `ShininessExponent` with the standard Blinn-Phong mapping
  `roughness = sqrt(2 / (shininess + 2))`, clamped to [0.04, 1]. Assets that do carry PBR
  factors are never touched. Each material logs which of the three paths it took — PBR
  values, Phong conversion, or defaults — along with the numbers, so a material that falls
  back is visible instead of merely looking plausible.

  `SpecularFactor` and `SpecularColor` are deliberately not mapped to `specular`. They are
  Phong highlight intensities, not the dielectric F0 this engine's `specular` controls
  (`F0 = 0.08 * specular`); FBX commonly carries 1.0 there, which doubles F0 from 0.04 to
  0.08 and makes skin and cloth shine. `metallic` stays 0 for the same reason — Phong has no
  notion of metal.

  **Cached `.tsm` files do not notice importer changes** — reimport is decided by source
  mtime alone — so `Cache/` has to be deleted once for this to take effect.

- **ACES is no longer applied twice.** `GBuffer.ps.hlsl` and `Model.ps.hlsl` ran the
  albedo through `ACES()` before lighting it, and `Tonemap.ps.hlsl` then tonemapped the
  finished HDR frame. Albedo is a reflectance, not a radiance, so tonemapping it is wrong
  on its own terms, and doing it twice bent every material away from its authored colour.
  The albedo now goes into the BRDF as read, and `Tonemap.ps.hlsl` holds the single
  remaining `ACES()` in the pipeline. The dead copy in `PBR.hlsli` is gone.

  **Material appearance changes.** Removing the curve darkens mid and low albedo values
  and, below about 0.065, *reduces* saturation rather than raising it — so colours
  authored against the old pipeline will need retuning. Anything that never went through
  albedo is untouched, which was verified by measurement: the sky (`Sky.ps.hlsl` has no
  `ACES`) and the UI (drawn to the back buffer after tonemapping) came back bit-identical
  across builds, while ground patches moved as predicted.

  The exposure multiplier in `Tonemap.ps.hlsl` is now the named `kExposure` with its
  provenance written down: 0.6 is an empirical value inherited from the old look, not a
  physical one. `Sky.ps.hlsl` also loses a `skyColor *= 1.0f;` that was labelled
  "exposure correction" and multiplied by one.

- **G-Buffer 0 stores albedo as sRGB.** Albedo textures arrive as `BC3_UNORM_SRGB`, which
  spends its 8 bits where the eye can see them. Decoding that to linear and writing it
  back into a linear `R8G8B8A8_UNORM` target threw the source precision away in the darks.
  The target is now `R8G8B8A8_UNORM_SRGB`, so the hardware encodes on write and decodes on
  read. Views are created with a null desc and inherit the format, the conversion skips
  alpha, and nothing blends into that target, so this is the one format line — the
  lighting pass is unchanged.

- **`CBufferMaterial` (b2) no longer feeds the shader shifted PBR values.**
  `hlslpp::float3` occupies a full 16-byte SIMD register, while HLSL's `float3` is
  12 bytes and lets the next scalar share its 16-byte row. `emissive` was the only
  `float3` in the file followed by scalars, so `metallic`, `roughness` and `specular`
  sat 4 bytes further along in C++ than the shader expected: the shader read the
  material's `metallic` as `roughness`, its `roughness` as `specular`, and picked up
  the unused fourth lane of `emissive` as `metallic`. Both structs were 80 bytes, so
  a size check could never have caught it.

  `Material.hlsli` now declares an explicit `emissivePad` after `emissive`, and
  `ConstantBuffer.hpp` pins the size *and* the offsets of `metallic`, `alphaCutoff`,
  `rimColor` and `rimParams` with `static_assert`. Material appearance changes, because
  authored metallic / roughness / specular values finally reach the shader.

- **`AudioManager` can stop sounds.** Playback used fire-and-forget `WaveBank::Play`, so
  `Stop` only logged a warning, `IsPlaying` always returned `false`, and the `isLoop`
  argument was ignored. Each `Play` now creates a `SoundEffectInstance` that the manager
  keeps until it finishes, which makes all three work:
  - `Stop(asset)` stops every playing instance of that asset immediately.
  - `IsPlaying(asset)` reports whether any instance of it is playing.
  - `Play(asset, true)` loops until stopped. `AudioComponent::loop` therefore loops too.
  - `StopAll` stops the tracked instances instead of suspending and resuming the engine.
- `AudioManager::Play` applied the master volume twice (once to the sound, once to the
  audio engine). It is now applied only by the engine, so sounds are louder than before
  whenever the master volume is below 1.

### Removed

- `Renderer::UpdateSceneBuffer`, `SetShadowPipeline` and `SetMotionBlurPipeline`. They
  had no callers outside the renderer.
- The Sandbox's jump game (`JumpGameSampleScene`) and water minigame (`WaterGameSampleScene`),
  with their systems, components and assets, plus Sandbox assets no remaining scene used.
  `Tsukino.Sandbox.exe` now starts the many-light showcase by default; `api` still selects
  `SampleScene1`.
- **Baked fonts (`BakedFont`, `.font` → `.spritefont`).** Text is drawn only from dynamic fonts (`.dfont`,
  `DynamicFontAtlas`), which already covered every character set. Removed with it: `Tsukino/Renderer/Text/BakedFont.hpp`,
  `FontAsset`, `FontImporter`, `FontLoader`, `AssetType::Font`, the `.font` extension, `Tools/MakeSpriteFont.exe` and the
  unused `Tsukino.BuiltIn/Assets/Fonts/Arial.font`. The file format and the tool were Windows-only. A `FontComponent`
  whose `fontHandle` points to anything other than a dynamic font now draws nothing; an invalid handle still falls back
  to the built-in default font.
- **The Direct3D 11 renderer.** bgfx is now the only rendering backend; `Tsukino.Renderer/src/DX11`,
  `internal/Tsukino/Renderer/DX11`, the 40 HLSL shaders in `Tsukino.BuiltIn/Assets/Shaders`, the
  `EffekseerRendererDX11` project, the `--renderer` premake option and `TSUKINO_RENDERER` environment variable,
  `tsukino_use_bgfx()` and the `TSUKINO_RENDERER_BGFX` define are gone. Nothing links `d3d11` or `d3dcompiler`
  any more (`dxgi` stays for picking the adapter on Windows), and only `Tsukino.Audio` uses DirectXTK.
  - HLSL is no longer compiled at run time: `ShaderImporter` (`D3DCompileFromFile`) is removed, `.hlsl` / `.shader`
    are no longer shader extensions, and `ShaderLoader` reads only `<dir>/<format>/<name>.sc.bin`. Write shaders as
    bgfx `.sc` files and compile them with `tsukino_shaders()`.
  - `ShaderAsset` loses `entryPoint`, `profile` and `source` (they only served the HLSL path), and `ShaderStage`
    keeps only `Unknown`, `Vertex` and `Pixel` (bgfx, Metal and OpenGL ES have no geometry, hull or domain stages).

## [1.0.0] — 2026-09-05

First tagged release. Development started 2026-02-15.

### Added

- **ECS** built on [EnTT](https://github.com/skypjack/entt). `Registry` wraps entity and
  component access, adds deferred destruction (`QueueDestroy` / `FlushDestroyQueue`) so
  systems can delete during iteration, and exposes EnTT's construct/destroy signals for
  resources whose ownership sits outside the ECS.
- **Prefabs.** Entities are described in JSON and instantiated by `PrefabFactory`.
  `EntityRef` and `AssetRef` fields are resolved after instantiation, so prefabs can
  reference other entities and assets by name and path rather than by runtime handle.
- **Deferred DirectX 11 renderer.** G-Buffer, directional and point/spot lighting,
  shadow maps, sky atmosphere, water, fog, tonemapping and motion blur, plus forward
  passes for transparency (with a depth pre-pass), sprites and text.
- **Physics** through [Jolt](https://github.com/jrouwe/JoltPhysics), wrapped so that Jolt
  types do not appear in any public header. Rigid bodies, a character controller, and
  spring bones for secondary animation.
- **Effects** through Effekseer, driven by `EffectComponent`. The engine tracks a
  [fork](https://github.com/tsukinokun/Effekseer) of
  [Effekseer](https://github.com/effekseer/Effekseer); each release tags the fork so
  that older releases stay clonable.
- **Audio** through DirectXTK, with wave bank import.
- **Asset pipeline.** Importers convert source assets into a cache, loaders read the
  cache, and `AssetManager` hands out handles derived from the asset path, so the same
  path always resolves to the same handle and is never loaded twice.
- **Animation.** Skeletal animation with blending, plus root motion and spring bone
  integration.
- **Modular build.** Eight Premake projects (`Tsukino.Core`, `GraphicsCommon`, `Engine`,
  `Renderer`, `Physics`, `BuiltIn`, `EngineIntegration`, `Audio`) that build standalone
  or as a submodule of a game repository.
- **Sandbox** with five runnable scenes, chosen by a command-line argument
  (`Tsukino.Sandbox.exe [blocks|water|lights|api]`, default a jump game): a jump game,
  block breaking, a water game, a many-light showcase, and a scene that exercises the
  engine API and checks `PrefabFactory` round-trips.
- **Consumer build helper.** `Tools/premake/tsukino.lua` gives a game repository
  `tsukino_workspace_defaults()`, `tsukino_link()` and `tsukino_release_payload()`, so
  the include, link and redistributable settings live in one place instead of being
  copied into each consumer. The Sandbox goes through the same functions.
- **Redistributable payload.** Release builds place `LICENSE`,
  `THIRD_PARTY_NOTICES.md`, the built-in assets and the external tools next to the
  executable.
- **CI.** GitHub Actions builds Debug and Release on `windows-latest` from a clean
  checkout, deliberately without pre-provisioning MSBuild, so that the documented
  first-time setup is what gets tested. A separate `Tsukino.HeaderCheck` project
  compiles every public header on its own, without a precompiled header, so that
  headers stay usable by a consumer that does not share the engine's PCH.
- **Generated API documentation.** `generate-docs.bat` produces an API index, a
  component and Prefab field reference, and per-module digests under `Docs/`.

### Fixed

Hardening carried out before this release. The full record, including what was measured
and what was deliberately deferred, is in [Docs/QUALITY_REPORT.md](Docs/QUALITY_REPORT.md).

- **Destruction order.** `Scene` and `EngineIntegration` destroyed their members in
  dependency order rather than reverse dependency order, so an `EventBus` could outlive
  the systems subscribed to it and be unsubscribed from after it was gone. Both now
  declare members in reverse dependency order, with the reasoning recorded in place.
- **Resource leaks.** Jolt bodies and Effekseer playback handles were never released on
  entity destruction, so `cMaxBodies` was reachable in a long session. Cleanup moved to
  EnTT destroy signals, which fire on every destruction path.
- **Iterator invalidation** when destroying entities during a view iteration.
- **Renderer correctness.** Window resize was unimplemented, the transparent pass was
  never executed, `HRESULT`s from depth resource creation went unchecked, and input stuck
  down after Alt+Tab.
- **Layering.** `Tsukino.Renderer` depended on `Tsukino.EngineIntegration`. The
  dependency now runs through `IPostWorldPass`, an interface the lower layer owns.
- **Asset handles are deterministic.** Handles were random per process, which meant the
  same asset could be loaded twice and no handle could be serialized. They are now
  derived from the normalized asset path.
- **Draw command lifetime.** `DrawCommand` pointed into per-system buffers that were
  cleared at a different point in the frame than the commands themselves. Both now live
  in `DrawCommandQueue` and are discarded together.
- **Unchecked failures.** Eight asset importers ignored the result of directory creation
  and carried on writing into a path that did not exist, surfacing far from the cause as
  a missing cache entry.
- **Public headers no longer leak names into the global namespace.** The `i8`…`u64`
  aliases moved from the global namespace into `Tsukino`, and the file-scope
  `using Microsoft::WRL::ComPtr;` in three renderer headers moved inside
  `Tsukino::Renderer`. Both reached every consumer translation unit and could not have
  been withdrawn after 1.0.
- **Public headers are self-contained.** They previously relied on the engine's own
  forced `pch.h`, which `tsukino_link()` does not give a consumer, so a game without a
  matching precompiled header failed to compile. `Tsukino/Core/WindowsLean.hpp` now
  centralises the guarded `<windows.h>` include, and `Tsukino.HeaderCheck` compiles all
  179 public headers individually with no PCH to keep it that way.
- **`PhysicsSystem` had a different public API in Debug and Release.**
  `SetDebugDrawEnabled` and two members were behind `#ifdef`, so code that compiled in
  Debug failed in Release and `sizeof(PhysicsSystem)` differed between configurations.
- **`DebugFeatures.hpp` defined build flags unconditionally**, so a consumer could not
  turn the frame profiler or the stress test off without editing engine source, and
  defining the same names collided. They are guarded, with `TSUKINO_DISABLE_*` opt-outs.
- **Physics thread pool could request 4,294,967,295 threads.**
  `std::thread::hardware_concurrency() - 1` underflowed when the count was unavailable.
- **Texture paths baked into a model are resolved relative to the model.** FBX files
  keep the absolute path from the machine that authored them, which never resolves
  anywhere else; the importer now falls back to the same filename next to the model.
- **A sample loaded assets that had been deleted.** `DeferredLightSampleScene` still
  referenced a removed demo's models, and another scene referenced `Wall.fbx` where the
  file on disk is `wall.fbx` — which worked only because Windows ignores case.
- **Running a sample no longer dirties the working tree.** The scene that exercises
  `PrefabFactory` writes prefabs into the asset tree; those generated files were
  committed and are now ignored.
- **Sample types are no longer published as engine API.** The digest generator excluded
  `Tsukino.Sandbox` in a comment but not in the filter, so a test-only component defined
  inside a sample's `.cpp` appeared in the public API index.

### Known limitations

- `Renderer` is a single large class covering every pass. Splitting it is planned for a
  1.x release and will change its public API — see **API stability** in the README.
- No material sorting and no frustum culling; every submitted command is drawn.
- No unit tests. CI builds both configurations and compiles every public header
  standalone, but nothing asserts runtime behaviour; the sample scenes are still checked
  by running them and reading the log.
- `Log` writes only to `OutputDebugStringA` until `Log::SetLogFile()` is called, so
  warnings are invisible when running outside a debugger. There is no level filter.
- Debug builds bake the engine's source path in as `TSUKINO_ENGINE_ROOT` so that assets
  resolve without copying. A Debug build therefore only runs on the machine that
  generated the project files; Release builds are self-contained.
- `AssetManager` has no `Unload`. Assets live until the manager is destroyed.

[Unreleased]: https://github.com/tsukinokun/TsukinoEngine/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/tsukinokun/TsukinoEngine/releases/tag/v1.0.0
