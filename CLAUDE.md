# TsukinoEngine — AI エージェント向けガイド

自作の C++20 ゲームエンジン。ゲーム側リポジトリに submodule として取り込み、
ルートの `premake5.lua` から `include "External/TsukinoEngine"` して使う。

## ゲームを作るときは GAMEDEV.md だけ読めばよい

ゲーム（シーン・物理・衝突・音・自作シェーダー・Prefab）を書くのに要ることは `GAMEDEV.md` にまとめてある。
**ゲームを作るときはそれだけを読み、このファイルの以下（エンジン本体を変えるときの規約）は読まなくてよい。**

## 最重要ルール

### 探索してはいけない場所

`External/` 配下（Effekseer / JoltPhysics / entt / cereal / hlslpp / SDL / bgfx / bx / bimg / miniaudio など）は
**読まない・grep しない**。約4,600ファイル・180MBあり、コンテキストを食い潰す。
`.ignore` で機械的にも塞いであるが、意図として覚えておくこと。

`Tools/HeaderCheck/generated/` も読まない。premake が公開ヘッダ1本につき1つ
生成する、include 1行だけの検証用ファイル（C-14）で、読む価値のある中身は無い。
`.ignore` で機械的にも塞いである。

`bin/` `bin-int/` `.build/`（ビルド生成物）と `html/` `xml/`（Doxygen生成物。正は
`Docs/` 配下）も同様に `.ignore` で塞いである。

エンジンの API を知りたいときは、ヘッダを片端から読むのではなく次を見る:

| ファイル | 内容 |
|---|---|
| `GAMEDEV.md` | ゲームを作るときのガイド（雛形・よく使う API・挙動）。**まずここ** |
| `Docs/api-index.md` | 全公開型 → モジュール → ヘッダパスの1行索引（レシピに無い型を探すとき） |
| `Docs/api/<Module>.md` | モジュール単位の公開API。必要な1本だけ読む |
| `Docs/components.md` | 全コンポーネントと Prefab JSON のフィールド一覧 |
| `Docs/agent-manifest.json` | 上記の機械可読版（外部ツール用の契約ファイル。**エージェントは読まない**） |

`Docs/` は自動生成物。**手で編集しない。** エンジンにコンポーネントや公開 API を
追加・変更したら `generate-docs.bat` を実行して更新する
（doxygen → `vendor\premake5.exe gen-manifest` → `gen-api-digest` を順に走らせる）。

`components.md` に載るのは**エンジン組み込みのコンポーネントだけ**で、
ゲーム側で定義したコンポーネントは含まれない。

## コーディング規約

**`CODING_GUIDELINES.md` が唯一の正。** 命名・include 順・クラス設計・エラーハンドリング・
アセットとパス・Git 運用はすべてそちらを読む（ここには写さない）。

コメントの書式は `tsukino-doc-comment` スキル（`.claude/skills/`）に切り出してある。
ヘッダ / ソースにコメントを書くときはそれに従う。

補足として、ここでしか書いていない注意点:

- 応答は日本語
- シェーダーは bgfx の `.sc`。名前は `<名前>.vs.sc`（頂点）/ `<名前>.ps.sc`（ピクセル）、
  共通部分は `.sh`、入出力は同じフォルダの `varying.def.sc`。変換は `tsukino_shaders()` がビルド時に行う

## モジュール構成

依存は上から下へ一方向。

| モジュール | 役割 |
|---|---|
| `Tsukino.Core` | ECS基盤（Registry / Entity / EntityRef / EventBus / ISystem）、Window、InputSystem、Log、Path、数学 |
| `Tsukino.GraphicsCommon` | API 非依存の描画データ（MeshData / ModelData / MaterialData） |
| `Tsukino.Engine` | アセット基盤（AssetManager / Handle / Ref / 各種 Loader）、Scene、SystemManager、PrefabFactory |
| `Tsukino.Renderer` | 描画（bgfx）。ゲームからは主に `Renderer.hpp` のみ |
| `Tsukino.Physics` | 物理。Jolt Physics のラッパ（PhysicsWorld / BodyHandle / IPhysicsDebugDraw）と SpringBone。Jolt の型はこのモジュールの中に閉じている |
| `Tsukino.BuiltIn` | 組み込みコンポーネント（データのみ）、BuiltInAssets、TransformUtility |
| `Tsukino.EngineIntegration` | アプリ向け層。EngineIntegration / EngineContext / EngineAPI / GameSceneBase と組み込みシステム群 |
| `Tsukino.Audio` | AudioManager |
| `Tsukino.Sandbox` | エンジン単体ビルド時のみのサンプル。ゲーム側から include されたときは自動的にスキップされる |
| `Tsukino.HeaderCheck` | 公開ヘッダを1本ずつ PCH 無しでコンパイルする検証専用。単体ビルド時のみ。中身は自動生成 |

注意: 組み込み**システム**は `Tsukino.EngineIntegration/.../ECS/System/` に置かれているが、
名前空間は `Tsukino::BuiltIn::ECS`（パスと名前空間が一致していない）。

## ビルド

```
build.bat            Debug をビルド
build.bat Release
```

全 OS 共通のビルドは CMake（ルートの `CMakeLists.txt`。手順は `Platforms/README.md`）。
Windows では premake の `build.bat` も使える（ゲームの ChronoSort は今 premake でビルドしている）。

**MSBuild を直接叩かない。** 静音フラグを忘れると数千行出る。`build.bat` は成功時 0 行、
失敗時はエラー行だけを返し、NuGet の復元も必要なときだけ自動で走る。

Visual Studio は「C++ CMake tools」入りの版を選ぶ（SDL3・bgfx・シェーダーはビルドの途中で CMake を呼ぶ）。
探し方は `Tools/premake/find-msbuild.cmd`・`find-cmake.cmd` の1か所にあり、ゲームの `build.bat` も同じものを呼ぶ。
CMake が見つからないと `find-cmake.cmd : error TSUKINO0001` で止まる。ゲームの `build.bat` は毎回 premake を通し、
エンジンの `.build` も書き換えるので、ゲームのビルドの後にエンジン単体を `build.bat` でビルドするときは、先に
`vendor\premake5.exe vs2022` を通し直す。

ソースファイルを新規追加したときだけ premake の再生成が要る（`open.bat`）。
単体テストは `bin\Debug\Tsukino.Tests.exe`（`Tsukino.Tests/src`。終了コード 0 なら全部成功）。
ドキュメント / マニフェスト生成は `generate-docs.bat`。

描画は bgfx（`Tsukino.Renderer/src/Bgfx`）。シェーダーは bgfx の `.sc` で書き、
`tsukino_shaders()`（`Tools/premake/tsukino.lua`）がビルド時に変換する。Renderer の中だけで使うヘッダ（描画 API の型を含む）は
`Tsukino.Renderer/internal/` に置き、公開ヘッダ（`include/`）からは include しない。

## ログ

`Tsukino::Core::Log::{Info, Warn, Error}` は既定でデバッガの出力にのみ出す
（Windows は `OutputDebugStringA`、それ以外は `SDL_Log`。＝デバッガの外からは何も見えない）。

`Log::SetLogFile("Logs/Tsukino.log")` を呼ぶとファイルにも追記される。
実行して結果を確認したいときは必ずこれを有効にすること。
「Prefab file not found」「Unknown component type written in Prefab」といった
致命的な警告は、これが無いと完全に不可視になる。

ゲーム（ChronoSort）のログは、ゲームのリポジトリの `Logs/ChronoSort.log`（追記される）。
新しい実行の分だけを見るには、起動前の行数を覚えておいて、それより後を読む。

一時的な調査ログも `Logs/` 配下に出すこと。デバッグ用の `ofstream` をカレント
ディレクトリ直下に開くと、リポジトリを汚し `git diff` を膨らませる。

## 調べるときの近道

一時的な印（ログ）を入れて何度もビルドし直す前に、次を使う。

- **描画の数**: `Renderer::GetFrameStats()` にパスごとのドロー数がある。影は `shadowDrawCalls`・
  `shadowCasters`（影を落とす物）・`shadowCastersOutside`（どのカスケードにも入らなかった物）
- **Debug はアセットをソースのフォルダから読む**（`TSUKINO_ENGINE_ROOT`）。Prefab や Tuning の JSON を直すだけなら
  ビルドし直さずに、そのまま起動して確かめられる（Release は exe の隣へ写したものを読むので、ビルドが要る）
- **画面の画像**: `Tools/Diagnostics/capture-window.ps1 -Exe <exe> -Cwd <作業フォルダ> -Out <png> [-Arg versus] [-Wait 30]`。
  起動して待ち、窓を PrintWindow で撮って、プロセス ID で止める
- **既定のフォント**: `FontComponent::fontHandle` が無効な文字は `EngineContext::builtinAssets->fonts.defaultFont` で描かれる
  （`FontRendererSystem` が毎フレーム読む）。言語ごとに字形を変えるときは、このハンドルを `assetManager->Load("….dfont")` の結果に
  書き換えるだけでよく、既にある文字も次のフレームから変わる。組み込みは `Tsukino.BuiltIn/Assets/Fonts/Default.dfont`（Noto Sans CJK JP）
- **`.dfont` の書き方**: UTF-8 の `キー = 値` の行。`SourceFile`（必須。`.dfont` からの相対パスの `.otf` / `.ttf`）・`FaceName`・
  `Size`（既定 32）。キャッシュは `Cache/<同じパス>.dfont`
- **キャッシュの出力先**: `Cache/` の下の相対パスは `FileSystem::ToCacheRelativePath` で作る（必ず相対パスになる）。
  `Cache / ToEngineRelativePath(...)` は、エンジンの素材がジャンクションでエンジンルートの外を指すと絶対パスのまま返ることがあり、
  ソースへ書き込んでしまう。ソースとキャッシュの拡張子が同じ物（`.dfont`・`.ktx`・`.mtl` など）は、書き込む前に
  `FileSystem::IsSameFile(ソース, 出力)` で同じ実体でないことを確かめる
- **キャッシュ（`Cache/`）が作り直される条件**（`AssetManager::Load`）: キャッシュが無い／ソースの更新日時がキャッシュより新しい／
  テクスチャの規則とキャッシュの形式・ミップの有無が違う。**`.dfont` が指す `.otf` を差し替えただけでは作り直されない**
  （`.dfont` の日時しか見ない）ので、`.dfont` を保存し直すか `Cache/` の該当ファイルを消す。ソースが無いときは古いキャッシュをそのまま使う。
  拡張子の対応（png/jpg → `.ktx`、obj/fbx/gltf → `.tsm` など）は `AssetManager::ConvertToCachePath`
- **テクスチャの取り込み規則**: `assetManager->SetTextureImportRule("Assets/Textures/UI", rule)`（パスにその文字列を含むテクスチャに効く。
  `TextureImportRule` は `compressedFormat`・`generateMips`・`allowMipSkip`）。最初のテクスチャを読む前に呼ぶ。規則に当てはまらない物は
  インポーターの既定のまま。sRGB か線形かはファイル名の慣習からインポーターが決める（`TextureImportRules.hpp`）
- **整形の道具の版の違い**: 手元の clang-format の版によっては、触っていない既存の行まで「ずれ」と判定される
  （`format.py --check` で、変更前のファイルにもずれが出るかで見分けられる）。そのときは自分のファイル全体を整形せず、
  追加した行だけ周りの書き方に合わせる。`format.py` に引数を付けずに流すとエンジン全体を書き換えるので、必ずファイルを指定する
- **整形をまたいだ比較**: `90a61db` でエンジン全体を clang-format した。それより前のコミットと比べるときは
  `python Tools/lint/diff_ignoring_format.py <古いコミット> -- <ファイル>...`（`--stat` で行数だけ）。
  `git diff -w` では改行位置の違いが残り、本当の変更が埋もれる。`git blame` は
  `git config blame.ignoreRevsFile .git-blame-ignore-revs` を一度設定すれば整形のコミットを飛ばす

### 影が出ないとき

1. ログに `ShadowPass: N of M shadow casters are outside every cascade` が出ていないか。出ていれば、影の範囲
   （`DirectionalLightComponent::shadow` の `distance`・`splitStart`）がシーンの縮尺に合っていない。既定値は
   1 ユニット = 1m の 150 で、カメラが遠いゲームでは届かない（ChronoSort は Prefab に 1400 / 400 を書いている）
2. ディレクショナルライトが `castShadow: true` か（`LightSystem` は `castShadow` の立ったライトだけを影に使う）
3. `shadowCasters` が少なければ、物が GBuffer パスに乗っていない。`CustomShaderComponent`（World パス）・
   フェード中・画面 UI のモデルは影を落とさない（設計どおり）

### このリポジトリでの作業の注意（エージェント向け）

- Git Bash の `sed -i` は CRLF を LF に変える。日本語を含む置き換えは、Python のスクリプトを**ファイルに書いて**流す
  （bash の here-document で日本語を Python に渡すと、文字コードが化けて一致しないことがある）
- Python の文字列で Windows のパス（`\f`・`\t` など）を書くときは raw 文字列にする
- `.bat` はPowerShell から直接呼ぶ（bash から `powershell -Command` 経由で呼ぶと出力が化ける）
- cmd の1行に `&&` でつないだ中の `%PATH%` は、行を読んだ時点で一度に展開される。途中で PATH を変える手順は
  `.cmd` に1行ずつ書く
- ゲームの `build.bat` は Shift_JIS、エンジンのファイルは UTF-8（C++ は BOM 付き）
