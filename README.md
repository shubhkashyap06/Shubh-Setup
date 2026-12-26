# Shubh Setup

One click sets up a Windows 11 laptop for focused work. One more click puts everything back.

It is a single 110 KB program by Shubh Kashyap. It changes the settings and closes. It adds nothing to startup and needs no administrator rights.

![The app window](docs/shot-app.png)

## Use it

1. Download [`ShubhSetup.exe`](dist/ShubhSetup.exe).
2. Open it and press **Set up my laptop**.
3. Sign out and back in.

To go back, open it again and press **Undo everything**. The file is not code-signed, so Windows may warn about an unknown publisher.

## What it changes

| Option | Effect |
|---|---|
| Speed | Faster menus, no transparency effects |
| Taskbar | Small search icon, no Task View button |
| Quiet | Tips, suggestions and suggested apps turned off |
| Developer Explorer | File extensions and hidden files shown, Explorer opens at This PC, "End task" on the taskbar |
| Clipboard | History with <kbd>Win</kbd>+<kbd>V</kbd> |
| Dark mode | For Windows and apps |
| Shortcut keys | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+ <kbd>T</kbd> Terminal, <kbd>V</kbd> VS Code, <kbd>D</kbd> Downloads, <kbd>G</kbd> GitHub, <kbd>C</kbd> Claude |
| Island | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>I</kbd> opens and closes it |

**Choose what changes** lets you apply only some of these.

## The island

![The island, expanded](docs/shot-open.png)

A small pill at the top of the screen with the time and battery. Hover over it for the date, RAM, media keys and a 25-minute focus timer. It is a process only while it is open: about 17 MB of private memory, measured under Wine.

## How it works

- `src/setup.c`: the window, the settings and undo. Plain Win32 in C.
- `src/island.cpp`: the island, drawn with GDI+ on a layered window. It redraws once a minute, or once a second while a timer runs.
- Settings live in a table of registry values under `HKEY_CURRENT_USER`. Each original value is saved before its first change, and a second run never overwrites that backup.
- The shortcut keys are ordinary Start menu shortcuts, so Windows listens for them and the app does not have to.
- To keep the island shortcut working, the app copies itself to `%LOCALAPPDATA%\ShubhSetup`. Undo removes the copy.

## Build and test

```sh
sudo apt install mingw-w64 wine xvfb
./build.sh
xvfb-run -a tests/undo.sh
```

The test applies everything twice, undoes it, and checks that the original values are back.

## Status

Tested under Wine, not yet on a real Windows 11 laptop. Battery display, media keys and the shortcut keys still need checking there.
