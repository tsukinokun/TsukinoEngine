@echo off
rem ---------------------------------------------------------------------------
rem MSBuild の場所を MSBUILD に入れる。build.bat（エンジン・ゲームとも）から
rem   call "<EngineRoot>\Tools\premake\find-msbuild.cmd"
rem の形で呼ぶ。呼んだ側の変数を書き換えるので、ここでは setlocal しないこと。
rem
rem msbuild は PATH に無く、置き場は Visual Studio の版とエディションで変わるため、順に探す。
rem
rem   1) VS2022 (17.x) で C++ CMake tools 入り   premake は vs2022 形式（v143）を吐く
rem   2) 最新の VS で C++ CMake tools 入り
rem   3) VS2022 (17.x)                          CMake tools が無い環境の保険
rem   4) 最新の VS
rem   5) 決め打ちパス                           vswhere 自体が無い古い環境の保険
rem
rem SDL・bgfx・シェーダーはビルドの途中で CMake を呼ぶ（find-cmake.cmd）。
rem CMake tools の無い VS を選ぶと、別の VS の CMake を借りることになり、
rem 静的ライブラリを作る VS とリンクする VS がずれる。CMake tools 入りを先に探すのはそのため
rem （以前は 3) と 4) だけで、VS2022 を後から CMake tools 無しで入れた環境でビルドが止まった）。
rem 2) と 4) を消して VS2022 だけにするのも避ける（VS2026 しか無い環境で見つからなくなる）。
rem ---------------------------------------------------------------------------
set "MSBUILD="
set "TSUKINO_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%TSUKINO_VSWHERE%" call :vs2022_cmake
if not defined MSBUILD if exist "%TSUKINO_VSWHERE%" call :latest_cmake
if not defined MSBUILD if exist "%TSUKINO_VSWHERE%" call :vs2022
if not defined MSBUILD if exist "%TSUKINO_VSWHERE%" call :latest
if not defined MSBUILD set "MSBUILD=C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe"
goto :eof

rem ---------------------------------------------------------------------------
rem バージョン範囲を引数で渡す形にはしないこと。"[17.0,18.0)" を変数経由で展開すると、
rem 閉じ括弧が for の括弧を先に閉じてしまい「-products was unexpected at this time」で落ちる。
rem for /f の中で実行ファイルのパスを引用符で囲むと cmd の解析が壊れるため、
rem コマンド全体を ^" で包んである。この形を崩さないこと
rem （崩すと 'C:\Program' is not recognized で黙って次の候補に落ちる）。
rem ---------------------------------------------------------------------------
:vs2022_cmake
for /f "usebackq tokens=*" %%i in (`^""%TSUKINO_VSWHERE%" -version "[17.0,18.0)" -products * -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath^"`) do (
    if exist "%%i\MSBuild\Current\Bin\MSBuild.exe" set "MSBUILD=%%i\MSBuild\Current\Bin\MSBuild.exe"
)
goto :eof

:latest_cmake
for /f "usebackq tokens=*" %%i in (`^""%TSUKINO_VSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath^"`) do (
    if exist "%%i\MSBuild\Current\Bin\MSBuild.exe" set "MSBUILD=%%i\MSBuild\Current\Bin\MSBuild.exe"
)
goto :eof

:vs2022
for /f "usebackq tokens=*" %%i in (`^""%TSUKINO_VSWHERE%" -version "[17.0,18.0)" -products * -requires Microsoft.Component.MSBuild -property installationPath^"`) do (
    if exist "%%i\MSBuild\Current\Bin\MSBuild.exe" set "MSBUILD=%%i\MSBuild\Current\Bin\MSBuild.exe"
)
goto :eof

:latest
for /f "usebackq tokens=*" %%i in (`^""%TSUKINO_VSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild -property installationPath^"`) do (
    if exist "%%i\MSBuild\Current\Bin\MSBuild.exe" set "MSBUILD=%%i\MSBuild\Current\Bin\MSBuild.exe"
)
goto :eof
