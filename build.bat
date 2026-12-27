@echo off
rem ---------------------------------------------------------------------------
rem Builds TsukinoEngine by itself (with Sandbox).
rem   build.bat            ... Debug
rem   build.bat Release    ... Release
rem
rem Prints nothing on success, only error lines on failure.
rem Do not call MSBuild directly (without the quiet flags it prints thousands of lines).
rem From a game repository, use the game's own build.bat instead.
rem Keep this file ASCII: cmd reads UTF-8 Japanese comments as commands on code page 932.
rem ---------------------------------------------------------------------------
setlocal

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Debug"

set "ROOT=%~dp0"
set "SLN=%ROOT%.build\TsukinoEngine.sln"

rem Find MSBuild (see Tools\premake\find-msbuild.cmd, which the build.bat of a game calls too)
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

rem Restore NuGet packages. premake writes the old packages.config format,
rem so -t:restore alone does nothing without -p:RestorePackagesConfig=true
if not exist "%ROOT%packages" (
    "%MSBUILD%" "%SLN%" -t:restore -p:RestorePackagesConfig=true -p:Configuration=%CONFIG% -p:Platform=x64 -nologo -v:q -clp:"ErrorsOnly;NoSummary"
    if errorlevel 1 exit /b 1
)

"%MSBUILD%" "%SLN%" /p:Configuration=%CONFIG% /p:Platform=x64 /m /nologo /v:q /clp:"ErrorsOnly;NoSummary"
exit /b %ERRORLEVEL%

