#!/bin/bash
# Checks under Wine that the settings, the reminders and undo do what they say. Needs wine and a display (or xvfb-run).
set -e
cd "$(dirname "$0")/.."
export WINEDEBUG=-all WINEPREFIX="$(mktemp -d)"
unset "${!MALLOC_@}"
trap 'timeout 10 wineserver -k 2>/dev/null || true; rm -rf "$WINEPREFIX"' EXIT
timeout 120 wineboot -i >/dev/null 2>&1; timeout 20 wineserver -k || true; sleep 1; wineserver -p # Wine starts its task scheduler on the second boot; -p keeps it up
APP=dist/ShubhSetup.exe; ADV='HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced'; OWN='HKCU\Software\ShubhSetup'
app() { timeout 60 wine $APP "$@" 2>/dev/null; }
setreg() { timeout 30 wine reg add "$1" /v "$2" /t "$3" /d "$4" /f >/dev/null 2>&1; }
val() { timeout 30 wine reg query "$1" /v "$2" 2>/dev/null | tr -d '\r' | awk -v n="$2" '$1==n{print $3}'; }
tasks() { ls "$WINEPREFIX/drive_c/windows/system32/tasks" 2>/dev/null | grep -c '^Shubh Setup' || true; }
links() { find "$WINEPREFIX/" -path '*Shubh Setup*' -name '*.lnk' | wc -l; }
is() { [ "$2" = "$3" ] && echo "ok   $1" || { echo "FAIL $1: got '$2', want '$3'"; exit 1; }; }

setreg "$ADV" HideFileExt REG_DWORD 1; setreg "$ADV" TaskbarBadges REG_DWORD 1; setreg 'HKCU\Control Panel\Desktop' MenuShowDelay REG_SZ 400; setreg 'HKCU\Software\Microsoft\Windows\DWM' AccentColor REG_DWORD 0x123456
TMPD="$(find "$WINEPREFIX/drive_c/users" -maxdepth 4 -path '*AppData/Local' -type d | head -1)/Temp"; mkdir -p "$TMPD/old/sub" "$TMPD/mixed" "$WINEPREFIX/outside"
echo x > "$TMPD/old/sub/a.txt"; echo x > "$TMPD/mixed/old.txt"; echo x > "$TMPD/mixed/new.txt"; echo x > "$WINEPREFIX/outside/keep.txt"
ln -s "$WINEPREFIX/outside" "$TMPD/link"
touch -d '30 days ago' "$TMPD/old/sub/a.txt" "$TMPD/mixed/old.txt" "$WINEPREFIX/outside/keep.txt"; touch -d '30 days ago' "$TMPD/old/sub" "$TMPD/old"
for i in 1 2 3 4 5 6 7 8; do if app /alarm 6 pm gym; then break; fi; sleep 1; done # Wine's scheduler needs a moment the first time

if [ -n "$OLD" ]; then # OLD=path of an earlier version: upgrade from it
  timeout 60 wine "$OLD" /apply 2>/dev/null
  [ "$(links)" -ge 7 ] || { echo "FAIL the old version did not start"; exit 1; }
fi
app /apply
app /apply   # a second run must not overwrite the saved originals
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
is "taskbar state saved" "$(val "$OWN" Taskbar | wc -w)" 1
is "shortcuts made" "$(links)" 10
is "the planner and the widgets have theirs" "$(find "$WINEPREFIX/" -name 'Planner.lnk' -o -name 'Widgets.lnk' | wc -l)" 2
is "the dog has his shortcut" "$(find "$WINEPREFIX/" -name 'Gogo.lnk' | wc -l)" 1
is "nothing left of Bindu" "$(find "$WINEPREFIX/" -name 'Bindu.lnk' | wc -l)" 0
is "water every hour" "$(val "$OWN\\Reminders" Water)" 0x3c
is "a break every 50 minutes" "$(val "$OWN\\Reminders" Break)" 0x32
is "the gym alarm is saved" "$(val "$OWN\\Reminders" Alarm1)" '1800|D|0|Gym'
is "Windows has all three reminders" "$(tasks)" 3
app /alarm call home at 9:30 pm weekdays
is "a second alarm" "$(val "$OWN\\Reminders" Alarm2 | cut -d'|' -f1,2)" '2130|W'
is "Windows has it too" "$(tasks)" 4
app /alarm no time in this || is "an alarm without a time is refused" $? 1
PLAN="$(find "$WINEPREFIX/drive_c/users" -maxdepth 2 -name Documents | grep -v Public | head -1)/Shubh Planner.json"
app /add gym at 6 pm every weekday
is "a typed plan is in the plan file" "$(grep -c '"Gym"' "$PLAN")" 1
is "Windows has the next planned time" "$(tasks)" 5
is "and the app knows which one" "$(val "$OWN\\Reminders" PlanNext | wc -c)" 13
app /add || is "nothing typed, nothing added" $? 1
setreg 'HKCU\Software\Microsoft\Windows\DWM' AccentColor REG_DWORD 0x999999 # as Windows would
is "nothing starts with Windows" "$(val 'HKCU\Software\Microsoft\Windows\CurrentVersion\Run' ShubhSetup)$(val 'HKCU\Software\Microsoft\Windows\CurrentVersion\Run' 'Shubh')" ""

app /undo
is "extensions restored" "$(val "$ADV" HideFileExt)" 0x1
is "menus restored" "$(val 'HKCU\Control Panel\Desktop' MenuShowDelay)" 400
is "added value removed" "$(val "$ADV" Hidden)" ""
is "accent colour restored" "$(val 'HKCU\Software\Microsoft\Windows\DWM' AccentColor)" 0x123456
is "icon size restored" "$(val "$ADV" IconSizePreference)" ""
is "badges restored" "$(val "$ADV" TaskbarBadges)" 0x1
is "own key removed" "$(timeout 30 wine reg query "$OWN" >/dev/null 2>&1 && echo there || echo gone)" gone
is "reminders removed from Windows" "$(tasks)" 0
is "no files left" "$(find "$WINEPREFIX/" -path '*Shubh*Setup*' | wc -l)" 0
is "your plans stay" "$(grep -c '"Gym"' "$PLAN")" 1
echo "All good."
