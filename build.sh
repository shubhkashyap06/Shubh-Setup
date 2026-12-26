#!/bin/sh
# Needs mingw-w64 (Ubuntu: sudo apt install mingw-w64). Output: dist/ShubhSetup.exe
set -e
cd "$(dirname "$0")"
M=x86_64-w64-mingw32; mkdir -p build dist
$M-windres -I src src/app.rc -o build/app.o
$M-gcc -Os -Wall -municode -c src/setup.c -o build/setup.o
$M-g++ -Os -Wall -fno-exceptions -fno-rtti -municode -c src/island.cpp -o build/island.o
$M-g++ -s -static -municode -mwindows build/setup.o build/island.o build/app.o -o dist/ShubhSetup.exe -lgdiplus -lole32 -luuid -lshell32 -lgdi32 -ladvapi32 -lcomctl32
ls -l dist/ShubhSetup.exe
