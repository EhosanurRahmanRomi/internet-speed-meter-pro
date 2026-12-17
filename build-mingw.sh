#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
CXX="${NETPULSE_CXX:-x86_64-w64-mingw32-g++}"
WINDRES="${NETPULSE_WINDRES:-x86_64-w64-mingw32-windres}"
"$WINDRES" -I assets assets/app.rc -o build/app.res.o
"$CXX" -std=c++17 -O2 -Wall -Wextra -municode -mwindows \
 -static -static-libgcc -static-libstdc++ \
 src/main.cpp src/bluetooth_win.cpp build/app.res.o -o build/NetPulse.exe \
 -lgdiplus -liphlpapi -lws2_32 -lcomctl32 -lcomdlg32 -lshell32 -lole32 -ldwmapi -luuid -lsetupapi -lgdi32 -ladvapi32 -luxtheme
if command -v makensis >/dev/null 2>&1; then makensis installer.nsi; fi
