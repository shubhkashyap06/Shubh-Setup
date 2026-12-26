# Shubh Setup

One click sets up a Windows 11 laptop for focused work. One more click puts every setting back.

It is a single 142 KB program by Shubh Kashyap. It changes the settings and closes. It adds nothing to startup and needs no administrator rights.

It also brings a liquid glass island and Bindu, a small pet with quick buttons. Both run only while you have them open.

![The glass island and Bindu on a dark wallpaper](docs/desktop-sea.jpg)

## Use it

1. Download [`ShubhSetup.exe`](dist/ShubhSetup.exe).
2. Open it and press **Set up my laptop**.
3. Sign out and back in.

To go back, open it again and press **Undo everything**. The file is not code-signed, so Windows may warn about an unknown publisher.

## What it changes

| Option | Effect |
|---|---|
| Speed | Faster menus, no transparency effects |
| Taskbar | Smaller app icons, small search icon, no flashing, number badges or Task View button |
| Taskbar hiding | Hides until you move the pointer to it |
| Wallpaper colour | Taskbar, Start and accent colour follow the wallpaper |
| Icons on the left | Optional, off unless you tick it |
| No taskbar clock | Optional, off unless you tick it. The island shows the time while it is open |
| Quiet | Tips, suggestions and suggested apps turned off |
| Developer Explorer | File extensions and hidden files shown, Explorer opens at This PC, "End task" on the taskbar |
| Clipboard | History with <kbd>Win</kbd>+<kbd>V</kbd> |
| Dark mode | For Windows and apps |
| Shortcut keys | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+ <kbd>T</kbd> Terminal, <kbd>V</kbd> VS Code, <kbd>D</kbd> Downloads, <kbd>G</kbd> GitHub, <kbd>C</kbd> Claude |
| Island | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>I</kbd> opens and closes it |
| Bindu | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>B</kbd> opens and closes it |
| Temp files | Deletes files older than 7 days from your own Temp folder. **Undo cannot bring them back** |

**Choose what changes** lets you apply only some of these. **Show island and Bindu** opens or closes both right away.

![The setup window](docs/setup.png)

## The island

A glass pill at the top of the screen with the time and battery. Hover over it for the date, RAM, media keys and a 25-minute focus timer. Its edges bend what is behind them, and its colours and text follow the wallpaper.

## Bindu

![Light glass and a violet Bindu on a bright wallpaper](docs/desktop-hills.jpg)

Bindu takes a short walk, then naps at an edge of the screen for 20 to 45 seconds. Click it for VS Code, Terminal, Note, Focus, GitHub and Claude, or drag it somewhere else. Note opens `Shubh Notes.txt` in your Documents folder. Undo leaves that file alone.

Bindu stays still during a focus timer and on battery saver. Both Bindu and the island hide behind full-screen programs.

## How it works

- `src/setup.c`: the window, the settings and undo. Plain Win32 in C.
- `src/live.cpp`: one process for the island and the pet, and the glass. The glass is a blurred copy of the screen behind the window, sampled through a rounded lens.
- `src/island.cpp`: the island. It redraws once a minute, or once a second while a timer runs.
- `src/pet.cpp`: Bindu and its quick buttons. Nothing is drawn while it naps.
- `src/ui.cpp`: the look of the setup window. The controls stay real Windows controls.
- The glass reads the pixels behind it when it opens or expands, and Bindu reads the spot where it stops. They stay in memory and are never saved or sent.
- Settings live in a table of registry values under `HKEY_CURRENT_USER`. Each original value is saved before its first change, and a second run never overwrites that backup.
- Temp cleanup looks only in `%LOCALAPPDATA%\Temp`. A file goes only if it was both created and last changed over 7 days ago. Files in use are skipped and links to other folders are never followed.
- The taskbar changes are all Windows' own settings, so nothing has to run for them. Older versions of Windows 11 ignore the smaller icons.
- The shortcut keys are ordinary Start menu shortcuts, so Windows listens for them and the app does not have to.
- To keep the island and pet shortcuts working, the app copies itself to `%LOCALAPPDATA%\ShubhSetup`. Undo removes the copy.

## Build and test

```sh
sudo apt install mingw-w64 wine xvfb
./build.sh
xvfb-run -a tests/undo.sh
```

The test applies everything twice, undoes it, and checks that the original values are back. It also checks that new temp files and linked folders are left alone.

## Status

Tested under Wine, not yet on a real Windows 11 laptop. Battery display, media keys, the shortcut keys, the taskbar changes and refreshing the glass while it is open still need checking there. With both open it used about 19 MB of private memory under Wine, and no measurable processor time while Bindu napped.
