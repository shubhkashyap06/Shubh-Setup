// The island as a glass pill at the top of the screen. Hover to expand. Its other shape is in notch.cpp.
#include "live.h"
#include "notch.h"
#include "draw.h"
#include "plan.h"
static const float W0 = 216, H0 = 40, W1 = 384, H1 = 156;
HWND islandW; static bool black; static Shot shot; static Look lk; static float open_ = 0; static bool want = false, track = false;
static int hot = -1; static ULONGLONG flashEnd = 0;
struct Btn { float x, y, w, h; };
static const Btn B[] = {{16,102,46,40},{68,102,46,40},{120,102,46,40},{172,102,150,40},{328,102,40,40}};
static POINT at() { RECT a; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); return {(a.left + a.right) / 2, a.top + px(8)}; }
static void see(bool force) { POINT p = at(); grab(shot, p.x - px(W1) / 2, p.y, px(W1), px(H1), force); }

void island_draw() {
  if (!islandW || hidden) return;
  if (black) { notch_draw(); return; }
  float e = open_ * open_ * (3 - 2 * open_), w = W0 + (W1 - W0) * e, h = H0 + (H1 - H0) * e; int pw = px(w), ph = px(h), ox = px(W1) / 2 - pw / 2;
  Canvas c(pw, ph); if (!c.bits) return;
  lk = look(shot, ox, 0, pw, ph); glass(c, 0, 0, pw, ph, (20 + 10 * e) * sc, shot, ox, 0, lk);
  {
    Brush_ br(c, sc, 0, 0); Ink k = {c.bits, pw, ph, sc, 0, 0, &br.g}; const Hue ink = of(lk.ink), sub = al(ink, .72f), fill = al(ink, .15f), blue = lk.light ? 0xff5653dd : 0xff8280ff; const Hue white = 0xffffffff;
    bool flash = flashEnd > GetTickCount64(); int l = focus_left(); wchar_t tm[40], bt[24] = L"", dt[80], s[80], cd[16];
    if (flash) frame(k, 1, 1, w - 2, h - 2, 19 + 10 * e, 2.5f, blue);
    SYSTEMTIME t; GetLocalTime(&t); GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &t, 0, tm, 40);
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &t, L"dddd, d MMMM", dt, 80, 0);
    SYSTEM_POWER_STATUS ps = {}; GetSystemPowerStatus(&ps); const wchar_t *cell = ps.ACLineStatus == 1 ? IC_BATTERY_CHARGING : IC_BATTERY_HIGH; Hue power = ps.ACLineStatus == 1 ? 0xff33d463 : ps.BatteryLifePercent <= 20 ? 0xffff5d55 : ink;
    if (ps.BatteryLifePercent <= 100 && !(ps.BatteryFlag & 128)) swprintf(bt, 24, L"%d%%", ps.BatteryLifePercent);
    if (l >= 3600) swprintf(cd, 16, L"%d:%02d:%02d", l / 3600, l / 60 % 60, l % 60); else swprintf(cd, 16, L"%d:%02d", l / 60, l % 60);
    auto right = [&](const wchar_t *sign, const wchar_t *v, Hue c, Hue vc, float base) { float n = say(k, v, SEMI, 14, vc, w - 118, base, 100, RIGHT); icon(k, sign, 18, c, w - 18 - n - 14, base - 5); };
    if (e < .5f) {
      say(k, flash ? L"Focus done" : tm, SEMI, 14.5f, ink, 18, h / 2 + 5.2f, 110); if (l) right(IC_TIMER, cd, blue, blue, h / 2 + 5.2f); else if (*bt) right(cell, bt, power, sub, h / 2 + 5.2f);
    } else {
      say(k, tm, BIG, 33, ink, 18, 48); say(k, dt, TEXT, 14.5f, sub, 19, 73); if (*bt) right(cell, bt, power, ink, 38);
      MEMORYSTATUSEX ms = {}; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms); swprintf(s, 80, L"%lu%%", ms.dwMemoryLoad); right(IC_MEMORY, s, sub, sub, *bt ? 64 : 48);
      static const wchar_t *I[] = {IC_SKIP_BACK, IC_PLAY_PAUSE, IC_SKIP_FORWARD, nullptr, IB_X};
      for (int i = 0; i < 5; i++) { const Btn &b = B[i]; float x = b.x + b.w / 2, y = b.y + b.h / 2; bool o = i == hot;
        if (i != 3) { box(k, b.x, b.y, b.w, b.h, b.h / 2, o ? al(ink, .3f) : fill); icon(k, I[i], i == 4 ? 15 : 19, ink, x, y); continue; }
        box(k, b.x, b.y, b.w, b.h, b.h / 2, o ? 0xff8d8bff : 0xff7573ff, o ? 0xffae79ff : 0xff9b63f5); if (l) swprintf(s, 80, L"Stop  %ls", cd); else wcscpy(s, L"Focus 25 min"); float n = wide(k, s, SEMI, 14); icon(k, l ? IC_STOP : IC_TIMER, 17, white, x - n / 2 - 2, y); say(k, s, SEMI, 14, white, x - n / 2 + 11, y + 5); }
    }
  }
  POINT p = at(); push(islandW, p.x - px(W1) / 2 + ox, p.y, c);
}
// Sleep for as long as nothing on it can change.
static void next() {
  SYSTEMTIME t; GetLocalTime(&t); SetTimer(islandW, 1, flashEnd ? 1000 : (60 - t.wSecond) * 1000 + 50, 0);
}
void island_flash() { if (islandW && black) notch_flash(); else if (islandW) { flashEnd = GetTickCount64() + 10000; next(); } }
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
    case 3: flashEnd = 0; focus_toggle(); break;
    case 4: island_toggle(); closed(); } return 0;
  case WM_RBUTTONUP: island_menu(w); return 0;
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_TIMER:
    if (a == 2) { open_ += want ? .09f : -.09f; if (open_ >= 1 || open_ <= 0) { open_ = open_ >= 1 ? 1 : 0; KillTimer(w, 2); } island_draw(); return 0; }
    if (flashEnd && flashEnd <= GetTickCount64()) flashEnd = 0;
    island_draw(); next(); return 0;
  case WM_SETTINGCHANGE: if (a != SPI_SETDESKWALLPAPER) break; // fall through
  case WM_DISPLAYCHANGE: SetTimer(w, 3, 1500, [](HWND h, UINT, UINT_PTR i, DWORD) { KillTimer(h, i); see(false); island_draw(); }); return 0;
  case WM_POWERBROADCAST: case WM_TIMECHANGE: island_draw(); next(); return TRUE;
  }
  return DefWindowProcW(w, m, a, b);
}
void island_toggle() {
  if (islandW && black) { notch_close(); return; }
  if (islandW) { DestroyWindow(islandW); islandW = 0; flashEnd = 0; free(shot.p); shot.p = 0; return; }
  if ((black = notch_wanted())) { notch_open(); return; }
  open_ = 0; want = track = false; hot = -1; see(true);
  islandW = layer(L"ShubhSetupIsland", proc, L"Island"); if (!islandW) return;
  island_draw(); if (!hidden) ShowWindow(islandW, SW_SHOWNOACTIVATE);
  next();
}
