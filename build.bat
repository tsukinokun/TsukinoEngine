@echo off
rem ---------------------------------------------------------------------------
rem TsukinoEngine 単体（Sandbox 込み）のビルド。
rem   build.bat            … Debug をビルド
rem   build.bat Release    … Release をビルド
rem
rem 成功時の出力は 0 行、失敗時はエラー行だけになる。
rem MSBuild を直接叩かないこと（静音フラグを忘れると数千行出る）。
rem ゲーム側リポジトリから使う場合は、そちら側の build.bat を使うこと。
rem ---------------------------------------------------------------------------
setlocal

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Debug"

set "ROOT=%~dp0"
set "SLN=%ROOT%.build\TsukinoEngine.sln"

rem MSBuild の場所を解決する（探し方と理由は Tools\premake\find-msbuild.cmd。ゲームの build.bat も同じものを呼ぶ）
call "%ROOT%Tools\premake\find-msbuild.cmd"

if not exist "%MSBUILD%" (
    echo build.bat: MSBuild not found. Install Visual Studio 2022 with the "Desktop development with C++" workload.
    exit /b 1
)

rem Run premake every time. A game that includes this engine writes the same .vcxproj files
rem with its own paths, so building the engine after the game would fail with the old ones.
rem This also picks up new source files.
pushd "%ROOT%"
"%ROOT%vendor\premake5.exe" vs2022 >nul
if errorlevel 1 (
    popd
    echo build.bat: premake failed. Run vendor\premake5.exe vs2022 to see why.
    exit /b 1
)
popd

rem NuGet の復元。premake が吐くのは旧形式の packages.config なので
rem -t:restore だけでは復元されず -p:RestorePackagesConfig=true が要る
if not exist "%ROOT%packages" (
    "%MSBUILD%" "%SLN%" -t:restore -p:RestorePackagesConfig=true -p:Configuration=%CONFIG% -p:Platform=x64 -nologo -v:q -clp:"ErrorsOnly;NoSummary"
    if errorlevel 1 exit /b 1
)

"%MSBUILD%" "%SLN%" /p:Configuration=%CONFIG% /p:Platform=x64 /m /nologo /v:q /clp:"ErrorsOnly;NoSummary"
exit /b %ERRORLEVEL%

