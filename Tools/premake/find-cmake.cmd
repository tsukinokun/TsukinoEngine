@echo off
rem ---------------------------------------------------------------------------
rem cmake.exe の場所を TSUKINO_CMAKE に入れる。premake が作るプロジェクト（SDL3・bgfx・
rem シェーダー）のビルド前の手順から
rem   call "<EngineRoot>\Tools\premake\find-cmake.cmd" "$(VSInstallDir)" || exit /b 1
rem の形で呼ぶ。呼んだ側の変数を書き換えるので、ここでは setlocal しないこと。
rem
rem   1) ビルドしている VS の CMake（C++ CMake tools）
rem   2) ほかの VS の CMake（C++ CMake tools 入りのうち最新）
rem   3) PATH の cmake
rem
rem どれも無ければ、MSBuild がエラーとして表示する形で理由を出して失敗する。
rem 黙って "cmake" にしておくと「コマンドが終了コード 1 で終わった」としか出ず、原因が分からない。
rem ---------------------------------------------------------------------------
set "TSUKINO_CMAKE=%~1Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if exist "%TSUKINO_CMAKE%" exit /b 0

set "TSUKINO_CMAKE="
set "TSUKINO_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%TSUKINO_VSWHERE%" call :from_vswhere
if defined TSUKINO_CMAKE exit /b 0

where cmake >nul 2>&1
if not errorlevel 1 (
    set "TSUKINO_CMAKE=cmake"
    exit /b 0
)

echo find-cmake.cmd : error TSUKINO0001: CMake was not found. Add "C++ CMake tools for Windows" to Visual Studio (or put cmake on PATH).
exit /b 1

rem for /f の書き方は find-msbuild.cmd と同じ理由でこの形にしてある。崩さないこと
:from_vswhere
for /f "usebackq tokens=*" %%i in (`^""%TSUKINO_VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath^"`) do (
    if exist "%%i\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "TSUKINO_CMAKE=%%i\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
)
goto :eof
