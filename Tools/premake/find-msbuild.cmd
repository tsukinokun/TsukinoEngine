@echo off
rem ---------------------------------------------------------------------------
rem Puts the path of MSBuild into MSBUILD. Called by build.bat (engine and games) as
rem   call "<EngineRoot>\Tools\premake\find-msbuild.cmd"
rem It changes the caller's variables, so do not use setlocal here.
rem
rem Keep this file ASCII: cmd on a Japanese Windows (code page 932) misreads UTF-8
rem comments and tries to run pieces of them ("... is not recognized").
rem
rem msbuild is not on PATH, and its folder depends on the version and edition of Visual Studio.
rem Searched in this order:
rem
rem   1) VS2022 (17.x) with C++ CMake tools   premake writes vs2022 projects (v143)
rem   2) the latest VS with C++ CMake tools
rem   3) VS2022 (17.x)                        when no VS has the CMake tools
rem   4) the latest VS
rem   5) a fixed path                         when there is no vswhere
rem
rem SDL, bgfx and the shaders run CMake during the build (find-cmake.cmd). A VS without the
rem CMake tools would borrow the CMake of another VS, and the VS that builds the static
rem libraries would differ from the one that links them. That is why 1) and 2) come first
rem (with only 3) and 4), the build stopped when VS2022 was added later without them).
rem Do not drop 2) and 4) either: a PC with only VS2026 would find nothing.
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
rem Do not pass the version range as an argument: when "[17.0,18.0)" comes from a variable, its
rem closing parenthesis ends the one of "for" ("-products was unexpected at this time").
rem Quoting the path of the exe inside for /f breaks cmd's parsing, so the whole command is
rem wrapped in ^". Keep this form (otherwise it says 'C:\Program' is not recognized and
rem silently goes on to the next candidate).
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
