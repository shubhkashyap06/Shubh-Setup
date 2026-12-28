// The dog. He takes a short walk, then naps at an edge of the screen where he covers little; while he naps
// nothing is drawn. Click for quick buttons, drag to move. When a reminder is due he brings it, smiles when
// you do it and cries when you ignore it. If he was not on screen, he leaves again and the app ends.
#include "live.h"
#include "draw.h"
#include "widgets.h"
#include "engine.h"
#include "remind.h"
#include "gogo_art.h"
#include <shlobj.h>
#include <mmsystem.h>

HWND dogW, menuW, sayW;
static const struct { int art, n, ms; } ACT[] = {{A_NAP, 1, 0}, {A_SIT, 1, 0}, {A_HAPPY, 2, 170}, {A_CRY, 4, 150}, {A_SOB, 2, 190}, {A_WATER, 2, 420}, {A_BREAK, 2, 520}, {A_GYM, 2, 320}, {A_BELL, 2, 130}, {A_WALK, 4, 120}, {A_BLINK, 1, 0}};
int gogo_frame(int p, DWORD t) { return ACT[p].art + (ACT[p].n > 1 ? t / ACT[p].ms % ACT[p].n : 0); }
enum { TO_NAP, TO_EDGE, TO_MENU, TO_TELL, TO_LEAVE };          // what comes after a walk
enum { ASK, SAD, RESTING, THANKS };                             // where a reminder stands
static float x, y, tx, ty, speed, hue = 355;
static int pose = NAP, then_ = 0, shown = -1; static bool rim = true, walking = false, facing = false, awake = false, track = false;
static bool down = false, moved = false, guest = false, force = false; static POINT grip, from; static DWORD last = 0, petted = 0;
static Shot under;

// ---- Drawing
static int cell() { return max(2, (int)(2.7f * sc + .5f)); }    // whole pixels, so he stays sharp
static int dw() { return (ART_W + 2) * cell(); }
static int dh() { return (ART_H + 1) * cell(); }
static void unpack(int f, BYTE *g) { int n = 0; for (int i = ART_AT[f]; i < ART_AT[f + 1]; i++) for (int k = ART[i] >> 5; k >= 0; k--) g[n++] = ART[i] & 31; }
void gogo_paint(DWORD *bits, int bw, int bh, int x0, int y0, int c, int frame, bool flip, float hue, bool rim) {
  BYTE g[ART_W * ART_H]; unpack(frame, g);
  auto at = [&](int i, int j) -> int { return i < 0 || j < 0 || i >= ART_W || j >= ART_H ? 0 : g[j * ART_W + i]; };
  auto solid = [&](int i, int j) { int v = at(i, j); return v && !(ART_LOOSE >> v & 1); };
  for (int j = -1; j <= ART_H; j++) for (int i = -1; i <= ART_W; i++) {
    int v = at(i, j); DWORD col;
    if (v) col = v == ART_SCARF ? hsl(hue, .66f, .52f).GetValue() : v == ART_SCARF_DARK ? hsl(hue, .6f, .39f).GetValue() : ART_COLOUR[v];
    else if (rim && (solid(i - 1, j) || solid(i + 1, j) || solid(i, j - 1) || solid(i, j + 1))) col = 0xfffff3df;
    else continue;
    int px = x0 + (flip ? ART_W - 1 - i : i) * c, py = y0 + j * c;
    for (int b = max(0, py); b < min(bh, py + c); b++) for (int a = max(0, px); a < min(bw, px + c); a++) bits[b * bw + a] = col;
  }
}
static int frame() {
  DWORD t = GetTickCount(); if (walking) return A_WALK + t / 105 % 4;
  if (down) return A_SIT;
  int p = pose; if (awake && (p == NAP || p == SIT)) { if (t - petted > 1300) return t / 380 % 2 ? A_LOVE : A_HAPPY + 1; p = HAPPY; } // stroked
  return gogo_frame(p, t);
}
static bool moving() { return !walking && !down && (ACT[pose].n > 1 || awake); }
static void draw() {
  if (!dogW || (hidden && !force)) return;
  Canvas c(dw(), dh()); if (!c.bits) return;
  shown = frame(); gogo_paint(c.bits, c.w, c.h, cell(), cell(), cell(), shown, walking && facing, hue, rim); push(dogW, (int)x, (int)y, c);
}
static void show(int p) { pose = p; draw(); if (dogW && moving()) SetTimer(dogW, 3, 70, 0); }
static RECT area() { MONITORINFO m = {}; m.cbSize = sizeof m; POINT p = {(int)x + dw() / 2, (int)y + dh() / 2}; GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &m); return m.rcWork; }
static void keep(float &a, float &b, float m) { RECT r = area(); a = max(r.left + m, min(a, r.right - m - dw())); b = max(r.top + m, min(b, r.bottom - m - dh())); }
static void adapt(bool first = false) { // his scarf takes the opposite colour of what is behind him
  if (grab(under, (int)x, (int)y, dw(), dh(), first)) { Look l = look(under, 0, 0, under.w, under.h); hue = l.sat < .5f ? 355 : l.hue + 150; rim = !l.light; }
}

// ---- Speech bubble
static struct { wchar_t title[64], line[120], b[2][24]; } talk;
static Shot sayShot; static Look sl; static float sw, sh, lh, tail; static RectF sb[2]; static RECT seen; static float seenX = 0, seenY = 0; static int sayHot = -1, sayN = 0; static float sayIn = 0; static POINT sayAt;
static void answer(int i);
static void say_draw() {
  if (!sayW) return;
  Canvas c(px(sw), px(sh + 22)); if (!c.bits) return;
  int ox = sayAt.x - seen.left, oy = sayAt.y - seen.top; glass(c, 0, 0, c.w, px(sh), 22 * sc, sayShot, ox, oy, sl, .66f);
  glass(c, px(tail - 6), px(sh + 1), px(12), px(12), 6 * sc, sayShot, ox, oy, sl, .66f); glass(c, px(tail - 3), px(sh + 15), px(6), px(6), 3 * sc, sayShot, ox, oy, sl, .66f);
  { Brush_ b(c, sc, 0, 0); Ink k = {c.bits, c.w, c.h, sc, 0, 0, &b.g}; Hue ink = of(sl.ink), sub = al(ink, .74f), blue = sl.light ? 0xff0a74f0 : 0xff3a97ff;
    ::say(k, talk.title, BIG, 18, ink, 14, 32, sw - 28, MIDDLE); say_lines(k, talk.line, TEXT, 14.5f, sub, 14, 56, sw - 28, 20, 2, MIDDLE);
    for (int i = 0; i < sayN; i++) { const RectF &q = sb[i]; box(k, q.X, q.Y, q.Width, q.Height, q.Height / 2, i ? al(ink, i == sayHot ? .28f : .15f) : i == sayHot ? mix(blue, 0xffffffff, .2f) : blue); ::say(k, talk.b[i], SEMI, 14, i ? ink : 0xffffffff, q.X, q.Y + q.Height / 2 + 5, q.Width, MIDDLE); } }
  float e = 1 - (1 - sayIn) * (1 - sayIn); push(sayW, sayAt.x, sayAt.y + px(14 * (1 - e)), c, (BYTE)(255 * e));
}
static LRESULT CALLBACK sproc(HWND w, UINT m, WPARAM a, LPARAM b) {
  int over = -1; float mx = (short)LOWORD(b) / sc, my = (short)HIWORD(b) / sc;
  if (m == WM_MOUSEMOVE || m == WM_LBUTTONUP) for (int i = 0; i < sayN; i++) if (sb[i].Contains(mx, my)) over = i;
  switch (m) {
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_MOUSEMOVE: { TRACKMOUSEEVENT e = {sizeof e, TME_LEAVE, w, 0}; TrackMouseEvent(&e); if (over != sayHot) { sayHot = over; say_draw(); } return 0; }
  case WM_MOUSELEAVE: if (sayHot >= 0) { sayHot = -1; say_draw(); } return 0;
  case WM_LBUTTONUP: if (over >= 0) answer(over); return 0;
  case WM_TIMER: sayIn = min(1.f, sayIn + .13f); if (sayIn >= 1) KillTimer(w, 1); say_draw(); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
static void hush() { if (sayW) { DestroyWindow(sayW); sayW = 0; } sayHot = -1; }
static void forget() { hush(); free(sayShot.p); sayShot.p = 0; }
static void say() { // shows what is in talk, above his head
  hush(); sayN = *talk.b[0] ? *talk.b[1] ? 2 : 1 : 0; float bw = 0, w[2] = {};
  for (int i = 0; i < sayN; i++) { w[i] = max(92.f, width_of(talk.b[i], SEMI, 14) + 34); bw += w[i] + (i ? 8 : 0); }
  float lw = width_of(talk.line, TEXT, 14.5f) + 2; sw = min(348.f, max(196.f, max(max(width_of(talk.title, BIG, 18), min(lw, 316.f)), bw) + 34)); lh = lw > sw - 28 ? 42 : 23;
  sh = 41 + lh + (sayN ? 48 : 0) + 14; float q = (sw - bw) / 2; for (int i = 0; i < sayN; i++) { sb[i] = RectF(q, 41 + lh + 10, w[i], 36); q += w[i] + 8; }
  BYTE g[ART_W * ART_H]; unpack(ACT[pose].art, g); int top = 0; while (top < ART_H - 1) { bool any = false; for (int i = ART_W / 3; i < ART_W; i++) { int v = g[top * ART_W + i]; any |= v && !(ART_LOOSE >> v & 1); } if (any) break; top++; }
  RECT r = area(); int W = px(sw), H = px(sh + 22), cx = (int)x + dw() / 2; sayAt.x = max((int)r.left + px(8), min(cx - W / 2, (int)r.right - W - px(8))); sayAt.y = max((int)r.top + px(8), (int)y + (top + 1) * cell() - H);
  tail = max(26.f, min(sw - 26, (cx - sayAt.x) / sc));
  if (!sayShot.p || seenX != x || seenY != y) { // look once at all the room a bubble can take, so the next one does not see the last
    int m = px(352); seen.left = max((int)r.left, min(cx - m / 2, (int)r.right - m)); seen.top = max((int)r.top, (int)y - px(180)); seenX = x; seenY = y; grab(sayShot, seen.left, seen.top, m, (int)y + 16 * cell() - seen.top, true);
  }
  sl = look(sayShot, sayAt.x - seen.left, sayAt.y - seen.top, W, H);
  sayW = layer(L"ShubhSetupSay", sproc, talk.title); if (!sayW) return;
  sayIn = 0; say_draw(); ShowWindow(sayW, SW_SHOWNOACTIVATE); SetTimer(sayW, 1, 15, 0);
}

// ---- Walking
static float rnd() { return rand() / (float)RAND_MAX; }
static void rest(int ms = 0) { if (dogW) SetTimer(dogW, 1, ms ? ms : 20000 + (int)(rnd() * 25000), 0); }
static void go(float a, float b, int t, float v) { tx = a; ty = b; then_ = t; speed = v; facing = tx < x; walking = true; last = GetTickCount(); KillTimer(dogW, 1); SetTimer(dogW, 2, 33, 0); }
static void to_edge() {
  RECT r = area(); float l = x - r.left, k = r.right - dw() - x, b = r.bottom - dh() - y, n = min(l, min(k, b));
  go(n == l && n != b ? r.left : n == k && n != b ? r.right - dw() : x, n == b ? r.bottom - dh() : y, TO_NAP, 170);
}
static bool busy = false;
static void stroll() {
  SYSTEM_POWER_STATUS ps = {}; GetSystemPowerStatus(&ps);
  if (hidden || focusing() || menuW || busy || down || awake || ps.SystemStatusFlag == 1) { rest(); return; } // stays still while you focus, and on battery saver
  float a = rnd() * 6.283f, d = (180 + rnd() * 260) * sc, p = x + cosf(a) * d, q = y + sinf(a) * d; keep(p, q, 60 * sc); go(p, q, TO_EDGE, 170);
}
static void show_menu(); static void speak();
static void arrive() {
  KillTimer(dogW, 2); walking = false;
  switch (then_) {
  case TO_EDGE: to_edge(); return;
  case TO_MENU: show(SIT); show_menu(); return;
  case TO_TELL: speak(); return;
  case TO_LEAVE: dog_close(); closed(); return;
  }
  adapt(); show(NAP); rest();
}
static void step() {
  DWORD n = GetTickCount(); float dt = min(80, (int)(n - last)) / 1000.f, dx = tx - x, dy = ty - y, d = sqrtf(dx * dx + dy * dy), s = speed * sc * dt; last = n;
  if (d <= s + 1) { x = tx; y = ty; arrive(); return; }
  x += dx / d * s; y += dy / d * s; draw();
}

// ---- Reminders
static Due now_; static int stage = ASK, age = 0, queue_[6], queued = 0; static unsigned waiting = 0; static ULONGLONG until = 0, asked = 0; static DWORD beat = 0;
static void ring() { if (!PlaySoundW(L"Notification.Reminder", 0, SND_ALIAS | SND_ASYNC | SND_NODEFAULT)) MessageBeep(MB_ICONINFORMATION); }
static void tell(const wchar_t *title, const wchar_t *line, const wchar_t *yes, const wchar_t *no) { lstrcpynW(talk.title, title, 64); lstrcpynW(talk.line, line, 120); lstrcpynW(talk.b[0], yes, 24); lstrcpynW(talk.b[1], no, 24); }
static bool alarm() { return remind_loud(now_.id); }
static void speak() {
  forget();
  static const int face[] = {DRINK, REST, GYM, BELL}; stage = ASK; age = 0; asked = GetTickCount64(); beat = GetTickCount();
  adapt(guest); show(face[now_.show]); tell(now_.title, now_.line, now_.yes, now_.later); say(); if (alarm()) ring();
  SetTimer(dogW, 4, 500, 0);
}
static void leave() { // on to the next message, out of the picture, or back to his nap
  forget(); KillTimer(dogW, 4); busy = false; bool was = force; force = false;
  if (queued) { int id = queue_[0]; for (int i = 1; i < queued; i++) queue_[i - 1] = queue_[i]; queued--; dog_tell(id); return; }
  if (remind_more()) { dog_tell(PLANNED); return; }
  if (guest) { RECT r = area(); force = was; go(x + dw() / 2 < (r.left + r.right) / 2.f ? r.left - dw() - 4.f : r.right + 4.f, y, TO_LEAVE, 340); return; } // by the nearest side
  if (hidden) ShowWindow(dogW, SW_HIDE);
  to_edge();
}
static void thanks(const wchar_t *title, const wchar_t *line, int ms) { stage = THANKS; until = GetTickCount64() + ms; show(HAPPY); tell(title, line, L"", L""); say(); SetTimer(dogW, 4, 500, 0); }
static void answer(int i) {
  if (stage == RESTING) { thanks(now_.thanks, now_.after, 3500); return; }
  if (i) { remind_later(now_.id, 10); leave(); return; }
  remind_done(now_.id, now_);
  if (now_.id % LATER == BREAK) { stage = RESTING; until = GetTickCount64() + 5 * 60000; show(REST); tell(L"Break: 5:00", L"Off you go. I'll keep your place.", L"I'm back", L""); say(); return; }
  thanks(now_.thanks, now_.after, 3800);
}
static void tick() { // twice a second, only while he has something to say
  ULONGLONG n = GetTickCount64(); int id = now_.id % LATER; DWORD t = GetTickCount(); age += t - beat; int dt = t - beat; beat = t;
  if (stage == RESTING) {
    if (n >= until) { ring(); thanks(now_.thanks, now_.after, 6000); return; }
    int s = (int)((until - n + 999) / 1000); wchar_t b[64]; swprintf(b, 64, L"Break: %d:%02d", s / 60, s % 60); if (wcscmp(b, talk.title)) { wcscpy(talk.title, b); say_draw(); } return;
  }
  if (stage == THANKS) { if (n >= until) leave(); return; }
  LASTINPUTINFO li = {sizeof li, 0}; GetLastInputInfo(&li); DWORD idle = t - li.dwTime;
  if (idle > 60000 && id != TRY) { age -= dt; if (n - asked > (alarm() ? 3600000u : 240000u)) leave(); return; } // you are away: an alarm waits for you, for up to an hour
  int patience = id == TRY ? 9000 : alarm() ? 60000 : 40000, tears = id == TRY ? 9000 : alarm() ? 300000 : 60000;
  if (stage == ASK && age > patience) { stage = SAD; show(CRY); wcscpy(talk.line, now_.plea); say(); if (alarm()) ring(); }
  if (stage == SAD && pose == CRY && age > patience + min(tears / 2, 30000)) show(SOB);
  if (stage == SAD && age > patience + tears) { Due d = now_; if (id != TRY && alarm()) remind_done(now_.id, d); leave(); }
}
static HWND open_at(float a, float b) {
  x = a; y = b; adapt(true); dogW = layer(L"ShubhSetupDog", [](HWND w, UINT m, WPARAM p, LPARAM l) -> LRESULT CALLBACK { extern LRESULT dog_proc(HWND, UINT, WPARAM, LPARAM); return dog_proc(w, m, p, l); }, L"Dog"); return dogW;
}
void dog_tell(int id) {
  Due d; int b = id % LATER; if (!remind_read(id, d)) { closed(); return; }
  if ((b == WATER || b == BREAK) && focusing()) { waiting |= 1u << b; closed(); return; } // not while you focus
  if (busy || down) { if (queued < 6) queue_[queued++] = id; return; }
  now_ = d; busy = true; force = remind_loud(id); RECT r; float a, c;
  if (!dogW) {
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0); guest = true; bool left = widgets_open(); if (!open_at(left ? r.left + 1.f : r.right - dw() - 1.f, r.bottom - dh())) return; // the widgets begin on the right, so he comes from the left
    x = left ? r.left - dw() - 2.f : r.right + 2.f; a = left ? r.left + 170 * sc : r.right - dw() - 130 * sc; c = y; walking = true; draw(); ShowWindow(dogW, SW_SHOWNOACTIVATE); go(a, c, TO_TELL, 340); return;
  }
  void menu_close(); menu_close(); r = area(); a = x; c = y; keep(a, c, 0); c = min(max(c, r.top + 210 * sc), (float)r.bottom - dh());
  if (hidden && force) ShowWindow(dogW, SW_SHOWNOACTIVATE);
  if (hidden && !force) { x = a; y = c; busy = false; return; }
  go(a, c, TO_TELL, 500);
}
void dog_focus_end(int minutes) {
  if (waiting & 1u << BREAK) waiting &= ~(1u << WATER); // a break asks for water too
  int id = waiting & 1u << BREAK ? BREAK : waiting & 1u << WATER ? WATER : 0; waiting = 0;
  if (minutes && dogW && !busy && !down && !hidden) { busy = true; now_.id = 0; if (id) queue_[queued++] = id; KillTimer(dogW, 2); walking = false; void menu_close(); menu_close(); wchar_t t[40]; swprintf(t, 40, L"%d minutes done!", minutes); thanks(t, L"That was good work.", 5000); }
  else if (id) dog_tell(id);
}

// ---- Quick buttons
static const float MR = 111, BR = 34, MS = 2 * (111 + 34 + 3); static const int MN = 9;
static const wchar_t *Q[MN] = {L"Planner", L"Widgets", L"VS Code", L"Terminal", L"Note", L"Remind", L"Focus", L"GitHub", L"Claude"};
static Shot back; static Look ml; static int hot = -1; static ULONGLONG menuEnd = 0;
static PointF spot(int i) { float a = (i * 360.f / MN - 90) * 3.14159f / 180; return PointF(MS / 2 + cosf(a) * MR, MS / 2 + sinf(a) * MR); }
static void draw_menu() {
  Canvas c(px(MS), px(MS)); if (!c.bits) return;
  for (int i = 0; i < MN; i++) { PointF p = spot(i); glass(c, px(p.X - BR), px(p.Y - BR), px(BR * 2), px(BR * 2), BR * sc, back, 0, 0, ml, .6f); }
  static const wchar_t *I[MN] = {IC_CALENDAR_CHECK, IC_SQUARES_FOUR, IC_CODE, IC_TERMINAL_WINDOW, IC_NOTE_PENCIL, IC_BELL, IC_TIMER, IC_GIT_BRANCH, IC_CHAT_CIRCLE_DOTS}; static const Hue H[MN] = {0xffff5d55, 0xff40a6ff, 0xff45d3cd, 0xffb9bcc8, 0xffffd02e, 0xffff9d2b, 0xff8280ff, 0xffc870ff, 0xffff8a65};
  { Brush_ b(c, sc, 0, 0); Ink k = {c.bits, c.w, c.h, sc, 0, 0, &b.g};
    for (int i = 0; i < MN; i++) { PointF p = spot(i); bool h = i == hot, stop = i == 6 && focusing(); Hue col = ml.light ? mix(H[i], 0xff000000, .22f) : H[i]; if (h) disc(k, p.X, p.Y, BR - 1, col);
      icon(k, stop ? IC_STOP : I[i], 25, h ? 0xffffffff : col, p.X, p.Y - 7); ::say(k, stop ? L"Stop" : Q[i], SEMI, 11, h ? 0xffffffff : of(ml.ink), p.X - BR, p.Y + 19, BR * 2, MIDDLE); } }
  push(menuW, (int)x + dw() / 2 - px(MS / 2), (int)y + dh() / 2 - px(MS / 2), c);
}
static int over() { POINT p; RECT r; GetCursorPos(&p); GetWindowRect(menuW, &r);
  for (int i = 0; i < MN; i++) { PointF s = spot(i); float a = p.x - r.left - s.X * sc, b = p.y - r.top - s.Y * sc; if (a * a + b * b <= BR * BR * sc * sc) return i; } return -1; }
static void note() { // one plain text file, made on first use and never touched again by the app
  wchar_t f[MAX_PATH + 32]; if (FAILED(SHGetFolderPathW(0, CSIDL_PERSONAL | CSIDL_FLAG_CREATE, 0, 0, f))) return;
  wcscat(f, L"\\Shubh Notes.txt"); HANDLE h = CreateFileW(f, GENERIC_WRITE, 0, 0, CREATE_NEW, 0, 0); if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
  open_app(f, 0, L"The note");
}
void menu_close() { if (!menuW) return; DestroyWindow(menuW); menuW = 0; free(back.p); back.p = 0; if (!busy) { show(NAP); rest(6000); } }
static void pick(int i) {
  menu_close(); wchar_t me[MAX_PATH]; if (!GetModuleFileNameW(0, me, MAX_PATH)) return;
  switch (i) {
  case 0: open_app(me, L"/planner", L"The planner"); break; case 1: open_app(me, L"/widgets", L"Widgets"); break;
  case 2: open_app(L"%LOCALAPPDATA%\\Programs\\Microsoft VS Code\\Code.exe", 0, L"VS Code"); break;
  case 3: open_app(L"%LOCALAPPDATA%\\Microsoft\\WindowsApps\\wt.exe", 0, L"Windows Terminal"); break;
  case 4: note(); break;
  case 5: open_app(me, L"/reminders", L"Reminders"); break;
  case 6: focus_toggle(); break;
  case 7: open_app(L"https://github.com", 0, L"GitHub"); break; case 8: open_app(L"https://claude.ai", 0, L"Claude"); }
}
static LRESULT CALLBACK mproc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_LBUTTONUP: { int i = over(); if (i >= 0) pick(i); return 0; }
  case WM_TIMER: { // only runs while the buttons are out
    int i = over(); RECT r; POINT p; GetCursorPos(&p); GetWindowRect(dogW, &r);
    if (i != hot) { hot = i; draw_menu(); }
    if ((i < 0 && !PtInRect(&r, p) && GetAsyncKeyState(VK_LBUTTON) & 0x8000) || GetAsyncKeyState(VK_ESCAPE) & 0x8000 || GetTickCount64() > menuEnd) menu_close();
    return 0; }
  }
  return DefWindowProcW(w, m, a, b);
}
static void show_menu() {
  int s = px(MS), l = (int)x + dw() / 2 - s / 2, t = (int)y + dh() / 2 - s / 2;
  grab(back, l, t, s, s, true); ml = look(back, 0, 0, s, s); hot = -1; menuEnd = GetTickCount64() + 15000;
  menuW = layer(L"ShubhSetupMenu", mproc, L"Quick buttons"); if (!menuW) return;
  draw_menu(); ShowWindow(menuW, SW_SHOWNOACTIVATE); SetWindowPos(dogW, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); SetTimer(menuW, 1, 60, 0);
}

// ---- The dog's own window
LRESULT dog_proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_MOUSEMOVE: {
    if (!track) { TRACKMOUSEEVENT e = {sizeof e, TME_LEAVE, w, 0}; track = TrackMouseEvent(&e); }
    if (!awake) { awake = true; petted = GetTickCount(); if (!walking) show(pose); }
    if (!down) return 0;
    POINT p; GetCursorPos(&p); if (!moved && abs(p.x - from.x) + abs(p.y - from.y) < 6) return 0;
    if (!moved) { moved = true; menu_close(); if (sayW) ShowWindow(sayW, SW_HIDE); }
    x = (float)(p.x - grip.x); y = (float)(p.y - grip.y); draw(); return 0; }
  case WM_MOUSELEAVE: track = awake = false; if (!walking) draw(); return 0;
  case WM_LBUTTONDOWN: GetCursorPos(&from); if (busy && walking) return 0; // he is on his way with a message
    grip = {from.x - (int)x, from.y - (int)y}; down = true; moved = false; KillTimer(w, 2); walking = false; SetCapture(w); draw(); return 0;
  case WM_LBUTTONUP: if (!down) return 0;
    down = false; ReleaseCapture();
    if (moved) { keep(x, y, 0); adapt(); show(pose); if (busy) say(); else if (queued) leave(); else rest(); }
    else if (busy) show(pose);
    else if (menuW) menu_close();
    else { float p = x, q = y; keep(p, q, (MS * sc - min(dw(), dh())) / 2); go(p, q, TO_MENU, 900); }
    return 0;
  case WM_CAPTURECHANGED: down = false; return 0;
  case WM_TIMER:
    if (a == 1) { KillTimer(w, 1); stroll(); } else if (a == 2) step(); else if (a == 4) tick();
    else if (!moving()) KillTimer(w, 3); else if (frame() != shown) draw();
    return 0;
  case WM_DISPLAYCHANGE: case WM_POWERBROADCAST: if (!walking) { keep(x, y, 0); draw(); if (busy && sayW) say(); } return TRUE;
  }
  return DefWindowProcW(w, m, a, b);
}
void dog_hidden(bool on) {
  if (!dogW || force) return;
  menu_close(); ShowWindow(dogW, on ? SW_HIDE : SW_SHOWNOACTIVATE); if (sayW) ShowWindow(sayW, on ? SW_HIDE : SW_SHOWNOACTIVATE);
  if (!on) { draw(); if (!busy) rest(2000); }
}
void dog_close() {
  if (!dogW) return;
  forget(); if (menuW) { DestroyWindow(menuW); menuW = 0; } HWND w = dogW; dogW = 0; DestroyWindow(w);
  walking = awake = track = down = busy = guest = force = false; queued = 0; waiting = 0; pose = NAP; shown = -1; free(under.p); under.p = 0; free(back.p); back.p = 0;
}
void dog_toggle() {
  if (dogW && guest) { guest = false; return; } // he only came with a message: now he stays
  if (dogW) { dog_close(); return; }
  RECT r; SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0); guest = false; if (!open_at(widgets_open() ? r.left + 190 * sc : r.right - dw() - 160 * sc, r.bottom - dh())) return;
  show(NAP); if (!hidden) ShowWindow(dogW, SW_SHOWNOACTIVATE);
  DWORD met = 1; if (!RegGetValueW(HKEY_CURRENT_USER, ROOT, L"Met", RRF_RT_REG_DWORD, 0, 0, 0)) { rest(2500); return; }
  RegSetKeyValueW(HKEY_CURRENT_USER, ROOT, L"Met", REG_DWORD, &met, 4); wchar_t n[NAME_ROOM], t[48]; name_get(n); swprintf(t, 48, L"Hi, I'm %ls!", n);
  busy = true; now_.id = 0; thanks(t, L"Click me for your apps, or drag me anywhere.", 9000);
}
