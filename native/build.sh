#!/usr/bin/env bash
# Build LaolongGTALauncher.exe with the MSVC compiler found on this machine.
# vcvars64.bat is not used (it calls reg.exe); the include/lib paths are set
# directly instead.
set -euo pipefail
cd "$(dirname "$0")"

MSVC="${MSVC_DIR:-D:/VS2022BuildTools/VC/Tools/MSVC/14.44.35207}"
SDK="${SDK_DIR:-D:/Windows Kits/10}"
SDKVER="${SDK_VER:-10.0.26100.0}"

export MSYS2_ARG_CONV_EXCL='*'
export INCLUDE="$(cygpath -w "$MSVC/include");$(cygpath -w "$SDK/Include/$SDKVER/ucrt");$(cygpath -w "$SDK/Include/$SDKVER/um");$(cygpath -w "$SDK/Include/$SDKVER/shared");$(cygpath -w "$SDK/Include/$SDKVER/winrt");$(cygpath -w "$PWD/src");$(cygpath -w "$PWD/../third_party")"
export PATH="$(cygpath -u "$SDK/bin/$SDKVER/x64"):$PATH"
export LIB="$(cygpath -w "$MSVC/lib/x64");$(cygpath -w "$SDK/Lib/$SDKVER/ucrt/x64");$(cygpath -w "$SDK/Lib/$SDKVER/um/x64")"
CL="$MSVC/bin/Hostx64/x64/cl.exe"
RC="$SDK/bin/$SDKVER/x64/rc.exe"
LINK="$MSVC/bin/Hostx64/x64/link.exe"

mkdir -p build
"$RC" /nologo /fo build/app.res src/app.rc

"$CL" /nologo /utf-8 /std:c++17 /EHsc /O2 /MT /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS \
  src/main.cpp src/core.cpp src/ini.cpp src/resources.generated.cpp \
  /Fo:build/ /Fe:LaolongGTALauncher.exe \
  /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:src/app.manifest \
  build/app.res \
  ../third_party/WebView2LoaderStatic.lib \
  ole32.lib oleaut32.lib shell32.lib shlwapi.lib advapi32.lib user32.lib gdi32.lib dwmapi.lib dxgi.lib uuid.lib \
  version.lib winhttp.lib crypt32.lib

echo "built: $(pwd)/LaolongGTALauncher.exe"
ls -la LaolongGTALauncher.exe
