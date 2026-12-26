#!/bin/bash
# Builds blood_upscale.dll. Needs clang, lld, the headers of MinGW and the SDKs of NVIDIA (DLSS) and AMD (FidelityFX).
cd "$(dirname "$0")"; DLSS=${DLSS:-/tmp/sdk/dlss}; FFX=${FFX:-/tmp/sdk/fsr/Kits/FidelityFX}; LIBS=${LIBS:-/tmp/kit/winlib}
llvm-dlltool -m i386:x86-64 -d rt.def -l rt.lib
clang --target=x86_64-w64-mingw32 -O2 $FLAGS -c up.c -o up.o -I$DLSS/include -I$FFX || exit 1
clang --target=x86_64-w64-mingw32 -O2 -fno-emulated-tls -c link.c -o link.o || exit 1
lld-link /dll /entry:entry /out:blood_upscale.dll up.o link.o $DLSS/lib/Windows_x86_64/x64/nvsdk_ngx_d.lib rt.lib /libpath:$LIBS /nodefaultlib kernel32.lib user32.lib advapi32.lib version.lib ucrtbase.lib dxguid.lib
