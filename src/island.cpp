// The island: a glass pill at the top of the screen. Hover to expand.
#include "live.h"
static const float W0 = 216, H0 = 40, W1 = 384, H1 = 156;
HWND islandW; static Shot shot; static Look lk; static float open_ = 0; static bool want = false, track = false;
static int hot = -1; static ULONGLONG focusEnd = 0, flashEnd = 0;
struct Btn { float x, y, w, h; };
static const Btn B[] = {{16,102,46,40},{68,102,46,40},{120,102,46,40},{172,102,150,40},{328,102,40,40}};
static int left() { ULONGLONG n = GetTickCount64(); return focusEnd > n ? (int)((focusEnd - n + 999) / 1000) : 0; }
bool focusing() { return left() > 0; }
static POINT at() { RECT a; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); return {(a.left + a.right) / 2, a.top + px(8)}; }
static void see(bool force) { POINT p = at(); grab(shot, p.x - px(W1) / 2, p.y, px(W1), px(H1), force); }

void island_draw() {
  if (!islandW || hidden) return;
  float e = open_ * open_ * (3 - 2 * open_), w = W0 + (W1 - W0) * e, h = H0 + (H1 - H0) * e; int pw = px(w), ph = px(h), ox = px(W1) / 2 - pw / 2;
  Canvas c(pw, ph); if (!c.bits) return;
  lk = look(shot, ox, 0, pw, ph); glass(c, 0, 0, pw, ph, (20 + 10 * e) * sc, shot, ox, 0, lk);
  {
    Bitmap im(pw, ph, pw * 4, PixelFormat32bppPARGB, (BYTE *)c.bits); Graphics g(&im);
    g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(sc, sc);
    bool flash = flashEnd > GetTickCount64(); int l = left(); wchar_t tm[40], bt[24] = L"", dt[80], s[80], cd[16];
    if (flash) { GraphicsPath p; rr(p, 1.5f, 1.5f, w - 3, h - 3, 18.5f + 10 * e); Pen q(lk.accent, 3); g.DrawPath(&q, &p); }
    SYSTEMTIME t; GetLocalTime(&t); GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &t, 0, tm, 40);
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &t, L"dddd, d MMMM", dt, 80, 0);
    SYSTEM_POWER_STATUS ps = {}; GetSystemPowerStatus(&ps);
    if (ps.BatteryLifePercent <= 100 && !(ps.BatteryFlag & 128)) swprintf(bt, 24, L"%d%%%ls", ps.BatteryLifePercent, ps.ACLineStatus == 1 ? L" +" : L"");
    swprintf(cd, 16, L"%d:%02d", l / 60, l % 60);
    if (e < .5f) {
      text(g, flash ? L"Focus done" : tm, 14, FontStyleBold, lk.ink, RectF(18, 0, 120, h), StringAlignmentNear);
      text(g, l ? cd : bt, 14, FontStyleBold, l ? lk.accent : lk.dim, RectF(w - 98, 0, 80, h), StringAlignmentFar);
    } else {
      text(g, tm, 30, FontStyleBold, lk.ink, RectF(16, 12, 220, 42), StringAlignmentNear);
      text(g, dt, 14, 0, lk.dim, RectF(18, 54, 230, 24), StringAlignmentNear);
      MEMORYSTATUSEX ms = {}; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms);
      if (*bt) { swprintf(s, 80, L"Battery %ls", bt); text(g, s, 14, 0, lk.dim, RectF(w - 180, 20, 162, 22), StringAlignmentFar); }
      swprintf(s, 80, L"RAM %lu%%", ms.dwMemoryLoad); text(g, s, 14, 0, lk.dim, RectF(w - 180, 44, 162, 22), StringAlignmentFar);
      for (int i = 0; i < 5; i++) {
        const Btn &b = B[i]; GraphicsPath q; rr(q, b.x, b.y, b.w, b.h, 19.9f); Color in = lk.ink;
        SolidBrush f(i == 3 ? lk.accent : Color(i == hot ? 90 : 42, in.GetR(), in.GetG(), in.GetB())), ic(in); g.FillPath(&f, &q);
        if (i == 3 && i == hot) { Pen o(in, 2); g.DrawPath(&o, &q); }
        float x = b.x + b.w / 2, y = b.y + b.h / 2;
        if (i == 0) { PointF a[] = {{x+6,y-7},{x+6,y+7},{x-4,y}}; g.FillPolygon(&ic, a, 3); g.FillRectangle(&ic, x-7, y-7, 2.5f, 14.f); }
        if (i == 2) { PointF a[] = {{x-6,y-7},{x-6,y+7},{x+4,y}}; g.FillPolygon(&ic, a, 3); g.FillRectangle(&ic, x+4.5f, y-7, 2.5f, 14.f); }
        if (i == 1) { PointF a[] = {{x-9,y-7},{x-9,y+7},{x+1,y}}; g.FillPolygon(&ic, a, 3); g.FillRectangle(&ic, x+3, y-7, 2.5f, 14.f); g.FillRectangle(&ic, x+7.5f, y-7, 2.5f, 14.f); }
        if (i == 3) { if (l) swprintf(s, 80, L"Stop  %ls", cd); else wcscpy(s, L"Focus 25 min"); text(g, s, 14, FontStyleBold, lk.onAccent, RectF(b.x, b.y, b.w, b.h), StringAlignmentCenter); }
        if (i == 4) { Pen o(in, 2); g.DrawLine(&o, x-5, y-5, x+5, y+5); g.DrawLine(&o, x+5, y-5, x-5, y+5); }
      }
    }
  }
  POINT p = at(); push(islandW, p.x - px(W1) / 2 + ox, p.y, c);
}
// Sleep for as long as nothing on it can change.
static void next() {
  SYSTEMTIME t; GetLocalTime(&t); SetTimer(islandW, 1, focusEnd || flashEnd ? 1000 : (60 - t.wSecond) * 1000 + 50, 0);
}
void focus_toggle() {
  bool start = !focusing(); focusEnd = start ? GetTickCount64() + 25 * 60 * 1000 : 0; flashEnd = 0;
  if (!islandW) { if (start) island_toggle(); return; }
  island_draw(); next(); if (!start) dog_focus_end(false);
}
static void key(WORD k) { INPUT i[2] = {}; i[0].type = i[1].type = INPUT_KEYBOARD; i[0].ki.wVk = i[1].ki.wVk = k; i[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, i, sizeof(INPUT)); }
static int hit(LPARAM l) {
  if (open_ < .9f) return -1;
  float x = (short)LOWORD(l) / sc, y = (short)HIWORD(l) / sc;
  for (int i = 0; i < 5; i++) if (x >= B[i].x && x < B[i].x + B[i].w && y >= B[i].y && y < B[i].y + B[i].h) return i;
  return -1;
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
  case WM_MOUSEMOVE: {
    if (!track) { TRACKMOUSEEVENT e = {sizeof e, TME_LEAVE, w, 0}; track = TrackMouseEvent(&e); }
    if (!want) { want = true; if (open_ <= 0) see(false); SetTimer(w, 2, 15, 0); }
    int h = hit(b); if (h != hot) { hot = h; island_draw(); } return 0; }
  case WM_MOUSELEAVE: track = want = false; hot = -1; SetTimer(w, 2, 15, 0); return 0;
  case WM_LBUTTONUP: switch (hit(b)) {
    case 0: key(VK_MEDIA_PREV_TRACK); break; case 1: key(VK_MEDIA_PLAY_PAUSE); break; case 2: key(VK_MEDIA_NEXT_TRACK); break;
    case 3: focus_toggle(); break;
    case 4: island_toggle(); closed(); } return 0;
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_TIMER:
    if (a == 2) { open_ += want ? .09f : -.09f; if (open_ >= 1 || open_ <= 0) { open_ = open_ >= 1 ? 1 : 0; KillTimer(w, 2); } island_draw(); return 0; }
    if (focusEnd && !left()) { focusEnd = 0; flashEnd = GetTickCount64() + 10000; MessageBeep(MB_ICONINFORMATION); dog_focus_end(true); }
    if (flashEnd && flashEnd <= GetTickCount64()) flashEnd = 0;
    island_draw(); next(); return 0;
  case WM_SETTINGCHANGE: if (a != SPI_SETDESKWALLPAPER) break; // fall through
  case WM_DISPLAYCHANGE: SetTimer(w, 3, 1500, [](HWND h, UINT, UINT_PTR i, DWORD) { KillTimer(h, i); see(false); island_draw(); }); return 0;
  case WM_POWERBROADCAST: case WM_TIMECHANGE: island_draw(); next(); return TRUE;
  }
  return DefWindowProcW(w, m, a, b);
}
void island_toggle() {
  if (islandW) { DestroyWindow(islandW); islandW = 0; focusEnd = flashEnd = 0; free(shot.p); shot.p = 0; return; }
  open_ = 0; want = track = false; hot = -1; see(true);
  islandW = layer(L"ShubhSetupIsland", proc, L"Island"); if (!islandW) return;
  island_draw(); if (!hidden) ShowWindow(islandW, SW_SHOWNOACTIVATE);
  next();
}
