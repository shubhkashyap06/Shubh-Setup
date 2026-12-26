#!/bin/sh
# Builds dist/ShubhSetup.exe. Needs mingw-w64 (Ubuntu: sudo apt install mingw-w64).
set -e
cd "$(dirname "$0")"
M=x86_64-w64-mingw32; mkdir -p build dist; W="-Wall -Wextra -Wno-missing-field-initializers -Wno-unused-parameter"
$M-windres -I src src/app.rc -o build/app.o
for f in main engine; do $M-gcc -Os $W -municode -c src/$f.c -o build/$f.o; done
C="-fno-exceptions -fno-rtti -fno-threadsafe-statics -ffunction-sections -municode"  # keeps the file small
for f in window ui remind island gogo; do $M-g++ -Os $W $C -c src/$f.cpp -o build/$f.o; done
$M-g++ -O2 $W $C -c src/live.cpp -o build/live.o  # draws the glass, so speed matters here
$M-g++ -s -static -Wl,--gc-sections -municode -mwindows build/*.o -o dist/ShubhSetup.exe -lgdiplus -ldwmapi -lole32 -loleaut32 -luuid -lshell32 -lgdi32 -ladvapi32 -lcomctl32 -ltaskschd -lpowrprof -lwinmm
ls -l dist/ShubhSetup.exe
