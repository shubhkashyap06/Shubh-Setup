// The island: a small pill at the top of the screen. It exists only while it is open.
// Hover to expand. Ctrl+Alt+I (a normal Start menu shortcut) opens it, and closes it again.
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <objidl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <shellapi.h>
#include <stdio.h>
using namespace Gdiplus;

static const wchar_t *CLS = L"ShubhSetupIsland";
static const float W0 = 216, H0 = 36, W1 = 380, H1 = 150;
static HWND wnd; static float sc = 1, open_ = 0; static bool want = false, track = false;
static int hot = -1; static ULONGLONG focusEnd = 0, flashEnd = 0;
struct Btn { float x, y, w, h; };
static const Btn B[] = {{20,98,44,36},{70,98,44,36},{120,98,44,36},{180,98,132,36},{324,98,36,36}};

static void rr(GraphicsPath &p, float x, float y, float w, float h, float r) {
  float d = r * 2; p.AddArc(x, y, d, d, 180, 90); p.AddArc(x + w - d, y, d, d, 270, 90);
  p.AddArc(x + w - d, y + h - d, d, d, 0, 90); p.AddArc(x, y + h - d, d, d, 90, 90); p.CloseFigure();
}
static float mix(float a, float b) { return a + (b - a) * open_; }
static void txt(Graphics &g, const wchar_t *s, float size, int style, Color c, RectF r, StringAlignment al) {
  FontFamily ff(L"Segoe UI"); const FontFamily *f = ff.IsAvailable() ? &ff : FontFamily::GenericSansSerif();
  Font fo(f, size, style, UnitPixel); StringFormat sf(StringFormatFlagsNoWrap);
  sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentCenter); SolidBrush b(c); g.DrawString(s, -1, &fo, r, &sf, &b);
}
static int left() { ULONGLONG n = GetTickCount64(); return focusEnd > n ? (int)((focusEnd - n + 999) / 1000) : 0; }
static int px(float v) { return (int)(v * sc + .5f); }

static void draw() {
  float w = mix(W0, W1), h = mix(H0, H1); int pw = px(w), ph = px(h);
  BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = pw; bi.bmiHeader.biHeight = -ph;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void *bits;
  HDC sd = GetDC(0), dc = CreateCompatibleDC(sd); HBITMAP bm = CreateDIBSection(dc, &bi, 0, &bits, 0, 0);
  if (!bm) { DeleteDC(dc); ReleaseDC(0, sd); return; }
  HGDIOBJ ob = SelectObject(dc, bm);
  {
    Bitmap im(pw, ph, pw * 4, PixelFormat32bppPARGB, (BYTE *)bits); Graphics g(&im);
    g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(sc, sc);
    GraphicsPath p; rr(p, .5f, .5f, w - 1, h - 1, mix(17.5f, 26)); SolidBrush bg(Color(255, 12, 12, 14)); g.FillPath(&bg, &p);
    bool flash = flashEnd > GetTickCount64();
    Pen edge(flash ? Color(255, 80, 200, 140) : Color(60, 255, 255, 255), flash ? 2.f : 1.f); g.DrawPath(&edge, &p);
    SYSTEMTIME t; GetLocalTime(&t); wchar_t tm[40], bt[24] = L"", dt[80], s[80];
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &t, 0, tm, 40);
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &t, L"dddd, d MMMM", dt, 80, 0);
    SYSTEM_POWER_STATUS ps = {}; GetSystemPowerStatus(&ps);
    if (ps.BatteryLifePercent <= 100 && !(ps.BatteryFlag & 128)) swprintf(bt, 24, L"%d%%%ls", ps.BatteryLifePercent, ps.ACLineStatus == 1 ? L" +" : L"");
    Color wh(255, 245, 245, 247), dim(255, 160, 160, 168), grn(255, 80, 200, 140); int l = left();
    wchar_t cd[16]; swprintf(cd, 16, L"%d:%02d", l / 60, l % 60);
    if (open_ < .5f) {
      txt(g, flash ? L"Focus done" : tm, 14, FontStyleBold, flash ? grn : wh, RectF(16, 0, 110, H0), StringAlignmentNear);
      txt(g, l ? cd : bt, 13, 0, l ? grn : dim, RectF(w - 100, 0, 84, H0), StringAlignmentFar);
    } else {
      txt(g, tm, 28, FontStyleBold, wh, RectF(18, 12, 200, 40), StringAlignmentNear);
      txt(g, dt, 13, 0, dim, RectF(20, 52, 220, 22), StringAlignmentNear);
      MEMORYSTATUSEX ms = {}; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms);
      if (*bt) { swprintf(s, 80, L"Battery %ls", bt); txt(g, s, 13, 0, dim, RectF(w - 180, 18, 160, 22), StringAlignmentFar); }
      swprintf(s, 80, L"RAM %lu%%", ms.dwMemoryLoad); txt(g, s, 13, 0, dim, RectF(w - 180, 40, 160, 22), StringAlignmentFar);
      for (int i = 0; i < 5; i++) {
        const Btn &b = B[i]; GraphicsPath q; rr(q, b.x, b.y, b.w, b.h, 12);
        SolidBrush f(i == hot ? Color(255, 62, 62, 68) : Color(255, 36, 36, 40)), ic(wh); g.FillPath(&f, &q);
        float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
        if (i == 0) { PointF a[] = {{cx+6,cy-7},{cx+6,cy+7},{cx-4,cy}}; g.FillPolygon(&ic, a, 3); g.FillRectangle(&ic, cx-7, cy-7, 2.5f, 14.f); }
        if (i == 2) { PointF a[] = {{cx-6,cy-7},{cx-6,cy+7},{cx+4,cy}}; g.FillPolygon(&ic, a, 3); g.FillRectangle(&ic, cx+4.5f, cy-7, 2.5f, 14.f); }
        if (i == 1) { PointF a[] = {{cx-9,cy-7},{cx-9,cy+7},{cx+1,cy}}; g.FillPolygon(&ic, a, 3); g.FillRectangle(&ic, cx+3, cy-7, 2.5f, 14.f); g.FillRectangle(&ic, cx+7.5f, cy-7, 2.5f, 14.f); }
        if (i == 3) { if (l) swprintf(s, 80, L"Stop  %ls", cd); else wcscpy(s, L"Focus 25 min"); txt(g, s, 14, FontStyleBold, l ? grn : wh, RectF(b.x, b.y, b.w, b.h), StringAlignmentCenter); }
        if (i == 4) { Pen x(wh, 2); g.DrawLine(&x, cx-5, cy-5, cx+5, cy+5); g.DrawLine(&x, cx+5, cy-5, cx-5, cy+5); }
      }
    }
  }
  RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
  POINT at = {wa.left + (wa.right - wa.left - pw) / 2, wa.top + px(8)}, z = {0, 0}; SIZE si = {pw, ph};
  BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA}; UpdateLayeredWindow(wnd, sd, &at, &si, dc, &z, 0, &bf, ULW_ALPHA);
  SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc); ReleaseDC(0, sd);
}
// Sleep for as long as nothing on it can change.
static void next() {
  SYSTEMTIME t; GetLocalTime(&t);
  SetTimer(wnd, 1, focusEnd || flashEnd ? 1000 : (60 - t.wSecond) * 1000 + 50, 0);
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
    if (!want) { want = true; SetTimer(w, 2, 15, 0); }
    int h = hit(b); if (h != hot) { hot = h; draw(); } return 0; }
  case WM_MOUSELEAVE: track = want = false; hot = -1; SetTimer(w, 2, 15, 0); return 0;
  case WM_LBUTTONUP: switch (hit(b)) {
    case 0: key(VK_MEDIA_PREV_TRACK); break; case 1: key(VK_MEDIA_PLAY_PAUSE); break; case 2: key(VK_MEDIA_NEXT_TRACK); break;
    case 3: focusEnd = focusEnd ? 0 : GetTickCount64() + 25 * 60 * 1000; flashEnd = 0; draw(); next(); break;
    case 4: DestroyWindow(w); } return 0;
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_TIMER:
    if (a == 2) { open_ += want ? .1f : -.1f; if (open_ >= 1 || open_ <= 0) { open_ = open_ >= 1 ? 1 : 0; KillTimer(w, 2); } draw(); return 0; }
    if (focusEnd && !left()) { focusEnd = 0; flashEnd = GetTickCount64() + 10000; MessageBeep(MB_ICONINFORMATION); }
    if (flashEnd && flashEnd <= GetTickCount64()) flashEnd = 0;
    draw(); next(); return 0;
  case WM_POWERBROADCAST: case WM_DISPLAYCHANGE: case WM_TIMECHANGE: draw(); next(); return TRUE;
  case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
extern "C" void island_close(void) { HWND w = FindWindowW(CLS, 0); if (w) SendMessageTimeoutW(w, WM_CLOSE, 0, 0, SMTO_ABORTIFHUNG, 2000, 0); }
extern "C" int island(HINSTANCE h) {
  if (FindWindowW(CLS, 0)) { island_close(); return 0; }
  GdiplusStartupInput in; ULONG_PTR tk; if (GdiplusStartup(&tk, &in, 0) != Ok) return 1;
  HDC d = GetDC(0); sc = GetDeviceCaps(d, LOGPIXELSY) / 96.f; ReleaseDC(0, d);
  WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = h; c.lpszClassName = CLS; c.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&c);
  wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, CLS, L"Island", WS_POPUP, 0, 0, 10, 10, 0, 0, h, 0);
  if (!wnd) return 1;
  draw(); ShowWindow(wnd, SW_SHOWNOACTIVATE); next(); MSG m;
  while (GetMessageW(&m, 0, 0, 0) > 0) DispatchMessageW(&m);
  GdiplusShutdown(tk); return 0;
}
