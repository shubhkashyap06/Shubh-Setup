<p align="center"><img src="docs/gogo.gif" width="228" alt="Gogo, a pixel dog, smiles, walks, lifts a dumbbell and brings a water bowl"></p>

<h1 align="center">Shubh Setup</h1>

<p align="center">One click sets up your Windows 11 laptop for focused work.<br>Glass widgets show your day, and Gogo, a small pixel dog, looks after you.<br>The planner comes along to your phone and the web.</p>

<p align="center"><a href="https://github.com/shubhkashyap06/Shubh-Setup/raw/main/dist/ShubhSetup.exe"><img src="docs/download.png" width="320" alt="Download for Windows 11"></a> <a href="https://github.com/shubhkashyap06/Shubh-Setup/raw/main/dist/ShubhPlanner.apk"><img src="docs/download-phone.png" width="320" alt="Download for Android"></a></p>

<p align="center">Under 3 MB each. On the laptop: no installer, no administrator rights, nothing added to startup.</p>

![A violet desktop at 6 pm. Glass widgets show a clock, today's plan, water, habits and mood. Gogo holds a dumbbell under a bubble that says "Gym. It's 6:00 PM. Time to go."](docs/desktop-gym.jpg)

## Start

1. Press the blue button above, then open `ShubhSetup.exe`.
2. Give your dog a name, or keep Gogo.
3. Press **Set up my laptop**, then sign out and back in once.

That is all. To choose for yourself, press **Let me choose first**. To go back, open the app again and press **Undo everything**.

| | |
|---|---|
| ![A big Gogo, a field for his name and a blue button](docs/setup-1.png) | ![Water and break times, and alarms typed as plain words](docs/setup-2.png) |
| ![Switches for the planner and the widgets, and small pictures of all 18 widgets](docs/setup-3.png) | ![Fourteen switches, such as Calm taskbar and Dark mode](docs/setup-4.png) |

> **If Windows warns you:** the file is new and not code-signed, so Windows may say the publisher is unknown. Press **More info**, then **Run anyway**. If [Smart App Control](https://support.microsoft.com/en-us/topic/what-is-smart-app-control-285ea03d-fa88-4d56-882e-6698afdb7003) is switched on, it may block the file, and Windows has no way to allow just one app.

## Widgets

<p align="center"><img src="docs/widgets.gif" width="620" alt="Typing gym at 6 pm every weekday adds it to today's list. Then a plan is ticked, water is poured and a mood is picked"></p>

Press <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>W</kbd>. The widgets come up on top, and you can type a plan straight away. Click anywhere else and they stay on your desktop, behind your windows. Press the keys again to bring them back, and once more to close them.

There are 18: clock, day, new plan, today, next up, water, focus, habits, Gogo, mood, week, month, goals, workout, year, coming up, later and focus week. Ten are on to begin with. Choose yours in the app under **Planner**.

- **Drag** a widget to move it. It snaps into line.
- **Right-click** one to remove it, or to put them all back in place.
- The glass follows your wallpaper: dark on dark pictures, light on light ones.

![All 18 widgets on a light green desktop](docs/widgets-all.jpg)

Type a plan the way you would say it:

| You type | It becomes |
|---|---|
| `gym at 6 pm every weekday` | Gym, Monday to Friday at 6:00 PM |
| `project review tomorrow 10 am for 1 hour` | Tomorrow, 10:00 to 11:00 AM |
| `submit report on 8 january` | On that day, without a time |
| `read 10 pages every day` | A habit, with a streak |
| `drank 2 glasses of water` | Two glasses more today |
| `buy a mouse later` | On the Later list |

## Planner

![The planner on a laptop, on a phone, and the widgets on a phone's home screen](docs/planner.jpg)

One sentence plans your day: `gym at 6 pm every weekday, dentist on friday at 4`. Goals, habits, water, workouts, focus time and a journal are there too.

- **On the laptop**, <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>A</kbd> opens it as its own app. It never starts by itself, and when you close it nothing is left running.
- **On the phone**, it is an app with 18 widgets. See [below](#on-your-phone).
- **On the web**, you can host it yourself and install it from the browser. [Here is how](planner/README.md#put-it-on-the-web). It takes a few minutes.
- **The same plans everywhere:** sign in with Google on each device, with a free database of your own. Google Calendar goes both ways. [Here is how](planner/README.md#sync). It takes about 20 minutes, once.

Without signing in, everything works too, and each device keeps its own plans. On the laptop the planner, the widgets and Gogo share one file: `Shubh Planner.json` in your Documents folder. It stays when you undo everything.

Have you used the planner in a browser before? Open **Settings** there, press **Download a backup**, then press **Load a backup** in the app. Scripts can add plans as well: `ShubhSetup.exe /add call home at 8 pm`

## On your phone

<img src="docs/phone.jpg" width="430" align="right" alt="Two home screens with glass widgets: today's plan, water, focus, habits, mood, Gogo, a field for a new plan and what is next">

1. Open this page on your Android phone and press **Download for Android** at the top.
2. Open the file. Android asks once whether your browser may install apps. Allow it, then press **Install**.
3. In the planner, open **Settings**. Under **Widgets**, tap one to put it on your home screen.

You can also hold an empty place on your home screen, choose **Widgets**, then **Planner**.

- Tick plans and habits, add water, start focus time and pick your mood without opening the app.
- Plans with a time come as a notification, with **Done** and **In 10 min**.
- The glass follows your wallpaper, or you choose light or dark.
- Nothing runs in between. Android wakes the app for a reminder, and about every 15 minutes to sync if you are signed in.
- It needs Android 8 or later. On an iPhone, use the planner from the web. It has no widgets there.

<br clear="right">

## Gogo

| Smiles | Cries | Drinks | Rests | Trains | Naps |
|:-:|:-:|:-:|:-:|:-:|:-:|
| ![Gogo smiling](docs/smile.gif) | ![Gogo crying](docs/cry.gif) | ![Gogo with a water bowl](docs/water.gif) | ![Gogo lying down next to a cup](docs/break.gif) | ![Gogo with a dumbbell](docs/gym.gif) | ![Gogo asleep](docs/nap.gif) |
| when you do it | when you ignore him | with you | with chai | at 6 pm | most of the day |

| Click him for your apps | Ignore him and see |
|---|---|
| ![Gogo with nine round glass buttons around him: Planner, Widgets, VS Code, Terminal, Note, Remind, Focus, GitHub and Claude](docs/click-him.png) | ![Gogo crying under a bubble that says "Time for water. Please? Just one glass."](docs/ignore-him.png) |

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
| Your plans | On or off | On: Gogo comes when a planned time arrives |
| Your own alarms | Up to 8 | None |

Alarms are typed as plain words too:

| You type | He understands |
|---|---|
| `6 pm gym` | Gym, every day at 6:00 PM |
| `9 am standup weekdays` | Standup, Monday to Friday at 9:00 AM |
| `tomorrow 9 am exam` | Exam, tomorrow at 9:00 AM |
| `in 20 min tea` | Tea, once, 20 minutes from now |

- Every reminder has two buttons: done, or **In 10 min**. A glass you drink with Gogo also shows in the water widget.
- Water and break reminders leave you alone while you are away, in a full-screen program or in focus time.
- Alarms and plans always come, even over a full-screen program. If the laptop was asleep, they come when it wakes, unless they are over an hour late.
- The laptop has to be on and you have to be signed in. Gogo cannot wake it up.

## Keys

| Press | To open |
|---|---|
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>W</kbd> | Widgets |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>A</kbd> | Planner |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd> | Gogo. Press again to send him away |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>I</kbd> | The notch. Press again to close it |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>R</kbd> | Reminders |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>T</kbd> or <kbd>V</kbd> | Terminal or VS Code |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>D</kbd> | Downloads |
| <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>G</kbd> or <kbd>C</kbd> | GitHub or Claude |

## The notch

A black notch that grows out of the top of your screen. Closed, it shows the time and the battery, the song that is playing or your focus time. Point at it and it opens.

<p align="center"><img src="docs/notch.png" width="760" alt="The notch closed with a song, and open on its three pages: the day with Gogo, the song, and what was copied"></p>

| Page | What is on it |
|---|---|
| Day | The time, your next plan, a 25-minute focus timer, a glass of water, the planner, and Gogo, who is happy when you drink |
| Song | Cover, title, time, the three buttons and the volume, for every player that Windows' own media keys work with |
| Copied | The last four texts you copied. Click one to copy it again |

- It says for a moment what is new: the next song, another volume, something copied, the charger, the end of focus time.
- **Scroll** over it to change the volume.
- Over a maximised window it is only a thin line, so that it does not cover your browser tabs. During focus time the line fills up. Full-screen games and videos hide it.
- **Right-click** it to change that, or to have the glass pill of the earlier versions back.
- What you copied stays in memory and is gone when you close the notch. Texts that a password manager marks as secret are left out.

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
| App keys, Notch, Gogo on a key, Planner, Widgets | The keys above |
| Icons on the left, No taskbar clock | Off unless you switch them on |
| Clear old temp files | Deletes files in your own Temp folder that are over 7 days old. **Undo cannot bring them back** |

**Undo everything** puts each setting back to what it was before, and removes the keys, the reminders and the app's own copy. Your notes and your plans stay. If you opened the app with a key, its copy is still in use, so that one file stays in `%LOCALAPPDATA%\ShubhSetup`. It does nothing, and you can delete it.

## Light and private

- The settings are Windows' own, so nothing has to run for them.
- Windows' own Task Scheduler starts Gogo when a reminder is due. He closes again afterwards.
- Gogo, the notch and the widgets share one small process, and only while you have them open. The closed notch asks every two seconds which song is playing. Under Wine the notch used about 48 MB of memory and no measurable processor time while closed, and ten widgets about 35 MB.
- Widgets are only drawn again when something on them changes. Behind your windows that is once a minute, for the clock.
- The planner window uses the web engine that comes with Windows, so it needs a few hundred MB while it is open, like a browser tab. Minimized it sleeps, and closed it uses nothing.
- Without signing in, the app never goes online. Signed in, it talks to your own database and nobody else: while the planner or the widgets are open, and for a moment before a reminder. The keys to your account are locked with your Windows account.
- GitHub and Claude open in your browser, and only when you press their buttons.
- To bend and blur what is behind the glass, the app looks at that part of the screen or at your wallpaper. The picture stays in memory and is never saved or sent.

## Status

Version 2.2 passes its checks under Wine on Linux. The notch reads songs from a part of Windows that Wine does not have, so that was only tested with a made-up player. The phone app ran on emulated phones with Android 11 and 15. The sync was tested with Supabase's own sign-in and database servers on one computer, and with a stand-in for Google.

**Nothing of it has run on a real Windows 11 laptop, a real phone or with the real Google yet.** Still to check on a laptop: the keys, reminders arriving on time, how the widgets behave with Show desktop, the planner window, the taskbar looks, the battery display and the music buttons.

## For developers

The laptop app is plain Win32 in C and C++, with no libraries beyond Windows itself. The phone app is plain Java without any library. The planner is plain JavaScript.

| File | What is in it |
|---|---|
| `src/engine.c` | The settings, their backups, temp cleanup and undo |
| `src/window.cpp`, `src/ui.cpp` | The setup window. The controls are real Windows controls |
| `src/widgets.cpp` | The 18 widgets and how they sit on the desktop |
| `src/plan.cpp`, `src/say.h` | The plan file, what it means, and the reader for typed plans |
| `src/planner.cpp`, `src/webview.h` | The planner window, on the web engine of Windows (Microsoft Edge WebView2). The planner is packed inside the program |
| `src/sync.cpp` | Signing in and syncing |
| `src/remind.cpp`, `src/when.h` | Water, breaks, plans and alarms, through Task Scheduler |
| `src/gogo.cpp` | The dog |
| `src/notch.cpp`, `src/island.cpp` | The notch, and its other shape, the glass pill |
| `src/media.cpp` | The song that is playing, and the volume |
| `src/live.cpp`, `src/draw.cpp` | The glass, smooth shapes and type, and the process they all share |
| `art/gogo.py` | Gogo's pixels, drawn as text. `python3 art/gogo.py .` rebuilds every picture of him (needs Pillow) |
| `art/` | The icons, the small fonts inside the programs and the pictures on this page |
| `planner/` | The planner itself, its database and its calendar function. It has [its own README](planner/README.md) |
| `android/` | The phone app. It takes the planner from `planner/` |
| `docs/index.html` | A page where you can play with him in a browser |

All settings live under `HKEY_CURRENT_USER`. Each original value is saved before its first change, and a second run never overwrites that backup. Temp cleanup never follows links to other folders and skips files in use. The plan file is replaced in one step, so a crash cannot leave half a file, and once a day the version before the first change is kept aside.

```sh
sudo apt install mingw-w64 nodejs wine xvfb
./build.sh
xvfb-run -a tests/run.sh
tests/sync.sh                              # with planner/serve.mjs running
cd android && gradle assembleDebug         # needs the Android SDK
```

The checks read 49 typed alarms and 51 typed plans, work with a plan file, apply everything twice, undo it, and check that the old values are back and no files are left. The sync checks let the laptop, the phone and the web change things at random and at the same time, and look whether all of them end up the same.

The type is [Inter](https://github.com/rsms/inter) (SIL Open Font License) and the icons are [Phosphor](https://phosphoricons.com) (MIT). Both licences are in `src/fonts`. What the planner uses is listed in [its README](planner/README.md#for-developers).

Made by Shubh Kashyap.
