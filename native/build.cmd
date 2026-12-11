@echo off
rem Build LaolongGTALauncher.exe (MSVC x64). Run from a normal cmd window.
setlocal
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo ERROR: vswhere.exe not found. Install Visual Studio 2022 Build Tools with the C++ workload.
    exit /b 1
)
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH (
    echo ERROR: no Visual Studio installation with the C++ tools was found.
    exit /b 1
)
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1

if not exist build mkdir build
rc /nologo /fo build\app.res src\app.rc || exit /b 1

cl /nologo /utf-8 /std:c++17 /EHsc /O2 /MT /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS ^
  src\main.cpp src\core.cpp src\ini.cpp src\resources.generated.cpp ^
  /Fo:build\ /Fe:LaolongGTALauncher.exe ^
  /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:src\app.manifest ^
  build\app.res ^
  ..\third_party\WebView2LoaderStatic.lib ^
  ole32.lib oleaut32.lib shell32.lib shlwapi.lib advapi32.lib user32.lib gdi32.lib dwmapi.lib dxgi.lib uuid.lib ^
  version.lib winhttp.lib crypt32.lib || exit /b 1

echo.
echo Built: %CD%\LaolongGTALauncher.exe
