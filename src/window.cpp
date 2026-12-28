// The setup window: four steps, each on its own page, and a big button that does it all.
// Before the first setup the switches are a plan. Afterwards each one works right away.
#include "live.h"
#include "engine.h"
#include "remind.h"
#include "plan.h"
#include "widgets.h"
#include "ui.h"
#include "draw.h"
#include <commctrl.h>
#include <dwmapi.h>
enum { P_DOG, P_REMIND, P_PLAN, P_LAPTOP, P_DONE };
enum { ALWAYS, BEFORE, AFTER };
enum { TAB = 100, NAME = 110, MOOD, SETUP = 120, CALL, STEP, CLEAN, STARTUP, UNDO, CALL2, CLOSE, WATER_ = 200, BREAK_ = 210, WORDS = 220, ADD, REPEAT = 230, REMOVE = 240, TRYIT = 250, EXAMPLE, CARD = 300, BACK = 400, NEXT, SETUP2, OPEN, SHOW, RING, WIDGET = 450,
  T_HI = 500, T_ABOUT, T_HEAR, T_NOTE, T_DONE, T_RESULT, T_TRY, T_PLAN };
static const int W = 700, H = 640;
static const int WATERS[] = {0, 30, 45, 60, 120}, BREAKS[] = {0, 25, 50, 90};
static const wchar_t *WATER_T[] = {L"Off", L"30 min", L"45 min", L"1 hour", L"2 hours"}, *BREAK_T[] = {L"Off", L"25 min", L"50 min", L"90 min"}, *REPEAT_T[] = {L"Every day", L"Mon to Fri", L"Once"};
static const wchar_t *EXAMPLE_T[] = {L"6 pm gym", L"10:30 pm sleep", L"in 20 min tea"};
static const struct { const wchar_t *t; int pose; } MOODS[] = {{L"Smile", HAPPY}, {L"Cry", CRY}, {L"Water", DRINK}, {L"Break", REST}, {L"Gym", GYM}, {L"Sleep", NAP}};
static const struct { int g; const wchar_t *t, *sign; DWORD colour; } CARDS[] = {
  {G_TASKBAR, L"Calm taskbar. Smaller icons, no badges", IC_APP_WINDOW, 0xff2f7cf6}, {G_HIDE, L"Hide the taskbar. Slides up when you point at it", IB_ARROW_LINE_DOWN, 0xff6d6d75},
  {G_COLOR, L"Wallpaper colours. Taskbar and Start match it", IC_PALETTE, 0xfff0467f}, {G_DARK, L"Dark mode. For Windows and your apps", IC_MOON_STARS, 0xff5b58e6},
  {G_SPEED, L"Faster menus. No see-through effects", IC_LIGHTNING, 0xfff59a0c}, {G_QUIET, L"No tips or ads. Stops Windows' suggestions", IC_EYE_SLASH, 0xffeb4b3f},
  {G_DEV, L"Developer files. Shows .py, .env and hidden files", IC_FILE_CODE, 0xff17a589}, {G_CLIP, L"Clipboard history. Win + V shows what you copied", IC_CLIPBOARD_TEXT, 0xffd98f00},
  {G_KEYS, L"App keys. Ctrl + Alt + T, V, G, C or D", IC_KEYBOARD, 0xff6d6d75}, {G_ISLAND, L"Glass island. Ctrl + Alt + I", IC_SPARKLE, 0xff9a4de0},
  {G_DOG, L"%ls on a key. Ctrl + Alt + P, reminders on R", IC_PAW_PRINT, 0xffcf7a35}, {G_LEFT, L"Icons on the left. If you prefer them there", IB_ALIGN_LEFT, 0xff2f7cf6},
  {G_CLOCK, L"No taskbar clock. The island has one", IC_CLOCK_COUNTDOWN, 0xff2bab4f}, {G_TEMP, L"Clear old temp files. Over 7 days old, no undo", IC_BROOM, 0xff17a589}, // the last one of its page, because it goes after the first setup
  {G_PLAN, L"Planner. Ctrl + Alt + A", IC_CALENDAR_CHECK, 0xffeb4b3f}, {G_WIDGETS, L"Widgets. Ctrl + Alt + W", IC_SQUARES_FOUR, 0xff2f7cf6}, {-1, L"Reminders. For plans", IC_BELL, 0xfff59a0c}};
static const int LAPTOP = 14; // how many of them are on the laptop page
static struct { HWND h; int id, page, when, kind, ends, card; } C[160]; static int cn = 0;
static HWND win; static HFONT small_, body, head, title; static HBRUSH bg, field; static float k = 1; static int page = 0, act = -1, shown = -1; static bool set = false, keys = false; static DWORD actEnd = 0, born = 0;
static int S(float v) { return (int)(v * k + .5f); }
static HWND get(int id) { return GetDlgItem(win, id); }
static HWND add(int pg, int when, const wchar_t *cls, const wchar_t *t, DWORD st, float x, float y, float w, float h, int id, HFONT f, int kind) { // kind: for text its colour, for the rest how it is drawn
  HWND c = CreateWindowExW(0, cls, t, WS_CHILD | st, S(x), S(y), S(w), S(h), win, (HMENU)(INT_PTR)id, 0, 0); SendMessageW(c, WM_SETFONT, (WPARAM)f, 0); C[cn++] = {c, id, pg, when, kind, 0, -1}; return c;
}
static void label(int pg, int when, const wchar_t *t, float x, float y, float w, float h, HFONT f, int colour, int id = -1, DWORD st = 0) { add(pg, when, L"STATIC", t, st | SS_NOPREFIX, x, y, w, h, id, f, colour); }
static void button(int pg, int when, const wchar_t *t, float x, float y, float w, float h, int id, int kind, DWORD st = BS_PUSHBUTTON) { add(pg, when, L"BUTTON", t, st | WS_TABSTOP, x, y, w, h, id, body, kind); }
static void chips(int pg, const wchar_t **t, int n, float x, float y, float w, float h, int id) { for (int i = 0; i < n; i++) { button(pg, ALWAYS, t[i], x + i * w, y, w, h, id + i, K_CHIP, BS_AUTORADIOBUTTON | (i ? 0 : WS_GROUP)); C[cn - 1].ends = (i ? 0 : END_LEFT) | (i == n - 1 ? END_RIGHT : 0); } }
static void card(int pg, int i, float x, float y, float w, float h, int id, int ends) { button(pg, ALWAYS, CARDS[i].t, x, y, w, h, id, K_CARD, BS_AUTOCHECKBOX); C[cn - 1].ends = ends; C[cn - 1].card = i; }
static void check(int id, bool on) { SendMessageW(get(id), BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0); }
static bool checked(int id) { return SendMessageW(get(id), BM_GETCHECK, 0, 0) == BST_CHECKED; }
static void put(int id, const wchar_t *t) { wchar_t o[300]; HWND h = get(id); GetWindowTextW(h, o, 300); if (!wcscmp(o, t)) return; SetWindowTextW(h, t); RECT r; GetWindowRect(h, &r); MapWindowPoints(0, win, (POINT *)&r, 2); InvalidateRect(win, &r, TRUE); }
static void play(int pose, int ms = 3500) { act = pose; actEnd = GetTickCount() + ms; }

static void words() { // every text that holds his name
  wchar_t n[NAME_ROOM], t[200]; GetWindowTextW(get(NAME), n, NAME_ROOM); if (!*n) name_get(n);
  swprintf(t, 200, L"Hi, I'm %ls!", n); put(T_HI, t);
  put(T_ABOUT, set ? L"Your setup is on. Ctrl + Alt + P calls me, A opens your planner, W shows your widgets, I the glass island, and R sets a reminder."
                   : L"I live on your desktop. I remind you to drink water, take breaks and do what you planned, and I open your apps.");
  swprintf(t, 200, L"Show %ls and the island", n); put(CALL, t); put(CALL2, t);
  for (auto &c : CARDS) if (c.g == (int)G_DOG) { swprintf(t, 200, c.t, n); put(CARD + G_DOG, t); }
  if (page == P_PLAN) { wchar_t p[80]; if (planner_ready(p)) swprintf(t, 200, L"Found it: %ls. It opens as its own app, never at startup.", p); else wcscpy(t, L"It opens as its own app, never at startup. It asks for your planner page once."); put(T_PLAN, t); }
  put(T_NOTE, set ? L"Flip a switch to change it right away. Some show after you sign out and back in." : L"Everything switched on here happens when you press Set up my laptop.");
}
static bool has_alarms() { Alarm a; for (int i = 0; i < ALARMS; i++) if (remind_alarm(i, a)) return true; return false; }
static void place() { // shows what belongs on this page
  Alarm a; bool any = has_alarms();
  for (int i = 0; i < cn; i++) {
    bool v = (C[i].page < 0 ? page != P_DONE : C[i].page == page) && (C[i].when == ALWAYS || (C[i].when == AFTER) == set); int id = C[i].id;
    if (id >= REMOVE && id < REMOVE + ALARMS) v = v && remind_alarm(id - REMOVE, a);
    if ((id >= EXAMPLE && id < EXAMPLE + 3) || id == T_TRY) v = v && !any;
    if (id == CARD + G_TEMP) v = v && !set;
    ShowWindow(C[i].h, v ? SW_SHOW : SW_HIDE);
  }
  for (int i = 0; i < 4; i++) check(TAB + i, i == page);
  InvalidateRect(win, 0, TRUE);
}
static void refused() { MessageBoxW(win, L"Windows did not let me save this reminder.\n\nIs this a work or school laptop? Its rules may not allow it.", APP, MB_ICONWARNING); }
static void commit() { // the times shown count as chosen as soon as you move on
  bool ok = true; SetCursor(LoadCursor(0, IDC_WAIT));
  if (remind_every(WATER) < 0) for (int i = 0; i < 5; i++) if (checked(WATER_ + i)) ok &= remind_set(WATER, WATERS[i]) != 0;
  if (remind_every(BREAK) < 0) for (int i = 0; i < 4; i++) if (checked(BREAK_ + i)) ok &= remind_set(BREAK, BREAKS[i]) != 0;
  SetCursor(LoadCursor(0, IDC_ARROW)); if (!ok) refused();
}
static void save_name() { wchar_t n[NAME_ROOM]; GetWindowTextW(get(NAME), n, NAME_ROOM); name_set(n); }
static void turn(int p) {
  if (page == P_DOG) save_name();
  if (page == P_REMIND && p != page) commit();
  page = p; act = -1; born = GetTickCount(); words(); place(); if (p == P_REMIND) SetFocus(get(WORDS));
}
static void load() {
  set = state() != 0; unsigned on = set ? state() : USUAL; int w = remind_every(WATER), b = remind_every(BREAK); if (w < 0) w = set ? 0 : 60; if (b < 0) b = set ? 0 : 50;
  for (auto &c : CARDS) if (c.g >= 0) check(CARD + c.g, on >> c.g & 1);
  for (int i = 0; i < 5; i++) check(WATER_ + i, WATERS[i] == w);
  for (int i = 0; i < 4; i++) check(BREAK_ + i, BREAKS[i] == b);
  check(RING, remind_plan_on()); for (int i = 0; i < WG_COUNT; i++) check(WIDGET + i, widget_on(i));
}
static wchar_t usual() { return checked(REPEAT + 1) ? 'W' : checked(REPEAT + 2) ? 'O' : 'D'; }
static void hear() { // says back what it understood
  wchar_t t[80], o[160]; GetWindowTextW(get(WORDS), t, 80); Alarm a; SYSTEMTIME n; GetLocalTime(&n);
  if (!*t) put(T_HEAR, L""); else if (read_alarm(t, n, usual(), a)) { remind_words(a, o, 160); put(T_HEAR, o); } else put(T_HEAR, L"Add a time, like 6 pm");
}
static void add_alarm() {
  wchar_t t[80]; GetWindowTextW(get(WORDS), t, 80); if (!*t) { put(T_HEAR, L"Type one first, like 6 pm gym"); SetFocus(get(WORDS)); return; }
  commit(); int r = remind_add(t, usual()); SetFocus(get(WORDS));
  if (r == 1) { put(T_HEAR, L"Add a time, like 6 pm"); return; }
  if (r == 2) { put(T_HEAR, L"8 alarms is the most I can remember"); return; }
  if (r == 3) { refused(); return; }
  wchar_t l[80]; lstrcpynW(l, t, 80); CharLowerW(l); play(wcsstr(l, L"gym") || wcsstr(l, L"workout") || wcsstr(l, L"run") ? GYM : BELL); SetWindowTextW(get(WORDS), L""); put(T_HEAR, L"Got it!"); place();
}
static void run_self(const wchar_t *arg) { wchar_t me[MAX_PATH]; if (GetModuleFileNameW(0, me, MAX_PATH)) ShellExecuteW(win, 0, me, arg, 0, SW_SHOWNORMAL); }
static void setup() {
  unsigned plan = 0; for (auto &c : CARDS) if (c.g >= 0 && checked(CARD + c.g)) plan |= BIT(c.g);
  save_name(); commit(); SetCursor(LoadCursor(0, IDC_WAIT)); ULONGLONG f = plan & BIT(G_TEMP) ? clean() : 0; int bad = apply(plan & ~BIT(G_TEMP)); SetCursor(LoadCursor(0, IDC_ARROW));
  wchar_t t[300], m[80] = L""; if (f >= 100000) swprintf(m, 80, L"\n\nI also cleared %.1f MB of old temp files.", f / 1048576.0);
  if (bad) swprintf(t, 300, L"Windows blocked %d of the changes. The rest worked.\n\nSign out and back in once to see everything.%ls", bad, m);
  else swprintf(t, 300, L"Sign out and back in once to see everything.%ls", m);
  load(); page = P_DONE; act = -1; born = GetTickCount(); words(); put(T_DONE, bad ? L"Almost everything is set" : L"All done!"); put(T_RESULT, t); place(); SetFocus(get(CALL2));
}
static void flip(int g) {
  if (!set) return; // still only a plan
  bool on = checked(CARD + g); SetCursor(LoadCursor(0, IDC_WAIT)); int bad = on ? apply(BIT(g)) : undo(BIT(g)); SetCursor(LoadCursor(0, IDC_ARROW));
  if (bad) MessageBoxW(win, L"Windows blocked this change.", APP, MB_ICONWARNING);
  bool was = set; load(); if (set != was) { set = was; } // stay on this page even when everything is off now
}
static int pose() {
  DWORD t = GetTickCount(); if (act >= 0 && (int)(actEnd - t) > 0) return gogo_frame(act, t);
  act = -1; if (page == P_DONE || t - born < 2600) return gogo_frame(HAPPY, t);
  DWORD m = t % 5200; return gogo_frame(m < 130 || (m > 2600 && m < 2730) ? BLINK : page == P_DOG && m > 3600 ? HAPPY : SIT, t);
}
static RECT dog_box() { bool big = page == P_DOG || page == P_DONE; float x = big ? 40 : 590, y = big ? 78 : 74, w = big ? 220 : 70; return {S(x), S(y), S(x + w), S(y + w)}; }
static void paint(HDC d) {
  RECT b = dog_box(); if (page != P_LAPTOP) { shown = pose(); ui_dog(d, b, k, shown); }
  auto border = [&](int id) { RECT r; GetWindowRect(get(id), &r); MapWindowPoints(0, win, (POINT *)&r, 2); InflateRect(&r, S(14), S(12)); ui_panel(d, r, k, GetFocus() == get(id)); };
  if (page == P_DOG) border(NAME);
  if (page == P_REMIND) {
    border(WORDS); Alarm a; for (int i = 0; i < ALARMS; i++) if (remind_alarm(i, a)) { float x = 40 + i % 2 * 316, y = 396 + i / 2 * 45; RECT r = {S(x), S(y), S(x + 304), S(y + 39)}; wchar_t t[24]; remind_clock(a.time, t, 24); ui_alarm(d, r, k, t, a.text, a.when == 'D' ? L"Every day" : a.when == 'W' ? L"Mon to Fri" : L"Once"); }
  }
}
static void build() {
  static const wchar_t *TABS[] = {L"Your dog", L"Reminders", L"Planner", L"Your laptop"}; chips(-1, TABS, 4, 40, 18, 155, 38, TAB);
  // 1. the dog
  label(P_DOG, ALWAYS, L"", 288, 84, 372, 42, title, 0, T_HI); label(P_DOG, ALWAYS, L"", 289, 134, 371, 72, body, 1, T_ABOUT);
  label(P_DOG, ALWAYS, L"Give me a name", 289, 220, 200, 20, small_, 1); wchar_t n[NAME_ROOM]; name_get(n);
  add(P_DOG, ALWAYS, L"EDIT", n, WS_TABSTOP | WS_GROUP | ES_AUTOHSCROLL, 303, 256, 210, 22, NAME, head, 0); SendMessageW(get(NAME), EM_LIMITTEXT, 16, 0);
  for (int i = 0; i < 6; i++) button(P_DOG, ALWAYS, MOODS[i].t, 40 + i * 104.4f, 322, 98, 38, MOOD + i, K_PLAIN);
  label(P_DOG, ALWAYS, L"Tap one to see how I feel", 40, 368, 620, 20, small_, 1, -1, SS_CENTER);
  button(P_DOG, BEFORE, L"Set up my laptop", 40, 406, 620, 62, SETUP, K_MAIN); button(P_DOG, AFTER, L"", 40, 406, 620, 62, CALL, K_MAIN);
  label(P_DOG, BEFORE, L"Does everything with the recommended choices. You can undo it all later.", 40, 480, 620, 22, small_, 1, -1, SS_CENTER);
  button(P_DOG, BEFORE, L"Let me choose first", 235, 516, 230, 44, STEP, K_PLAIN);
  button(P_DOG, AFTER, L"Clean temp files", 40, 480, 200, 44, CLEAN, K_PLAIN); button(P_DOG, AFTER, L"Startup apps", 250, 480, 200, 44, STARTUP, K_PLAIN); button(P_DOG, AFTER, L"Undo everything", 460, 480, 200, 44, UNDO, K_PLAIN);
  // 2. reminders
  label(P_REMIND, ALWAYS, L"When should I remind you?", 40, 78, 480, 34, head, 0); label(P_REMIND, ALWAYS, L"I turn up on time, then leave. Nothing keeps running in between.", 40, 112, 520, 22, small_, 1);
  label(P_REMIND, ALWAYS, L"Drink water", 40, 172, 120, 24, body, 0); chips(P_REMIND, WATER_T, 5, 160, 164, 100, 38, WATER_);
  label(P_REMIND, ALWAYS, L"Take a break", 40, 220, 120, 24, body, 0); chips(P_REMIND, BREAK_T, 4, 160, 212, 125, 38, BREAK_);
  label(P_REMIND, ALWAYS, L"Your own alarms. Type one the way you would say it:", 40, 265, 620, 22, small_, 1);
  add(P_REMIND, ALWAYS, L"EDIT", L"", WS_TABSTOP | WS_GROUP | ES_AUTOHSCROLL, 54, 303, 466, 22, WORDS, head, 0); SendMessageW(get(WORDS), EM_LIMITTEXT, 70, 0); SendMessageW(get(WORDS), EM_SETCUEBANNER, TRUE, (LPARAM)L"6 pm gym");
  button(P_REMIND, ALWAYS, L"Add", 546, 291, 114, 46, ADD, K_STRONG); chips(P_REMIND, REPEAT_T, 3, 40, 348, 104, 36, REPEAT); check(REPEAT, true);
  label(P_REMIND, ALWAYS, L"", 368, 356, 292, 22, body, 2, T_HEAR, SS_ENDELLIPSIS | WS_GROUP);
  for (int i = 0; i < ALARMS; i++) button(P_REMIND, ALWAYS, L"Remove this alarm", 40 + i % 2 * 316 + 271.f, 396 + i / 2 * 45 + 5.5f, 28, 28, REMOVE + i, K_CROSS);
  label(P_REMIND, ALWAYS, L"No alarms yet. Tap one to try:", 40, 406, 220, 22, small_, 1, T_TRY); for (int i = 0; i < 3; i++) button(P_REMIND, ALWAYS, EXAMPLE_T[i], 250 + i * 138.f, 398, 134, 38, EXAMPLE + i, K_PLAIN);
  button(P_REMIND, ALWAYS, L"Show me how it looks", 40, 584, 200, 42, TRYIT, K_PLAIN);
  // 3. the planner and the widgets
  label(P_PLAN, ALWAYS, L"Plan your day", 40, 78, 480, 34, head, 0); label(P_PLAN, ALWAYS, L"", 40, 112, 530, 22, small_, 1, T_PLAN);
  for (int i = LAPTOP; i < LAPTOP + 3; i++) card(P_PLAN, i, 40 + (i - LAPTOP) * 210.f, 154, 200, 58, CARDS[i].g < 0 ? RING : CARD + CARDS[i].g, END_TOP | END_BOTTOM);
  label(P_PLAN, ALWAYS, L"Pick your widgets. They sit on your desktop, behind your windows.", 40, 226, 620, 20, small_, 1);
  for (int i = 0; i < WG_COUNT; i++) button(P_PLAN, ALWAYS, widget_name(i), 37 + i % 6 * 105.f, 252 + i / 6 * 107.f, 101, 103, WIDGET + i, K_WIDGET, BS_AUTOCHECKBOX);
  button(P_PLAN, BEFORE, L"Back", 40, 584, 90, 42, BACK + 20, K_PLAIN); button(P_PLAN, BEFORE, L"Open planner", 170, 584, 170, 42, OPEN, K_PLAIN); button(P_PLAN, BEFORE, L"Show my widgets", 348, 584, 170, 42, SHOW, K_PLAIN); button(P_PLAN, BEFORE, L"Next", 550, 584, 110, 42, NEXT + 10, K_STRONG);
  button(P_PLAN, AFTER, L"Open my planner", 40, 582, 304, 46, OPEN, K_STRONG); button(P_PLAN, AFTER, L"Show my widgets", 356, 582, 304, 46, SHOW, K_STRONG);
  // 4. the laptop
  label(P_LAPTOP, ALWAYS, L"What should change on your laptop?", 40, 78, 620, 34, head, 0); label(P_LAPTOP, ALWAYS, L"", 40, 112, 620, 22, small_, 1, T_NOTE);
  for (int i = 0; i < LAPTOP; i++) card(P_LAPTOP, i, 40 + i % 2 * 316.f, 150 + i / 2 * 58.f, 304, 58, CARD + CARDS[i].g, (i < 2 ? END_TOP : 0) | (i >= LAPTOP - 2 ? END_BOTTOM : 0));
  button(P_REMIND, BEFORE, L"Back", 432, 584, 110, 42, BACK, K_PLAIN); button(P_REMIND, BEFORE, L"Next", 550, 584, 110, 42, NEXT, K_STRONG);
  button(P_LAPTOP, BEFORE, L"Back", 40, 584, 110, 42, BACK + 10, K_PLAIN); button(P_LAPTOP, BEFORE, L"Set up my laptop", 440, 582, 220, 46, SETUP2, K_STRONG);
  // done
  label(P_DONE, ALWAYS, L"", 288, 118, 372, 42, title, 0, T_DONE); label(P_DONE, ALWAYS, L"", 289, 170, 371, 110, body, 1, T_RESULT);
  button(P_DONE, ALWAYS, L"", 40, 350, 620, 62, CALL2, K_MAIN); button(P_DONE, ALWAYS, L"Open my planner", 40, 424, 200, 44, OPEN, K_PLAIN); button(P_DONE, ALWAYS, L"Show my widgets", 250, 424, 200, 44, SHOW, K_PLAIN); button(P_DONE, ALWAYS, L"Close", 460, 424, 200, 44, CLOSE, K_PLAIN);
  label(P_DONE, ALWAYS, L"Hold Ctrl + Alt and press P to call me, A for your planner, W for your widgets,\nI for the island, R for a reminder.", 40, 490, 620, 44, small_, 1, -1, SS_CENTER);
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  if (m == plan_message()) { if (plan_load() || page == P_PLAN) for (int i = 0; i < WG_COUNT; i++) InvalidateRect(get(WIDGET + i), 0, FALSE); return 0; }
  switch (m) {
  case WM_CREATE: win = w; { BOOL dark = TRUE; DwmSetWindowAttribute(w, 20, &dark, sizeof dark); } build(); load(); words(); born = GetTickCount(); SetTimer(w, 1, 65, 0); return 0;
  case WM_APP: turn((int)a); return 0; // another start of the app asks for a page
  case WM_TIMER: if (page != P_LAPTOP && !IsIconic(w) && pose() != shown) { RECT r = dog_box(); InvalidateRect(w, &r, FALSE); } return 0;
  case WM_ERASEBKGND: { RECT r; GetClientRect(w, &r); RECT q = dog_box(); if (page != P_LAPTOP) ExcludeClipRect((HDC)a, q.left, q.top, q.right, q.bottom); FillRect((HDC)a, &r, bg); SelectClipRgn((HDC)a, 0); return 1; }
  case WM_PAINT: { PAINTSTRUCT p; paint(BeginPaint(w, &p)); EndPaint(w, &p); return 0; }
  case WM_CTLCOLORSTATIC: { static const COLORREF col[] = {RGB(255, 255, 255), RGB(UI_DIM >> 16, UI_DIM >> 8 & 255, UI_DIM & 255), RGB(UI_BLUE >> 16, UI_BLUE >> 8 & 255, UI_BLUE & 255)}; int i = 0; for (int j = 0; j < cn; j++) if (C[j].h == (HWND)b) i = C[j].kind; SetBkColor((HDC)a, RGB(UI_BACK >> 16, UI_BACK >> 8 & 255, UI_BACK & 255)); SetTextColor((HDC)a, col[i]); return (LRESULT)bg; }
  case WM_CTLCOLOREDIT: SetBkColor((HDC)a, RGB(UI_CARD >> 16, UI_CARD >> 8 & 255, UI_CARD & 255)); SetTextColor((HDC)a, RGB(255, 255, 255)); return (LRESULT)field;
  case WM_NOTIFY: {
    NMCUSTOMDRAW *n = (NMCUSTOMDRAW *)b; if (n->hdr.code != (UINT)NM_CUSTOMDRAW) break;
    if (n->dwDrawStage != CDDS_PREPAINT && n->dwDrawStage != CDDS_PREERASE) return CDRF_DODEFAULT;
    wchar_t t[120]; RECT r; GetWindowTextW(n->hdr.hwndFrom, t, 120); GetClientRect(n->hdr.hwndFrom, &r); int kind = K_PLAIN, ends = 0, at_ = -1; for (int j = 0; j < cn; j++) if (C[j].h == n->hdr.hwndFrom) { kind = C[j].kind; ends = C[j].ends; at_ = C[j].card; }
    if (set && at_ == LAPTOP - 3) ends |= END_BOTTOM; // the last card of its column goes after the first setup
    bool on = SendMessageW(n->hdr.hwndFrom, BM_GETCHECK, 0, 0) == BST_CHECKED; ui_draw(n->hdc, r, t, kind, keys ? n->uItemState : n->uItemState & ~CDIS_FOCUS, on, k, ends, at_ < 0 ? nullptr : CARDS[at_].sign, at_ < 0 ? 0 : CARDS[at_].colour);
    if (kind == K_WIDGET) { DWORD v = n->uItemState & (CDIS_HOT | CDIS_SELECTED) ? UI_CARD : UI_BACK; RECT q = {r.left + S(8), r.top + S(9), r.right - S(8), r.top + S(79)}; widget_preview(n->hdc, q, (int)n->hdr.idFrom - WIDGET, RGB(v >> 16, v >> 8 & 255, v & 255), on ? 1 : .5f); if (on) ui_badge(n->hdc, r, k); }
    return CDRF_SKIPDEFAULT; }
  case WM_COMMAND: {
    int id = LOWORD(a), code = HIWORD(a); HWND f = GetFocus();
    if (id == IDOK) { if (f == get(WORDS)) add_alarm(); else if (f == get(NAME)) SetFocus(get(set ? CALL : SETUP)); return 0; } // Enter
    if (id == IDCANCEL) { SendMessageW(w, WM_CLOSE, 0, 0); return 0; }
    if (id == NAME || id == WORDS) {
      if (code == EN_CHANGE) { if (id == NAME) words(); else hear(); }
      if (code == EN_SETFOCUS || code == EN_KILLFOCUS) { RECT r; GetWindowRect(get(id), &r); MapWindowPoints(0, w, (POINT *)&r, 2); InflateRect(&r, S(16), S(14)); InvalidateRect(w, &r, FALSE); }
      return 0;
    }
    if (code != BN_CLICKED) return 0;
    if (id >= TAB && id < TAB + 4) { if (id - TAB != page) turn(id - TAB); }
    else if (id >= MOOD && id < MOOD + 6) play(MOODS[id - MOOD].pose, 4200);
    else if (id >= WATER_ && id < WATER_ + 5) { if (!remind_set(WATER, WATERS[id - WATER_])) refused(); else play(id == WATER_ ? CRY : DRINK, 2600); }
    else if (id >= BREAK_ && id < BREAK_ + 4) { if (!remind_set(BREAK, BREAKS[id - BREAK_])) refused(); else play(id == BREAK_ ? CRY : REST, 2600); }
    else if (id >= REPEAT && id < REPEAT + 3) hear();
    else if (id >= REMOVE && id < REMOVE + ALARMS) { remind_remove(id - REMOVE); tidy(); place(); SetFocus(get(WORDS)); }
    else if (id >= EXAMPLE && id < EXAMPLE + 3) { SetWindowTextW(get(WORDS), EXAMPLE_T[id - EXAMPLE]); SetFocus(get(WORDS)); SendMessageW(get(WORDS), EM_SETSEL, 200, 200); }
    else if (id >= CARD && id < CARD + G_COUNT) flip(id - CARD);
    else if (id >= WIDGET && id < WIDGET + WG_COUNT) { widget_set(id - WIDGET, checked(id)); live_widgets(); }
    else switch (id) {
    case ADD: add_alarm(); break;
    case STEP: turn(P_REMIND); break; case BACK + 10: turn(P_PLAN); break;
    case BACK: turn(P_DOG); break; case BACK + 20: turn(P_REMIND); break;
    case NEXT: turn(P_PLAN); break; case NEXT + 10: turn(P_LAPTOP); break;
    case OPEN: run_self(L"/planner"); break; case SHOW: run_self(L"/widgets"); break; case RING: remind_plan_set(checked(RING)); break;
    case SETUP: case SETUP2: setup(); break;
    case CALL: save_name(); // fall through
    case CALL2: run_self(L"/live"); if (id == CALL2) DestroyWindow(w); break;
    case CLOSE: SendMessageW(w, WM_CLOSE, 0, 0); break;
    case TRYIT: commit(); run_self(L"/remind 90"); break;
    case CLEAN: {
      if (MessageBoxW(w, L"Delete your temp files that are older than 7 days?\n\nFiles in use are skipped. Deleted files cannot be brought back.", APP, MB_YESNO | MB_ICONQUESTION) != IDYES) break;
      wchar_t t[80]; SetCursor(LoadCursor(0, IDC_WAIT)); swprintf(t, 80, L"Done. %.1f MB freed.", clean() / 1048576.0); play(HAPPY); MessageBoxW(w, t, APP, MB_ICONINFORMATION); break; }
    case STARTUP: ShellExecuteW(w, 0, L"ms-settings:startupapps", 0, 0, SW_SHOWNORMAL); break;
    case UNDO: {
      if (MessageBoxW(w, L"Put all your old settings back?\n\nThis also removes your reminders and alarms. Your plans stay in your Documents folder, in the file Shubh Planner.", APP, MB_YESNO | MB_ICONQUESTION) != IDYES) break;
      SetCursor(LoadCursor(0, IDC_WAIT)); int bad = undo(ALL); load(); wchar_t n[NAME_ROOM]; name_get(n); SetWindowTextW(get(NAME), n); turn(P_DOG); play(CRY, 5000);
      MessageBoxW(w, bad ? L"Windows kept some of the changes. Press Undo everything again after a restart." : L"Everything is back to how it was.\n\nSign out and back in once to see it.", APP, bad ? MB_ICONWARNING : MB_ICONINFORMATION); } }
    return 0; }
  case WM_CLOSE: if (page == P_DOG && (set || remind_any())) save_name(); DestroyWindow(w); return 0;
  case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
extern "C" int window(HINSTANCE h, int pg, int show) {
  if (HWND w = FindWindowW(L"ShubhSetupWindow", 0)) { if (pg) SendMessageTimeoutW(w, WM_APP, pg, 0, SMTO_ABORTIFHUNG, 1000, 0); if (IsIconic(w)) ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); return 0; }
  InitCommonControls(); inst = h; ui_start(); upgrade(); plan_load(); page = pg; HDC dc = GetDC(0); k = GetDeviceCaps(dc, LOGPIXELSY) / 96.f; ReleaseDC(0, dc);
  RECT area; SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0); k = min(k, (area.bottom - area.top - 60) / (float)H); // always fits the screen
  auto font = [](float z, const wchar_t *f) { return CreateFontW(-S(z), 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, CLEARTYPE_QUALITY, 0, f); }; small_ = font(13.5f, L"Shubh Text"); body = font(15, L"Shubh Text"); head = font(18, L"Shubh Semi"); title = font(31, L"Shubh Big");
  bg = CreateSolidBrush(RGB(UI_BACK >> 16, UI_BACK >> 8 & 255, UI_BACK & 255)); field = CreateSolidBrush(RGB(UI_CARD >> 16, UI_CARD >> 8 & 255, UI_CARD & 255));
  WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = h; c.lpszClassName = L"ShubhSetupWindow"; c.hbrBackground = bg; c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = LoadIconW(h, MAKEINTRESOURCEW(1)); RegisterClassW(&c);
  DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN; RECT r = {0, 0, S(W), S(H)}; AdjustWindowRect(&r, st, FALSE); int ww = r.right - r.left, wh = r.bottom - r.top;
  HWND w = CreateWindowW(c.lpszClassName, APP, st, (area.left + area.right - ww) / 2, max((int)area.top, (int)(area.top + area.bottom - wh) / 2), ww, wh, 0, 0, h, 0); if (!w) return 1;
  words(); place(); ShowWindow(w, show); SetFocus(pg == P_REMIND ? get(WORDS) : pg == P_PLAN ? get(WIDGET) : get(set ? CALL : SETUP)); SetForegroundWindow(w);
  MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) {
    if (m.message == WM_KEYDOWN && !keys && (m.wParam == VK_TAB || (m.wParam >= VK_LEFT && m.wParam <= VK_DOWN))) { keys = true; if (HWND f = GetFocus()) InvalidateRect(f, 0, FALSE); } else if (m.message == WM_LBUTTONDOWN) keys = false; // the frame around the button you are on only shows while you use the keyboard
    if (!IsDialogMessageW(w, &m)) { TranslateMessage(&m); DispatchMessageW(&m); } }
  return 0;
}
