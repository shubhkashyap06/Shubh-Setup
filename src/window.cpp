// The setup window: three steps, each on its own page, and a big button that does it all.
// Before the first setup the switches are a plan. Afterwards each one works right away.
#include "live.h"
#include "engine.h"
#include "remind.h"
#include "ui.h"
#include <commctrl.h>
#include <dwmapi.h>
enum { P_DOG, P_REMIND, P_LAPTOP, P_DONE };
enum { ALWAYS, BEFORE, AFTER };
enum { TAB = 100, NAME = 110, MOOD, SETUP = 120, CALL, STEP, CLEAN, STARTUP, UNDO, CALL2, CLOSE, WATER_ = 200, BREAK_ = 210, WORDS = 220, ADD, REPEAT = 230, REMOVE = 240, TRYIT = 250, EXAMPLE, CARD = 300, BACK = 400, NEXT, SETUP2,
  T_HI = 500, T_ABOUT, T_HEAR, T_NOTE, T_DONE, T_RESULT, T_TRY };
static const int W = 700, H = 640;
static const int WATERS[] = {0, 30, 45, 60, 120}, BREAKS[] = {0, 25, 50, 90};
static const wchar_t *WATER_T[] = {L"Off", L"30 min", L"45 min", L"1 hour", L"2 hours"}, *BREAK_T[] = {L"Off", L"25 min", L"50 min", L"90 min"}, *REPEAT_T[] = {L"Every day", L"Mon to Fri", L"Once"};
static const wchar_t *EXAMPLE_T[] = {L"6 pm gym", L"10:30 pm sleep", L"in 20 min tea"};
static const struct { const wchar_t *t; int pose; } MOODS[] = {{L"Smile", HAPPY}, {L"Cry", CRY}, {L"Water", DRINK}, {L"Break", REST}, {L"Gym", GYM}, {L"Sleep", NAP}};
static const struct { int g; const wchar_t *t; } CARDS[] = {
  {G_TASKBAR, L"Calm taskbar. Smaller icons, no badges or flashing"}, {G_HIDE, L"Hide the taskbar. Slides up when you point at it"},
  {G_COLOR, L"Wallpaper colours. Taskbar and Start match it"}, {G_DARK, L"Dark mode. For Windows and your apps"},
  {G_SPEED, L"Faster menus. No see-through effects"}, {G_QUIET, L"No tips or ads. Windows stops suggesting things"},
  {G_DEV, L"Developer files. Shows .py, .env and hidden files"}, {G_CLIP, L"Clipboard history. Win + V shows what you copied"},
  {G_KEYS, L"App keys. Ctrl + Alt + T, V, G, C or D"}, {G_ISLAND, L"Glass island. Ctrl + Alt + I"},
  {G_DOG, L"%ls on a key. Ctrl + Alt + P, reminders on R"}, {G_LEFT, L"Icons on the left. If you prefer them there"},
  {G_CLOCK, L"No taskbar clock. The island has one"}, {G_TEMP, L"Clear old temp files. Over 7 days old, no undo"}}; // last, because it goes after the first setup
static struct { HWND h; int id, page, when, kind; } C[110]; static int cn = 0;
static HWND win; static HFONT small_, body, head, title; static HBRUSH bg, field; static float k = 1; static int page = 0, act = -1, shown = -1; static bool set = false; static DWORD actEnd = 0, born = 0;
static int S(float v) { return (int)(v * k + .5f); }
static HWND get(int id) { return GetDlgItem(win, id); }
static HWND add(int pg, int when, const wchar_t *cls, const wchar_t *t, DWORD st, float x, float y, float w, float h, int id, HFONT f, int kind) { // kind: for text its colour, for the rest how it is drawn
  HWND c = CreateWindowExW(0, cls, t, WS_CHILD | st, S(x), S(y), S(w), S(h), win, (HMENU)(INT_PTR)id, 0, 0); SendMessageW(c, WM_SETFONT, (WPARAM)f, 0); C[cn++] = {c, id, pg, when, kind}; return c;
}
static void label(int pg, int when, const wchar_t *t, float x, float y, float w, float h, HFONT f, int colour, int id = -1, DWORD st = 0) { add(pg, when, L"STATIC", t, st | SS_NOPREFIX, x, y, w, h, id, f, colour); }
static void button(int pg, int when, const wchar_t *t, float x, float y, float w, float h, int id, int kind, DWORD st = BS_PUSHBUTTON) { add(pg, when, L"BUTTON", t, st | WS_TABSTOP, x, y, w, h, id, body, kind); }
static void chips(int pg, const wchar_t **t, int n, float x, float y, float w, int id) { for (int i = 0; i < n; i++) button(pg, ALWAYS, t[i], x + i * (w + 6), y, w, 36, id + i, UI_CHIP, BS_AUTORADIOBUTTON | (i ? 0 : WS_GROUP)); }
static void check(int id, bool on) { SendMessageW(get(id), BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0); }
static bool checked(int id) { return SendMessageW(get(id), BM_GETCHECK, 0, 0) == BST_CHECKED; }
static void put(int id, const wchar_t *t) { wchar_t o[300]; HWND h = get(id); GetWindowTextW(h, o, 300); if (!wcscmp(o, t)) return; SetWindowTextW(h, t); RECT r; GetWindowRect(h, &r); MapWindowPoints(0, win, (POINT *)&r, 2); InvalidateRect(win, &r, TRUE); }
static void play(int pose, int ms = 3500) { act = pose; actEnd = GetTickCount() + ms; }

static void words() { // every text that holds his name
  wchar_t n[NAME_ROOM], t[200]; GetWindowTextW(get(NAME), n, NAME_ROOM); if (!*n) name_get(n);
  swprintf(t, 200, L"Hi, I'm %ls!", n); put(T_HI, t);
  put(T_ABOUT, set ? L"Your setup is on. Ctrl + Alt + P calls me, Ctrl + Alt + I opens the glass island, and Ctrl + Alt + R sets a reminder."
                   : L"I live on your desktop. I remind you to drink water, take breaks and go to the gym, and I open your apps.");
  swprintf(t, 200, L"Show %ls and the island", n); put(CALL, t); put(CALL2, t);
  for (auto &c : CARDS) if (c.g == G_DOG) { swprintf(t, 200, c.t, n); put(CARD + G_DOG, t); }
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
  for (int i = 0; i < 3; i++) check(TAB + i, i == page);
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
  for (auto &c : CARDS) check(CARD + c.g, on >> c.g & 1);
  for (int i = 0; i < 5; i++) check(WATER_ + i, WATERS[i] == w);
  for (int i = 0; i < 4; i++) check(BREAK_ + i, BREAKS[i] == b);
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
  unsigned plan = 0; for (auto &c : CARDS) if (checked(CARD + c.g)) plan |= BIT(c.g);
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
static RECT dog_box(int &cell) { bool big = page != P_REMIND; cell = max(2, (int)((big ? 5.7f : 2.6f) * k + .5f)); int x = big ? S(150) - 19 * cell : S(604) - 19 * cell, y = big ? S(196) - 18 * cell : S(112) - 18 * cell; return {x, y, x + 38 * cell, y + 36 * cell}; }
static void paint(HDC d) {
  int c; RECT b = dog_box(c); if (page != P_LAPTOP) { shown = pose(); ui_dog(d, b.left, b.top, c, shown); }
  auto frame = [&](int id) { RECT r; GetWindowRect(get(id), &r); MapWindowPoints(0, win, (POINT *)&r, 2); InflateRect(&r, S(12), S(11)); ui_panel(d, r, k, GetFocus() == get(id)); };
  if (page == P_DOG) frame(NAME);
  if (page == P_REMIND) {
    frame(WORDS); Alarm a; Graphics g(d); g.SetTextRenderingHint(TextRenderingHintAntiAlias);
    for (int i = 0; i < ALARMS; i++) if (remind_alarm(i, a)) {
      float x = 40 + i % 2 * 314, y = 394 + i / 2 * 44; RECT r = {S(x), S(y), S(x + 306), S(y + 38)}; ui_panel(d, r, k, false); wchar_t t[24], w[24]; remind_clock(a.time, t, 24);
      wcscpy(w, a.when == 'D' ? L"every day" : a.when == 'W' ? L"Mon to Fri" : L"once"); float lw = text_width(w, 12.5f, 0) + 4; g.ResetTransform(); g.ScaleTransform(k, k);
      text(g, t, 14.5f, FontStyleBold, Color(255, 255, 214, 92), RectF(x + 12, y, 76, 37), StringAlignmentNear); StringFormat f(StringFormatFlagsNoWrap); f.SetTrimming(StringTrimmingEllipsisCharacter); f.SetLineAlignment(StringAlignmentCenter);
      FontFamily ff(L"Segoe UI"); Font fo(ff.IsAvailable() ? &ff : FontFamily::GenericSansSerif(), 14.5f, FontStyleBold, UnitPixel); SolidBrush white(Color(255, 255, 255, 255)); g.DrawString(a.text, -1, &fo, RectF(x + 86, y, 180 - lw, 37), &f, &white);
      text(g, w, 12.5f, 0, Color(255, 172, 181, 216), RectF(x + 270 - lw, y, lw, 37), StringAlignmentFar);
    }
  }
}
static void build() {
  static const wchar_t *TABS[] = {L"1   Your dog", L"2   Reminders", L"3   Your laptop"};
  for (int i = 0; i < 3; i++) add(-1, ALWAYS, L"BUTTON", TABS[i], WS_TABSTOP | BS_AUTORADIOBUTTON | (i ? 0 : WS_GROUP), 71 + i * 188.f, 18, 182, 40, TAB + i, body, UI_CHIP);
  // 1. the dog
  label(P_DOG, ALWAYS, L"", 296, 92, 376, 44, title, 0, T_HI); label(P_DOG, ALWAYS, L"", 298, 142, 366, 72, body, 1, T_ABOUT);
  label(P_DOG, ALWAYS, L"Give me a name", 298, 226, 200, 20, small_, 1); wchar_t n[NAME_ROOM]; name_get(n);
  add(P_DOG, ALWAYS, L"EDIT", n, WS_TABSTOP | WS_GROUP | ES_AUTOHSCROLL, 310, 263, 210, 22, NAME, head, 0); SendMessageW(get(NAME), EM_LIMITTEXT, 16, 0);
  for (int i = 0; i < 6; i++) button(P_DOG, ALWAYS, MOODS[i].t, 40 + i * 104.f, 326, 98, 36, MOOD + i, UI_PLAIN);
  label(P_DOG, ALWAYS, L"Tap one to see how I feel", 40, 368, 620, 20, small_, 1, -1, SS_CENTER);
  button(P_DOG, BEFORE, L"Set up my laptop", 40, 410, 620, 72, SETUP, UI_MAIN); button(P_DOG, AFTER, L"", 40, 410, 620, 72, CALL, UI_MAIN);
  label(P_DOG, BEFORE, L"Does everything with the recommended choices. You can undo it all later.", 40, 490, 620, 22, small_, 1, -1, SS_CENTER);
  button(P_DOG, BEFORE, L"Let me choose first", 235, 526, 230, 44, STEP, UI_PLAIN);
  button(P_DOG, AFTER, L"Clean temp files", 40, 498, 202, 44, CLEAN, UI_PLAIN); button(P_DOG, AFTER, L"Startup apps", 249, 498, 202, 44, STARTUP, UI_PLAIN); button(P_DOG, AFTER, L"Undo everything", 458, 498, 202, 44, UNDO, UI_PLAIN);
  // 2. reminders
  label(P_REMIND, ALWAYS, L"When should I remind you?", 40, 80, 480, 34, head, 0); label(P_REMIND, ALWAYS, L"I turn up on time, then leave. Nothing keeps running in between.", 40, 116, 470, 22, small_, 1);
  label(P_REMIND, ALWAYS, L"Drink water", 40, 173, 120, 24, body, 0); chips(P_REMIND, WATER_T, 5, 160, 164, 95, WATER_);
  label(P_REMIND, ALWAYS, L"Take a break", 40, 219, 120, 24, body, 0); chips(P_REMIND, BREAK_T, 4, 160, 210, 95, BREAK_);
  label(P_REMIND, ALWAYS, L"Your own alarms. Type one the way you would say it:", 40, 262, 620, 22, small_, 1);
  add(P_REMIND, ALWAYS, L"EDIT", L"", WS_TABSTOP | WS_GROUP | ES_AUTOHSCROLL, 52, 299, 470, 22, WORDS, head, 0); SendMessageW(get(WORDS), EM_LIMITTEXT, 70, 0); SendMessageW(get(WORDS), EM_SETCUEBANNER, TRUE, (LPARAM)L"6 pm gym");
  button(P_REMIND, ALWAYS, L"Add", 546, 287, 114, 46, ADD, UI_STRONG); chips(P_REMIND, REPEAT_T, 3, 40, 344, 100, REPEAT); check(REPEAT, true);
  label(P_REMIND, ALWAYS, L"", 366, 352, 296, 22, body, 2, T_HEAR, SS_ENDELLIPSIS | WS_GROUP);
  for (int i = 0; i < ALARMS; i++) button(P_REMIND, ALWAYS, L"Remove this alarm", 40 + i % 2 * 314 + 273.f, 394 + i / 2 * 44 + 5.f, 28, 28, REMOVE + i, UI_CROSS);
  label(P_REMIND, ALWAYS, L"No alarms yet. Tap one to try:", 40, 402, 220, 22, small_, 1, T_TRY); for (int i = 0; i < 3; i++) button(P_REMIND, ALWAYS, EXAMPLE_T[i], 250 + i * 138.f, 395, 132, 36, EXAMPLE + i, UI_PLAIN);
  button(P_REMIND, ALWAYS, L"Show me how it looks", 40, 582, 200, 42, TRYIT, UI_PLAIN);
  // 3. the laptop
  label(P_LAPTOP, ALWAYS, L"What should change on your laptop?", 40, 80, 620, 34, head, 0); label(P_LAPTOP, ALWAYS, L"", 40, 116, 620, 22, small_, 1, T_NOTE);
  for (int i = 0; i < 14; i++) button(P_LAPTOP, ALWAYS, CARDS[i].t, 40 + i % 2 * 314.f, 148 + i / 2 * 60.f, 306, 54, CARD + CARDS[i].g, UI_CARD, BS_AUTOCHECKBOX);
  button(P_REMIND, BEFORE, L"Back", 432, 582, 110, 42, BACK, UI_PLAIN); button(P_REMIND, BEFORE, L"Next", 550, 582, 110, 42, NEXT, UI_STRONG);
  button(P_LAPTOP, BEFORE, L"Back", 40, 582, 110, 42, BACK + 10, UI_PLAIN); button(P_LAPTOP, BEFORE, L"Set up my laptop", 440, 578, 220, 48, SETUP2, UI_STRONG);
  // done
  label(P_DONE, ALWAYS, L"", 296, 120, 376, 44, title, 0, T_DONE); label(P_DONE, ALWAYS, L"", 298, 176, 366, 110, body, 1, T_RESULT);
  button(P_DONE, ALWAYS, L"", 40, 350, 620, 72, CALL2, UI_MAIN); button(P_DONE, ALWAYS, L"Close", 275, 442, 150, 44, CLOSE, UI_PLAIN);
  label(P_DONE, ALWAYS, L"Ctrl + Alt + P calls me, I opens the island, R sets a reminder.", 40, 506, 620, 22, small_, 1, -1, SS_CENTER);
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
  case WM_CREATE: win = w; { BOOL dark = TRUE; DwmSetWindowAttribute(w, 20, &dark, sizeof dark); } build(); load(); words(); born = GetTickCount(); SetTimer(w, 1, 65, 0); return 0;
  case WM_APP: turn((int)a); return 0; // another start of the app asks for a page
  case WM_TIMER: if (page != P_LAPTOP && !IsIconic(w) && pose() != shown) { int c; RECT r = dog_box(c); InvalidateRect(w, &r, FALSE); } return 0;
  case WM_ERASEBKGND: { RECT r; GetClientRect(w, &r); int c; RECT q = dog_box(c); if (page != P_LAPTOP) ExcludeClipRect((HDC)a, q.left, q.top, q.right, q.bottom); FillRect((HDC)a, &r, bg); SelectClipRgn((HDC)a, 0); return 1; }
  case WM_PAINT: { PAINTSTRUCT p; paint(BeginPaint(w, &p)); EndPaint(w, &p); return 0; }
  case WM_CTLCOLORSTATIC: { static const COLORREF col[] = {RGB(255, 255, 255), RGB(172, 181, 216), RGB(255, 214, 92)}; int i = 0; for (int j = 0; j < cn; j++) if (C[j].h == (HWND)b) i = C[j].kind; SetBkColor((HDC)a, RGB(UI_BACK >> 16, UI_BACK >> 8 & 255, UI_BACK & 255)); SetTextColor((HDC)a, col[i]); return (LRESULT)bg; }
  case WM_CTLCOLOREDIT: SetBkColor((HDC)a, RGB(30, 37, 69)); SetTextColor((HDC)a, RGB(255, 255, 255)); return (LRESULT)field;
  case WM_NOTIFY: {
    NMCUSTOMDRAW *n = (NMCUSTOMDRAW *)b; if (n->hdr.code != (UINT)NM_CUSTOMDRAW) break;
    if (n->dwDrawStage != CDDS_PREPAINT && n->dwDrawStage != CDDS_PREERASE) return CDRF_DODEFAULT;
    wchar_t t[120]; RECT r; GetWindowTextW(n->hdr.hwndFrom, t, 120); GetClientRect(n->hdr.hwndFrom, &r); int kind = UI_PLAIN; for (int j = 0; j < cn; j++) if (C[j].h == n->hdr.hwndFrom) kind = C[j].kind;
    ui_draw(n->hdc, r, t, kind, n->uItemState, SendMessageW(n->hdr.hwndFrom, BM_GETCHECK, 0, 0) == BST_CHECKED, k); return CDRF_SKIPDEFAULT; }
  case WM_COMMAND: {
    int id = LOWORD(a), code = HIWORD(a); HWND f = GetFocus();
    if (id == IDOK) { if (f == get(WORDS)) add_alarm(); else if (f == get(NAME)) SetFocus(get(set ? CALL : SETUP)); return 0; } // Enter
    if (id == IDCANCEL) { SendMessageW(w, WM_CLOSE, 0, 0); return 0; }
    if (id == NAME || id == WORDS) {
      if (code == EN_CHANGE) { if (id == NAME) words(); else hear(); }
      if (code == EN_SETFOCUS || code == EN_KILLFOCUS) { RECT r; GetWindowRect(get(id), &r); MapWindowPoints(0, w, (POINT *)&r, 2); InflateRect(&r, S(14), S(13)); InvalidateRect(w, &r, FALSE); }
      return 0;
    }
    if (code != BN_CLICKED) return 0;
    if (id >= TAB && id < TAB + 3) { if (id - TAB != page) turn(id - TAB); }
    else if (id >= MOOD && id < MOOD + 6) play(MOODS[id - MOOD].pose, 4200);
    else if (id >= WATER_ && id < WATER_ + 5) { if (!remind_set(WATER, WATERS[id - WATER_])) refused(); else play(id == WATER_ ? CRY : DRINK, 2600); }
    else if (id >= BREAK_ && id < BREAK_ + 4) { if (!remind_set(BREAK, BREAKS[id - BREAK_])) refused(); else play(id == BREAK_ ? CRY : REST, 2600); }
    else if (id >= REPEAT && id < REPEAT + 3) hear();
    else if (id >= REMOVE && id < REMOVE + ALARMS) { remind_remove(id - REMOVE); tidy(); place(); SetFocus(get(WORDS)); }
    else if (id >= EXAMPLE && id < EXAMPLE + 3) { SetWindowTextW(get(WORDS), EXAMPLE_T[id - EXAMPLE]); SetFocus(get(WORDS)); SendMessageW(get(WORDS), EM_SETSEL, 200, 200); }
    else if (id >= CARD && id < CARD + G_COUNT) flip(id - CARD);
    else switch (id) {
    case ADD: add_alarm(); break;
    case STEP: case BACK + 10: turn(P_REMIND); break;
    case BACK: turn(P_DOG); break;
    case NEXT: turn(P_LAPTOP); break;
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
      if (MessageBoxW(w, L"Put all your old settings back?\n\nThis also removes your reminders and alarms.", APP, MB_YESNO | MB_ICONQUESTION) != IDYES) break;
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
  InitCommonControls(); inst = h; ui_start(); upgrade(); HDC dc = GetDC(0); k = GetDeviceCaps(dc, LOGPIXELSY) / 96.f; ReleaseDC(0, dc);
  RECT area; SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0); k = min(k, (area.bottom - area.top - 60) / (float)H); // always fits the screen
  auto font = [](float z, int w) { return CreateFontW(-S(z), 0, 0, 0, w, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); }; small_ = font(14, 400); body = font(15.5f, 400); head = font(18, 600); title = font(32, 700);
  bg = CreateSolidBrush(RGB(UI_BACK >> 16, UI_BACK >> 8 & 255, UI_BACK & 255)); field = CreateSolidBrush(RGB(30, 37, 69));
  WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = h; c.lpszClassName = L"ShubhSetupWindow"; c.hbrBackground = bg; c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = LoadIconW(h, MAKEINTRESOURCEW(1)); RegisterClassW(&c);
  DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN; RECT r = {0, 0, S(W), S(H)}; AdjustWindowRect(&r, st, FALSE); int ww = r.right - r.left, wh = r.bottom - r.top;
  HWND w = CreateWindowW(c.lpszClassName, APP, st, (area.left + area.right - ww) / 2, max((int)area.top, (int)(area.top + area.bottom - wh) / 2), ww, wh, 0, 0, h, 0); if (!w) return 1;
  page = pg; words(); place(); ShowWindow(w, show); SetFocus(pg == P_REMIND ? get(WORDS) : get(set ? CALL : SETUP)); SetForegroundWindow(w);
  MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) if (!IsDialogMessageW(w, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
  return 0;
}
