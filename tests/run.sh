#!/bin/bash
# All checks: how typed alarms and plans are read, the plan file, the way from a player to the notch, then settings, reminders and undo. The sync has its own: sync.sh.
set -e
cd "$(dirname "$0")/.."; mkdir -p build/tests
x86_64-w64-mingw32-g++ -Wall -static tests/alarms.cpp -o build/tests/alarms.exe
x86_64-w64-mingw32-g++ -static -fno-threadsafe-statics tests/song.cpp -o build/tests/song.exe -lgdiplus -lole32 -luuid -lshlwapi -luser32 -lgdi32
x86_64-w64-mingw32-g++ -static tests/plans.cpp src/plan.cpp src/sync.cpp -o build/tests/plans.exe -lole32 -lshell32 -ladvapi32 -luser32 -lwinhttp -lbcrypt -lcrypt32 -lws2_32
unset "${!MALLOC_@}"; export WINEDEBUG=-all WINEPREFIX="$(mktemp -d)"
for t in alarms plans song; do timeout 120 wine build/tests/$t.exe 2>/dev/null; done
timeout 10 wineserver -k 2>/dev/null || true; rm -rf "$WINEPREFIX"
tests/undo.sh
