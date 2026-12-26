<p align="center"><img src="docs/gogo.gif" width="228" alt="Gogo, a pixel dog, smiles, walks, lifts a dumbbell and brings a water bowl"></p>

<h1 align="center">Shubh Setup</h1>

<p align="center">One click sets up your Windows 11 laptop for focused work.<br>Gogo, a small pixel dog, looks after you while you do it.</p>

<p align="center"><a href="https://github.com/shubhkashyap06/Shubh-Setup/releases/latest/download/ShubhSetup.exe"><img src="docs/download.png" width="331" alt="Download for Windows 11"></a></p>

<p align="center">About 165 KB. No installer, no administrator rights, nothing added to startup.</p>

![6 pm on a violet desktop: the glass island is open at the top, and Gogo holds a dumbbell under a bubble that says "Gym. It's 6:00 PM. Time to go."](docs/desktop-gym.jpg)

## Start

1. Press the yellow button above, then open `ShubhSetup.exe`.
2. Give your dog a name, or keep Gogo.
3. Press **Set up my laptop**, then sign out and back in once.

That is all. To choose for yourself, press **Let me choose first**. To go back, open the app again and press **Undo everything**.

| 1. Your dog | 2. Reminders | 3. Your laptop |
|---|---|---|
| ![A big Gogo, a field for his name and a yellow button](docs/setup-1.png) | ![Water and break times, and alarms typed as plain words](docs/setup-2.png) | ![Fourteen switches, such as Calm taskbar and Dark mode](docs/setup-3.png) |

> **If Windows warns you:** the file is new and not code-signed, so Windows may say the publisher is unknown. Press **More info**, then **Run anyway**. If [Smart App Control](https://support.microsoft.com/en-us/topic/what-is-smart-app-control-285ea03d-fa88-4d56-882e-6698afdb7003) is switched on, it may block the file, and Windows has no way to allow just one app.

## Gogo

| Smiles | Cries | Drinks | Rests | Trains | Naps |
|:-:|:-:|:-:|:-:|:-:|:-:|
| ![Gogo smiling](docs/smile.gif) | ![Gogo crying](docs/cry.gif) | ![Gogo with a water bowl](docs/water.gif) | ![Gogo lying down next to a cup](docs/break.gif) | ![Gogo with a dumbbell](docs/gym.gif) | ![Gogo asleep](docs/nap.gif) |
| when you do it | when you ignore him | with you | with chai | at 6 pm | most of the day |

| Click him for your apps | Ignore him and see |
|---|---|
| ![Gogo with seven round glass buttons around him: VS Code, Terminal, Note, Remind, Focus, GitHub and Claude](docs/click-him.png) | ![Gogo crying under a bubble that says "Time for water. Please? Just one glass."](docs/ignore-him.png) |

- **Rename him** on the first page of the app, whenever you like.
- **Stroke him** by resting the pointer on him. He smiles.
- **Move him** by dragging. He takes a short walk now and then, and stays out of your way at an edge of the screen.
- **Note** opens `Shubh Notes.txt` in your Documents folder.
- His scarf changes with your wallpaper, so he always stands out.

## Reminders

| | Choices | To begin with |
|---|---|---|
| Drink water | Off, 30 min, 45 min, 1 hour, 2 hours | Every hour |
| Take a break | Off, 25, 50 or 90 min | Every 50 min, with a 5-minute countdown |
| Your own alarms | Up to 8 | None |

Type an alarm the way you would say it:

| You type | He understands |
|---|---|
| `6 pm gym` | Gym, every day at 6:00 PM |
| `9 am standup weekdays` | Standup, Monday to Friday at 9:00 AM |
| `call home at 9:30 pm` | Call home, every day at 9:30 PM |
| `tomorrow 9 am exam` | Exam, tomorrow at 9:00 AM |
| `in 20 min tea` | Tea, once, 20 minutes from now |

- Every reminder has two buttons: done, or **In 10 min**.
- Water and break reminders leave you alone while you are away, in a full-screen program or in focus time.
- Alarms always come, even over a full-screen program. If the laptop was asleep, the alarm comes when it wakes, unless it is over an hour late.
- The laptop has to be on and you have to be signed in. Gogo cannot wake it up.

## Keys

| Press | To open |
|---|---|
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd> | Gogo. Press again to send him away |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>I</kbd> | The island. Press again to close it |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>R</kbd> | Reminders |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>T</kbd> or <kbd>V</kbd> | Terminal or VS Code |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>D</kbd> | Downloads |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>G</kbd> or <kbd>C</kbd> | GitHub or Claude |

## The island

A glass pill at the top of the screen with the time and the battery. Rest the pointer on it for the date, memory use, music buttons and a 25-minute focus timer. Its edges bend what is behind them, and its colours follow your wallpaper.

![A green desktop with Gogo and a water bowl. His bubble says "Time for water"](docs/desktop-water.jpg)

## What it changes

Every line is one switch in the app.

| Switch | What it does |
|---|---|
| Calm taskbar | Smaller app icons and a small search icon. No badges, no flashing, no Task View button |
| Hide the taskbar | It slides up when you point at it |
| Wallpaper colours | Taskbar, Start and accent colour follow the wallpaper |
| Dark mode | For Windows and your apps |
| Faster menus | Menus open sooner, transparency effects are off |
| No tips or ads | Windows stops suggesting tips and apps |
| Developer files | File endings and hidden files are shown, Explorer opens at This PC, and "End task" appears on the taskbar |
| Clipboard history | <kbd>Win</kbd> + <kbd>V</kbd> shows what you copied |
| App keys, Glass island, Gogo on a key | The keys above |
| Icons on the left, No taskbar clock | Off unless you switch them on |
| Clear old temp files | Deletes files in your own Temp folder that are over 7 days old. **Undo cannot bring them back** |

**Undo everything** puts each setting back to what it was before, and removes the keys, the reminders and the app's own copy. Your notes file stays. If you opened the app with a key, its copy is still in use, so that one file stays in `%LOCALAPPDATA%\ShubhSetup`. It does nothing, and you can delete it.

## Light and private

- The settings are Windows' own, so nothing has to run for them.
- Windows' own Task Scheduler starts Gogo when a reminder is due. He closes again afterwards.
- Gogo and the island share one small process, and only while you have them open. Under Wine it used about 20 MB of memory, and no measurable processor time while he napped.
- The app never goes online. GitHub and Claude open in your browser, and only when you press their buttons.
- To bend and blur what is behind the glass, the app looks at that part of the screen. The picture stays in memory and is never saved or sent.

## Status

Version 1.6 passes its checks under Wine on Linux. **It has not run on a real Windows 11 laptop yet.** Still to check there: reminders arriving on time, the keys, the taskbar looks, the battery display and the music buttons.

## For developers

Plain Win32 in C and C++, with nothing to install and no libraries beyond Windows itself.

| File | What is in it |
|---|---|
| `src/engine.c` | The settings, their backups, temp cleanup and undo |
| `src/window.cpp`, `src/ui.cpp` | The setup window. The controls are real Windows controls |
| `src/remind.cpp` | Water, breaks and alarms, through Task Scheduler |
| `src/when.h` | Reads alarms typed as plain words |
| `src/gogo.cpp` | The dog |
| `src/island.cpp` | The island |
| `src/live.cpp` | The glass, and the process that Gogo and the island share |
| `art/gogo.py` | Gogo's pixels, drawn as text. `python3 art/gogo.py .` rebuilds every picture of him (needs Pillow) |
| `docs/index.html` | A page where you can play with him in a browser |

All settings live under `HKEY_CURRENT_USER`. Each original value is saved before its first change, and a second run never overwrites that backup. Temp cleanup never follows links to other folders and skips files in use.

```sh
sudo apt install mingw-w64 wine xvfb
./build.sh
xvfb-run -a tests/run.sh
```

The checks read 49 typed alarms, apply everything twice, undo it, and check that the old values are back and no files are left.

Made by Shubh Kashyap.
