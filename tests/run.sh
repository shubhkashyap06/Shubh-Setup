#!/bin/bash
# All checks: how typed alarms are read, then settings, reminders and undo.
set -e
cd "$(dirname "$0")/.."; mkdir -p build/tests
x86_64-w64-mingw32-g++ -Wall -static tests/alarms.cpp -o build/tests/alarms.exe
P="$(mktemp -d)"; env -u MALLOC_TRIM_THRESHOLD_ -u MALLOC_MMAP_THRESHOLD_ WINEDEBUG=-all WINEPREFIX="$P" timeout 120 wine build/tests/alarms.exe 2>/dev/null; WINEPREFIX="$P" timeout 10 wineserver -k 2>/dev/null || true; rm -rf "$P"
tests/undo.sh
