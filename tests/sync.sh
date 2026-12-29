#!/bin/bash
# The laptop's sync together with the web planner's, under Wine. Needs a Supabase: CLOUD, CLOUD_KEY, CLOUD_PROVIDER (planner/serve.mjs has a stand-in)
set -e
cd "$(dirname "$0")/.."; mkdir -p build/tests; export CLOUD=${CLOUD:-http://localhost:8080} CLOUD_KEY=${CLOUD_KEY:-sb_publishable_test} WHO=laptop$(date +%s)@example.com LAPTOP=build/tests/peer.exe
x86_64-w64-mingw32-g++ -static tests/peer.cpp src/plan.cpp src/sync.cpp -o $LAPTOP -lole32 -lshell32 -ladvapi32 -luser32 -lwinhttp -lbcrypt -lcrypt32 -lws2_32
unset "${!MALLOC_@}"; export WINEDEBUG=-all WINEPREFIX="$(mktemp -d)"; B="$WINEPREFIX/browser.sh"; printf '#!/bin/sh\nexec curl -sL -o /dev/null "$1&login_hint=%s"\n' "$WHO" > "$B"; chmod +x "$B" # a browser that signs in by itself
timeout 60 wine reg add 'HKCU\Software\Wine\WineBrowser' /v Browsers /d "$B" /f >/dev/null 2>&1; node --test planner/tests/laptop.test.js; timeout 10 wineserver -k 2>/dev/null || true; rm -rf "$WINEPREFIX"
