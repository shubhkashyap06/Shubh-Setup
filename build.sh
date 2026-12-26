#!/bin/sh
# Needs mingw-w64 (Ubuntu: sudo apt install mingw-w64). Output: dist/ShubhSetup.exe
set -e
cd "$(dirname "$0")"
M=x86_64-w64-mingw32; mkdir -p build dist
$M-windres -I src src/app.rc -o build/app.o
$M-gcc -Os -Wall -municode -c src/setup.c -o build/setup.o
for f in live island pet ui; do $M-g++ -O2 -Wall -fno-exceptions -fno-rtti -municode -c src/$f.cpp -o build/$f.o; done
$M-g++ -s -static -municode -mwindows build/setup.o build/live.o build/island.o build/pet.o build/ui.o build/app.o -o dist/ShubhSetup.exe -lgdiplus -ldwmapi -lole32 -luuid -lshell32 -lgdi32 -ladvapi32 -lcomctl32
ls -l dist/ShubhSetup.exe
