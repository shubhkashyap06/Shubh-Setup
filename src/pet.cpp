// Bindu, the pet. It takes a short walk, then naps at an edge of the screen where it covers little.
// While it naps nothing is drawn. Click for quick buttons, drag to move.
#include "live.h"
#include <shlobj.h>
static const float PW = 80, PH = 92, MS = 252, MR = 89, BR = 34;
HWND petW, menuW; static Shot back, under; static Look ml;
static float x, y, tx, ty, hue = 50; static int then_ = 0; static bool walking = false, facing = false, awake = false, track = false;
static bool down = false, moved = false; static POINT grip, from; static int hot = -1; static DWORD last = 0; static ULONGLONG menuEnd = 0;
enum { NAP, EDGE, MENU };
static const wchar_t *Q[] = {L"VS Code", L"Terminal", L"Note", L"Focus", L"GitHub", L"Claude"};

static void shape(Graphics &g, const float *f, int cubics, Color c) {
  GraphicsPath p; float cx = f[0], cy = f[1]; f += 2;
  for (int i = 0; i < cubics; i++, f += 6) { p.AddBezier(cx, cy, f[0], f[1], f[2], f[3], f[4], f[5]); cx = f[4]; cy = f[5]; }
  p.CloseFigure(); SolidBrush b(c); g.FillPath(&b, &p);
}
void pet_paint(Graphics &g, float hue, bool nap, float hop, bool left) { // in a 72 x 72 box
  static const float e1[] = {20,24, 15,12,17,6,21,7, 26,8,30,14,32,19}, e2[] = {52,24, 57,12,55,6,51,7, 46,8,42,14,40,19},
    body[] = {36,15, 53,15,62,29,62,44, 62,58,51,65,36,65, 21,65,10,58,10,44, 10,29,19,15,36,15},
    belly[] = {36,38, 46,38,52,45,52,52, 52,59,45,63,36,63, 27,63,20,59,20,52, 20,45,26,38,36,38}, shine[] = {18,34, 20,26,25,21,32,20, 26,24,23,29,22,35};
  Color a = hsl(hue, .85f, .74f), d = hsl(hue, .62f, .55f), ink(255, 27, 20, 48);
  SolidBrush sh(Color(56, 0, 0, 0)), db(d), ib(ink), wb(Color(255, 255, 255, 255)), ch(Color(150, 255, 111, 145)); Pen ip(ink, 2.4f); ip.SetStartCap(LineCapRound); ip.SetEndCap(LineCapRound);
  g.FillEllipse(&sh, 15 + hop * 4, 63.f, 42 - hop * 8, 8.f);
  GraphicsState st = g.Save(); if (left) { g.TranslateTransform(72, 0); g.ScaleTransform(-1, 1); }
  g.TranslateTransform(0, -9 * hop); if (nap) { g.TranslateTransform(-1.5f, 4); g.ScaleTransform(1.04f, .94f); }
  shape(g, e1, 2, d); shape(g, e2, 2, d); shape(g, body, 4, a); shape(g, belly, 4, Color(140, 255, 255, 255)); shape(g, shine, 2, Color(150, 255, 255, 255));
  if (nap) { g.DrawArc(&ip, 23.f, 35.f, 8.f, 6.f, 10.f, 160.f); g.DrawArc(&ip, 41.f, 35.f, 8.f, 6.f, 10.f, 160.f); }
  else for (float ex : {27.f, 45.f}) { g.FillEllipse(&ib, ex - 4.6f, 33.4f, 9.2f, 9.2f); g.FillEllipse(&wb, ex, 34.7f, 3.2f, 3.2f); }
  g.DrawArc(&ip, 33.f, 43.f, 6.f, 4.5f, 10.f, 160.f); g.FillEllipse(&ch, 16.6f, 41.6f, 6.8f, 6.8f); g.FillEllipse(&ch, 48.6f, 41.6f, 6.8f, 6.8f);
  g.FillEllipse(&db, 20.f, 60.4f, 12.f, 7.2f); g.FillEllipse(&db, 40.f, 60.4f, 12.f, 7.2f); g.Restore(st);
}
static void draw() {
  if (!petW || hidden) return;
  Canvas c(px(PW), px(PH)); if (!c.bits) return;
  { Bitmap im(c.w, c.h, c.w * 4, PixelFormat32bppPARGB, (BYTE *)c.bits); Graphics g(&im); g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.ScaleTransform(sc, sc); g.TranslateTransform(4, 16); pet_paint(g, hue, !walking && !awake && !menuW && !down, walking ? fabsf(sinf(GetTickCount() / 110.f)) : 0, facing); }
  push(petW, (int)x, (int)y, c);
}
static RECT area() { MONITORINFO m = {sizeof m}; POINT p = {(int)x + px(PW / 2), (int)y + px(PH / 2)}; GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &m); return m.rcWork; }
static void keep(float &a, float &b, float m) { // inside the screen, m away from its edges
  RECT r = area(); m *= sc; a = max(r.left + m, min(a, r.right - m - px(PW))); b = max(r.top + m, min(b, r.bottom - m - px(PH)));
}
static float rnd() { return rand() / (float)RAND_MAX; }
static void rest(int ms = 0) { if (petW) SetTimer(petW, 1, ms ? ms : 20000 + (int)(rnd() * 25000), 0); }
void pet_wake() { draw(); rest(2000); }
static void adapt() { // take the opposite colour of what is behind, so it stands out
  if (grab(under, (int)x, (int)y, px(PW), px(PH), false)) { Look l = look(under, 0, 0, under.w, under.h); hue = l.sat < .5f ? 50 : l.hue + 150; }
}
static void go(float a, float b, int t) { tx = a; ty = b; then_ = t; facing = tx < x; walking = true; last = GetTickCount(); KillTimer(petW, 1); SetTimer(petW, 2, 33, 0); }
static void stroll() {
  SYSTEM_POWER_STATUS ps = {}; GetSystemPowerStatus(&ps);
  if (hidden || focusing() || menuW || down || awake || ps.SystemStatusFlag == 1) { rest(); return; } // stays still while you focus, and on battery saver
  float a = rnd() * 6.283f, d = (180 + rnd() * 260) * sc, p = x + cosf(a) * d, q = y + sinf(a) * d; keep(p, q, 60); go(p, q, EDGE);
}
static void show_menu();
static void arrive() {
  KillTimer(petW, 2); walking = false;
  if (then_ == EDGE) { RECT r = area(); float l = x - r.left, k = r.right - px(PW) - x, b = r.bottom - px(PH) - y, n = min(l, min(k, b));
    go(n == l ? r.left : n == k ? r.right - px(PW) : x, n == b ? r.bottom - px(PH) : y, NAP); return; }
  if (then_ == MENU) { show_menu(); draw(); return; }
  adapt(); draw(); rest();
}
static void step() {
  DWORD n = GetTickCount(); float dt = min(80, (int)(n - last)) / 1000.f, dx = tx - x, dy = ty - y, d = sqrtf(dx * dx + dy * dy), s = (then_ == MENU ? 900 : 170) * sc * dt; last = n;
  if (d <= s + 1) { x = tx; y = ty; arrive(); return; }
  x += dx / d * s; y += dy / d * s; draw();
}
// Quick buttons
static PointF spot(int i) { float a = (i * 60 - 90) * 3.14159f / 180; return PointF(MS / 2 + cosf(a) * MR, MS / 2 + sinf(a) * MR); }
static void draw_menu() {
  Canvas c(px(MS), px(MS)); if (!c.bits) return;
  for (int i = 0; i < 6; i++) { PointF p = spot(i); glass(c, px(p.X - BR), px(p.Y - BR), px(BR * 2), px(BR * 2), BR * sc, back, 0, 0, ml); }
  { Bitmap im(c.w, c.h, c.w * 4, PixelFormat32bppPARGB, (BYTE *)c.bits); Graphics g(&im); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(sc, sc);
    for (int i = 0; i < 6; i++) { PointF p = spot(i); bool h = i == hot;
      if (h) { SolidBrush b(ml.accent); g.FillEllipse(&b, p.X - BR + 1, p.Y - BR + 1, BR * 2 - 2, BR * 2 - 2); }
      text(g, i == 3 && focusing() ? L"Stop" : Q[i], 12.5f, FontStyleBold, h ? ml.onAccent : ml.ink, RectF(p.X - BR, p.Y - BR, BR * 2, BR * 2), StringAlignmentCenter); } }
  push(menuW, (int)x + px(PW / 2) - px(MS / 2), (int)y + px(PH / 2 + 4) - px(MS / 2), c);
}
static int over() { POINT p; RECT r; GetCursorPos(&p); GetWindowRect(menuW, &r);
  for (int i = 0; i < 6; i++) { PointF s = spot(i); float a = p.x - r.left - s.X * sc, b = p.y - r.top - s.Y * sc; if (a * a + b * b <= BR * BR * sc * sc) return i; } return -1; }
static void note() { // one plain text file, made on first use and never touched again by the app
  wchar_t f[MAX_PATH + 32]; if (FAILED(SHGetFolderPathW(0, CSIDL_PERSONAL | CSIDL_FLAG_CREATE, 0, 0, f))) return;
  wcscat(f, L"\\Shubh Notes.txt"); HANDLE h = CreateFileW(f, GENERIC_WRITE, 0, 0, CREATE_NEW, 0, 0); if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
  open_app(f, 0, L"The note");
}
static void pick(int i) {
  pet_menu(false);
  switch (i) {
  case 0: open_app(L"%LOCALAPPDATA%\\Programs\\Microsoft VS Code\\Code.exe", 0, L"VS Code"); break;
  case 1: open_app(L"%LOCALAPPDATA%\\Microsoft\\WindowsApps\\wt.exe", 0, L"Windows Terminal"); break;
  case 2: note(); break; case 3: focus_toggle(); break;
  case 4: open_app(L"https://github.com", 0, L"GitHub"); break; case 5: open_app(L"https://claude.ai", 0, L"Claude"); }
}
static LRESULT CALLBACK mproc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_LBUTTONUP: { int i = over(); if (i >= 0) pick(i); return 0; }
  case WM_TIMER: { // only runs while the buttons are out
    int i = over(); RECT r; POINT p; GetCursorPos(&p); GetWindowRect(petW, &r);
    if (i != hot) { hot = i; draw_menu(); }
    if ((i < 0 && !PtInRect(&r, p) && GetAsyncKeyState(VK_LBUTTON) & 0x8000) || GetAsyncKeyState(VK_ESCAPE) & 0x8000 || GetTickCount64() > menuEnd) pet_menu(false);
    return 0; }
  }
  return DefWindowProcW(w, m, a, b);
}
static void show_menu() {
  int s = px(MS), l = (int)x + px(PW / 2) - s / 2, t = (int)y + px(PH / 2 + 4) - s / 2;
  grab(back, l, t, s, s, true); ml = look(back, 0, 0, s, s); hot = -1; menuEnd = GetTickCount64() + 15000;
  menuW = layer(L"ShubhSetupMenu", mproc, L"Quick buttons"); if (!menuW) return;
  draw_menu(); ShowWindow(menuW, SW_SHOWNOACTIVATE); SetWindowPos(petW, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); SetTimer(menuW, 1, 60, 0);
}
void pet_menu(bool on) {
  if (on) { float a = x, b = y; keep(a, b, (MS - PW) / 2); go(a, b, MENU); return; }
  if (!menuW) return;
  DestroyWindow(menuW); menuW = 0; free(back.p); back.p = 0; draw(); rest(6000);
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_MOUSEMOVE: {
    if (!track) { TRACKMOUSEEVENT e = {sizeof e, TME_LEAVE, w, 0}; track = TrackMouseEvent(&e); }
    if (!awake) { awake = true; if (!walking) draw(); }
    if (!down) return 0;
    POINT p; GetCursorPos(&p); if (!moved && abs(p.x - from.x) + abs(p.y - from.y) < 6) return 0;
    if (!moved) { moved = true; pet_menu(false); }
    x = (float)(p.x - grip.x); y = (float)(p.y - grip.y); draw(); return 0; }
  case WM_MOUSELEAVE: track = awake = false; if (!walking) draw(); return 0;
  case WM_LBUTTONDOWN: GetCursorPos(&from); grip = {from.x - (int)x, from.y - (int)y}; down = true; moved = false; KillTimer(w, 2); walking = false; SetCapture(w); draw(); return 0;
  case WM_LBUTTONUP: if (!down) return 0;
    down = false; ReleaseCapture();
    if (moved) { keep(x, y, 0); adapt(); draw(); rest(); } else pet_menu(!menuW);
    return 0;
  case WM_CAPTURECHANGED: down = false; return 0;
  case WM_TIMER: if (a == 2) step(); else { KillTimer(w, 1); stroll(); } return 0;
  case WM_DISPLAYCHANGE: case WM_POWERBROADCAST: keep(x, y, 0); draw(); return TRUE;
  }
  return DefWindowProcW(w, m, a, b);
}
void pet_toggle() {
  if (petW) { pet_menu(false); DestroyWindow(petW); petW = 0; walking = awake = track = down = false; free(under.p); under.p = 0; return; }
  RECT r; SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0); x = r.right - px(PW + 160); y = r.bottom - px(PH);
  adapt(); petW = layer(L"ShubhSetupPet", proc, L"Bindu"); if (!petW) return;
  draw(); if (!hidden) ShowWindow(petW, SW_SHOWNOACTIVATE);
  rest(2500);
}
