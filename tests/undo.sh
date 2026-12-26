#!/bin/bash
# Checks under Wine that undo brings back every setting. Needs wine and a display (or xvfb-run).
set -e
cd "$(dirname "$0")/.."
export WINEDEBUG=-all WINEPREFIX="$(mktemp -d)"
unset "${!MALLOC_@}"
trap 'wineserver -k 2>/dev/null || true; rm -rf "$WINEPREFIX"' EXIT
wineboot -i >/dev/null 2>&1
ADV='HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced'
val() { wine reg query "$1" /v "$2" 2>/dev/null | tr -d '\r' | awk -v n="$2" '$1==n{print $3}'; }
is() { [ "$2" = "$3" ] && echo "ok   $1" || { echo "FAIL $1: got '$2', want '$3'"; exit 1; }; }
wine reg add "$ADV" /v HideFileExt /t REG_DWORD /d 1 /f >/dev/null 2>&1
wine reg add "$ADV" /v TaskbarBadges /t REG_DWORD /d 1 /f >/dev/null 2>&1
wine reg add 'HKCU\Control Panel\Desktop' /v MenuShowDelay /d 400 /f >/dev/null 2>&1
wine reg add 'HKCU\Software\Microsoft\Windows\DWM' /v AccentColor /t REG_DWORD /d 0x123456 /f >/dev/null 2>&1
TMPD="$(find "$WINEPREFIX/drive_c/users" -maxdepth 4 -path '*AppData/Local' -type d | head -1)/Temp"; mkdir -p "$TMPD/old/sub" "$TMPD/mixed" "$WINEPREFIX/outside"
echo x > "$TMPD/old/sub/a.txt"; echo x > "$TMPD/mixed/old.txt"; echo x > "$TMPD/mixed/new.txt"; echo x > "$WINEPREFIX/outside/keep.txt"
ln -s "$WINEPREFIX/outside" "$TMPD/link"
touch -d '30 days ago' "$TMPD/old/sub/a.txt" "$TMPD/mixed/old.txt" "$WINEPREFIX/outside/keep.txt"; touch -d '30 days ago' "$TMPD/old/sub" "$TMPD/old"
wine dist/ShubhSetup.exe /apply
wine dist/ShubhSetup.exe /apply   # a second run must not overwrite the saved originals
is "extensions shown" "$(val "$ADV" HideFileExt)" 0x0
is "menus fast" "$(val 'HKCU\Control Panel\Desktop' MenuShowDelay)" 50
is "taskbar colour on" "$(val 'HKCU\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize' ColorPrevalence)" 0x1
is "taskbar icons small" "$(val "$ADV" IconSizePreference)" 0x0
is "badges off" "$(val "$ADV" TaskbarBadges)" 0x0
is "flashing off" "$(val "$ADV" TaskbarFlashing)" 0x0
is "clock left alone" "$(val "$ADV" ShowSystrayDateTimeValueName)" ""
is "icon side left alone" "$(val "$ADV" TaskbarAl)" ""
is "old temp file gone" "$(ls "$TMPD/old/sub/a.txt" "$TMPD/mixed/old.txt" 2>/dev/null | wc -l)" 0
is "new temp file kept" "$(ls "$TMPD/mixed/new.txt" | wc -l)" 1
is "linked folder untouched" "$(ls "$WINEPREFIX/outside/keep.txt" | wc -l)" 1
is "taskbar state saved" "$(val 'HKCU\Software\ShubhSetup' Taskbar | wc -w)" 1
wine reg add 'HKCU\Software\Microsoft\Windows\DWM' /v AccentColor /t REG_DWORD /d 0x999999 /f >/dev/null 2>&1 # as Windows would
is "shortcuts made" "$(find "$WINEPREFIX/" -path '*Shubh Setup*' -name '*.lnk' | wc -l)" 7
wine dist/ShubhSetup.exe /undo
is "extensions restored" "$(val "$ADV" HideFileExt)" 0x1
is "menus restored" "$(val 'HKCU\Control Panel\Desktop' MenuShowDelay)" 400
is "added value removed" "$(val "$ADV" Hidden)" ""
is "accent colour restored" "$(val 'HKCU\Software\Microsoft\Windows\DWM' AccentColor)" 0x123456
is "icon size restored" "$(val "$ADV" IconSizePreference)" ""
is "badges restored" "$(val "$ADV" TaskbarBadges)" 0x1
is "own key removed" "$(val 'HKCU\Software\ShubhSetup' Applied)" ""
is "no files left" "$(find "$WINEPREFIX/" -path '*Shubh*Setup*' | wc -l)" 0
