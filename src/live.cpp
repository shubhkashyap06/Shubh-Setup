// The host of the island, the dog and the widgets, and the liquid glass they use.
#include "live.h"
#include "engine.h"
#include "plan.h"
#include "sync.h"
#include "widgets.h"
#include <shlobj.h>
#include <dwmapi.h>
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x11
#endif
static const wchar_t *CLS = L"ShubhSetupLive";
HINSTANCE inst; float sc = 1; bool hidden = false;
HWND liveHost;
void *operator new(size_t n) { return malloc(n); } void operator delete(void *p) noexcept { free(p); } void operator delete(void *p, size_t) noexcept { free(p); } // the usual ones bring 100 KB along

Canvas::Canvas(int w_, int h_) : w(w_), h(h_), bm(0), old(0), bits(0) {
  BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
  dc = CreateCompatibleDC(0); bm = CreateDIBSection(dc, &bi, 0, (void **)&bits, 0, 0); if (bm) old = SelectObject(dc, bm);
}
Canvas::~Canvas() { if (bm) { SelectObject(dc, old); DeleteObject(bm); } DeleteDC(dc); }

static void blur_line(DWORD *p, int n, int step, int r, DWORD *t) {
  int a[3] = {}, c = 2 * r + 1; auto at = [&](int i) { return p[(i < 0 ? 0 : i >= n ? n - 1 : i) * step]; };
  for (int i = -r; i <= r; i++) { DWORD v = at(i); for (int k = 0; k < 3; k++) a[k] += v >> (8 * k) & 255; }
  for (int i = 0; i < n; i++) {
    t[i] = (DWORD)(a[0] / c) | (DWORD)(a[1] / c) << 8 | (DWORD)(a[2] / c) << 16;
    DWORD in = at(i + r + 1), out = at(i - r); for (int k = 0; k < 3; k++) a[k] += (int)(in >> (8 * k) & 255) - (int)(out >> (8 * k) & 255);
  }
  for (int i = 0; i < n; i++) p[i * step] = t[i];
}
// Copy what is behind our own windows. They are left out of the copy for that moment only, so the
// user's own screenshots still show them. The pixels stay in memory and are never saved or sent.
bool grab(Shot &s, int x, int y, int w, int h, bool force) {
  HWND own[] = {islandW, dogW, menuW, sayW}; bool ok = true, any = false; RECT q = {x, y, x + w, y + h}, r, o;
  for (HWND k : own) if (k && IsWindowVisible(k) && GetWindowRect(k, &r) && IntersectRect(&o, &r, &q)) { any = true; ok &= SetWindowDisplayAffinity(k, WDA_EXCLUDEFROMCAPTURE) != 0; }
  if (any && ok) { DwmFlush(); DwmFlush(); }
  bool did = false;
  if (ok || force || !s.p) {
    Canvas c(w, h); HDC sd = GetDC(0);
    if (c.bits && BitBlt(c.dc, 0, 0, w, h, sd, x, y, SRCCOPY)) {
      GdiFlush(); DWORD *n = (DWORD *)malloc(w * h * 4), *t = (DWORD *)malloc(max(w, h) * 4);
      if (n && t) {
        memcpy(n, c.bits, w * h * 4); int rad = max(1, px(8));
        for (int k = 0; k < 2; k++) { for (int j = 0; j < h; j++) blur_line(n + j * w, w, 1, rad, t); for (int i = 0; i < w; i++) blur_line(n + i, h, w, rad, t); }
        free(s.p); s.p = n; s.w = w; s.h = h; did = true;
      } else free(n);
      free(t);
    }
    ReleaseDC(0, sd);
  }
  for (HWND k : own) if (k) SetWindowDisplayAffinity(k, WDA_NONE);
  return did;
}
// The wallpaper, a quarter of the size and blurred. Read from the picture itself, because other windows may cover it.
static DWORD *wall = nullptr; static int wallW, wallH; static const int WQ = 4;
void wall_free() { free(wall); wall = nullptr; }
void wall_load() {
  int W = GetSystemMetrics(SM_CXSCREEN), H = GetSystemMetrics(SM_CYSCREEN); wchar_t f[2][MAX_PATH + 60] = {}, st[8] = L"10", ti[4] = L"0"; DWORD n = sizeof st, k = GetSysColor(COLOR_DESKTOP); wall_free(); wallW = W / WQ + 1; wallH = H / WQ + 1;
  SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, f[0], 0); RegGetValueW(HKEY_CURRENT_USER, L"Control Panel\\Desktop", L"WallpaperStyle", RRF_RT_REG_SZ, 0, st, &n); n = sizeof ti; RegGetValueW(HKEY_CURRENT_USER, L"Control Panel\\Desktop", L"TileWallpaper", RRF_RT_REG_SZ, 0, ti, &n);
  if (*f[0] && SUCCEEDED(SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, f[1]))) wcscat(f[1], L"\\Microsoft\\Windows\\Themes\\TranscodedWallpaper"); // Windows' own copy, when the picture has a format we cannot read
  Canvas c(wallW, wallH); if (!c.bits) return;
  { Bitmap im(c.w, c.h, c.w * 4, PixelFormat32bppPARGB, (BYTE *)c.bits); Graphics g(&im); g.Clear(Color(255, GetRValue(k), GetGValue(k), GetBValue(k))); g.SetInterpolationMode(InterpolationModeHighQualityBilinear); g.SetPixelOffsetMode(PixelOffsetModeHalf);
    for (int i = 0; i < 2; i++) if (*f[i]) {
      Bitmap p(f[i]); if (p.GetLastStatus() != Ok || !p.GetWidth() || !p.GetHeight()) continue;
      float w = (float)p.GetWidth(), h = (float)p.GetHeight(), a = W / w, b = H / h, s = *st == '6' ? min(a, b) : *st == '0' ? 1 : max(a, b); ImageAttributes at; at.SetWrapMode(WrapModeTileFlipXY);
      RectF r((W - w * s) / 2 / WQ, (H - h * s) / 2 / WQ, w * s / WQ, h * s / WQ); if (*st == '2') r = RectF(0, 0, (float)W / WQ, (float)H / WQ);
      if (*st == '0' && *ti == '1') { for (float y = 0; y < H; y += h) for (float x = 0; x < W; x += w) g.DrawImage(&p, RectF(x / WQ, y / WQ, w / WQ, h / WQ), 0, 0, w, h, UnitPixel, &at); } else g.DrawImage(&p, r, 0, 0, w, h, UnitPixel, &at);
      break; } }
  GdiFlush(); wall = (DWORD *)malloc(c.w * c.h * 4); DWORD *t = (DWORD *)malloc(max(c.w, c.h) * 4); if (!wall || !t) { free(t); wall_free(); return; }
  memcpy(wall, c.bits, c.w * c.h * 4); int r = max(1, px(13) / WQ); for (int q = 0; q < 3; q++) { for (int j = 0; j < c.h; j++) blur_line(wall + j * c.w, c.w, 1, r, t); for (int i = 0; i < c.w; i++) blur_line(wall + i, c.h, c.w, r, t); }
  free(t);
}
void wall_cut(Shot &s, int x, int y, int w, int h) {
  s.p = (DWORD *)malloc(w * h * 4); s.w = w; s.h = h; if (!s.p) return;
  DWORD k = GetSysColor(COLOR_DESKTOP); if (!wall) { k = GetRValue(k) << 16 | GetGValue(k) << 8 | GetBValue(k); for (int i = 0; i < w * h; i++) s.p[i] = k; return; }
  for (int j = 0; j < h; j++) { int v = max(0, min((y + j) * (256 / WQ), (wallH - 1) * 256 - 1)), b = v & 255; const DWORD *r = wall + (v >> 8) * wallW;
    for (int i = 0; i < w; i++) { int u = max(0, min((x + i) * (256 / WQ), (wallW - 1) * 256 - 1)), a = u & 255; const DWORD *q = r + (u >> 8); DWORD o = 0;
      for (int c = 0; c < 24; c += 8) o |= (((q[0] >> c & 255) * (256 - a) + (q[1] >> c & 255) * a) * (256 - b) + ((q[wallW] >> c & 255) * (256 - a) + (q[wallW + 1] >> c & 255) * a) * b) >> 16 << c;
      s.p[j * w + i] = o; } }
}
Color hsl(float h, float s, float l, BYTE a) {
  h = fmodf(h + 720, 360) / 30; float q = s * min(l, 1 - l);
  auto f = [&](float n) { float k = fmodf(n + h, 12); return (BYTE)(255 * (l - q * max(-1.f, min(min(k - 3, 9 - k), 1.f)))); };
  return Color(a, f(0), f(8), f(4));
}
Look wall_look() { Shot s; s.p = wall; s.w = wallW; s.h = wallH; Look l = look(s, 0, 0, wall ? wallW : 0, wall ? wallH : 0); if (!wall) { Shot c; wall_cut(c, 0, 0, 8, 8); l = look(c, 0, 0, 8, 8); free(c.p); } return l; }
Look look(const Shot &s, int x, int y, int w, int h, double *bright) {
  double r = 0, g = 0, b = 0; int n = 0;
  if (s.p) for (int j = max(0, y); j < min(s.h, y + h); j += 3) for (int i = max(0, x); i < min(s.w, x + w); i += 3) { DWORD v = s.p[j * s.w + i]; r += v >> 16 & 255; g += v >> 8 & 255; b += v & 255; n++; }
  if (n) { r /= n; g /= n; b /= n; }
  double mx = max(r, max(g, b)), d = mx - min(r, min(g, b)); Look l;
  l.hue = d < 6 ? 225 : (float)((mx == r ? fmod((g - b) / d + 6, 6) : mx == g ? (b - r) / d + 2 : (r - g) / d + 4) * 60);
  l.sat = d < 14 ? .3f : .75f; double m = .299 * r + .587 * g + .114 * b; l.light = m > 140; if (bright) *bright = m;
  l.ink = l.light ? Color(255, 14, 18, 32) : Color(255, 255, 255, 255); l.dim = l.light ? Color(255, 48, 54, 74) : Color(255, 222, 226, 240);
  l.accent = l.light ? hsl(l.hue, l.sat, .28f) : hsl(l.hue, l.sat, .8f); l.onAccent = l.light ? Color(255, 255, 255, 255) : Color(255, 14, 18, 32);
  return l;
}
// A pane of glass. The picture behind it comes through blurred and a little richer. Near the edge it is bent inwards
// like in a lens, and the edge itself catches light from above.
void glass(Canvas &c, int x, int y, int w, int h, float r, const Shot &s, int sx, int sy, const Look &l, float strong) {
  if (!c.bits || !s.p) return;
  const float n = r > min(w, h) / 2.f - 1 ? 2 : 2.5f, E = min(15 * sc, min(w, h) / 3.f), bend = 30 * sc, mix = strong > 0 ? strong : l.light ? .5f : .46f, tint = l.light ? 253.f : 25.f, thin = max(1.f, 1.1f * sc), rich = l.light ? 1.35f : 1.5f;
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
    float ax = i + .5f - w / 2.f, ay = j + .5f - h / 2.f, qx = fabsf(ax) - w / 2.f + r, qy = fabsf(ay) - h / 2.f + r, d, nx = 0, ny = 0;
    if (qx > 0 && qy > 0) { float m = n == 2 ? sqrtf(qx * qx + qy * qy) : powf(powf(qx, n) + powf(qy, n), 1 / n), a = powf(qx, n - 1), b = powf(qy, n - 1), k = max(1e-6f, sqrtf(a * a + b * b)); d = r - m; nx = ax < 0 ? -a / k : a / k; ny = ay < 0 ? -b / k : b / k; }
    else if (qx > qy) { d = r - qx; nx = ax < 0 ? -1 : 1; } else { d = r - qy; ny = ay < 0 ? -1 : 1; }
    float a = min(1.f, d + .5f); if (a <= 0) continue;
    float v = d < E ? (1 - max(0.f, d) / E) * (1 - max(0.f, d) / E) : 0, up = nx * .42f + ny * .9f, edge = d < thin ? 1 - max(0.f, d) / thin * .8f : 0;
    float shine = edge * (up < 0 ? .1f + .5f * -up : .06f + .26f * up) + v * .1f * fabsf(up);
    int gx = min(s.w - 1, max(0, (int)(x + sx + i - nx * v * bend))), gy = min(s.h - 1, max(0, (int)(y + sy + j - ny * v * bend)));
    DWORD p = s.p[gy * s.w + gx], &t = c.bits[(y + j) * c.w + x + i], o = 0; float lum = (p >> 16 & 255) * .3f + (p >> 8 & 255) * .59f + (p & 255) * .11f;
    for (int k = 0; k < 24; k += 8) { float z = max(0.f, min(255.f, lum + ((p >> k & 255) - lum) * rich)); z = z * (1 - mix) + tint * mix; z += (255 - z) * min(1.f, shine); o |= (DWORD)(z * a + (t >> k & 255) * (1 - a)) << k; }
    t = o | (DWORD)(a * 255 + (t >> 24) * (1 - a)) << 24;
  }
}
void push(HWND w, int x, int y, Canvas &c, BYTE alpha) {
  POINT at = {x, y}, z = {0, 0}; SIZE si = {c.w, c.h}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
  UpdateLayeredWindow(w, 0, &at, &si, c.dc, &z, 0, &bf, ULW_ALPHA);
}
void rr(GraphicsPath &p, float x, float y, float w, float h, float r) {
  float d = r * 2; p.AddArc(x, y, d, d, 180, 90); p.AddArc(x + w - d, y, d, d, 270, 90);
  p.AddArc(x + w - d, y + h - d, d, d, 0, 90); p.AddArc(x, y + h - d, d, d, 90, 90); p.CloseFigure();
}
static const FontFamily *family() { static FontFamily *f = new FontFamily(L"Segoe UI"); return f->IsAvailable() ? f : FontFamily::GenericSansSerif(); }
void text(Graphics &g, const wchar_t *s, float size, int style, Color c, RectF r, StringAlignment al, bool wrap) {
  Font fo(family(), size, style, UnitPixel); StringFormat sf(wrap ? 0 : StringFormatFlagsNoWrap);
  sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentCenter); SolidBrush b(c); g.DrawString(s, -1, &fo, r, &sf, &b);
}
float text_width(const wchar_t *s, float size, int style) {
  HDC d = CreateCompatibleDC(0); float w; { Graphics g(d); Font f(family(), size, style, UnitPixel); RectF r; g.MeasureString(s, -1, &f, PointF(0, 0), &r); w = r.Width; } DeleteDC(d); return w;
}
HWND layer(const wchar_t *cls, WNDPROC p, const wchar_t *title) {
  WNDCLASSW c = {}; c.lpfnWndProc = p; c.hInstance = inst; c.lpszClassName = cls; c.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&c);
  return CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cls, title, WS_POPUP, 0, 0, 10, 10, 0, 0, inst, 0);
}
void open_app(const wchar_t *file, const wchar_t *args, const wchar_t *name) {
  wchar_t f[MAX_PATH], m[200]; ExpandEnvironmentStringsW(file, f, MAX_PATH);
  if ((INT_PTR)ShellExecuteW(0, L"open", f, args, 0, SW_SHOWNORMAL) > 32) return;
  swprintf(m, 200, L"%ls could not be opened. Is it installed?", name); MessageBoxW(0, m, L"Shubh Setup", MB_ICONINFORMATION | MB_TOPMOST);
}
void closed() { if (!islandW && !dogW && !widgets_open() && liveHost) DestroyWindow(liveHost); }

// Focus time: one clock for the island, the widgets, the dog and the planner
bool focusing() { return focus_left() > 0; }
void focus_changed() { if (focusing()) SetTimer(liveHost, 1, 1000, 0); island_draw(); widgets_second(); }
void focus_toggle() {
  if (focusing()) { focus_stop(true); dog_focus_end(0); } else { focus_start(25); if (!islandW && !widgets_open()) island_toggle(); }
  focus_changed();
}
static void second() {
  int over = focus_over(); if (over) SetTimer(liveHost, 2, 1500, 0); // an open planner saves it first
  if (over == 1) { MessageBeep(MB_ICONINFORMATION); island_flash(); dog_focus_end(max(1, focus_length() / 60)); }
  if (!focusing()) KillTimer(liveHost, 1);
  island_draw(); widgets_second();
}
static void minutes() { SYSTEMTIME t; GetLocalTime(&t); sync_watch(widgets_open() ? 2 : 0); if (widgets_open()) SetTimer(liveHost, 3, (60 - t.wSecond) * 1000 + 60, 0); else KillTimer(liveHost, 3); }

// Step aside for full-screen games, videos and slides.
static void hide(bool on) {
  if (on == hidden) return;
  hidden = on; if (islandW) { ShowWindow(islandW, on ? SW_HIDE : SW_SHOWNOACTIVATE); if (!on) island_draw(); }
  dog_hidden(on);
}
static bool full() {
  HWND f = GetForegroundWindow(); wchar_t c[64] = L""; RECT r; MONITORINFO m = {sizeof m};
  if (!f || f == GetDesktopWindow() || f == GetShellWindow()) return false;
  GetClassNameW(f, c, 64); if (!wcscmp(c, L"WorkerW") || !wcscmp(c, L"Progman")) return false;
  if (!GetWindowRect(f, &r) || !GetMonitorInfoW(MonitorFromWindow(f, MONITOR_DEFAULTTOPRIMARY), &m)) return false;
  return r.left <= m.rcMonitor.left && r.top <= m.rcMonitor.top && r.right >= m.rcMonitor.right && r.bottom >= m.rcMonitor.bottom;
}
static void CALLBACK front(HWINEVENTHOOK, DWORD, HWND w, LONG, LONG, DWORD, DWORD) { hide(full()); widgets_front(w); }
static void toggle(int mode) { if (mode & 1) island_toggle(); if (mode & 2) dog_toggle(); if (mode & 4) { widgets_toggle(); minutes(); } if (mode & 5) focus_changed(); closed(); }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  APPBARDATA d = {sizeof d, w, WM_APP + 1};
  if (m == plan_message()) { plan_load(); focus_read(); focus_changed(); widgets_plan(); return 0; }
  switch (m) {
  case WM_CREATE: SHAppBarMessage(ABM_NEW, &d); return 0;           // only to be told about full-screen programs
  case WM_APP: toggle((int)a); return 0;
  case WM_APP + 2: dog_tell((int)a); return 0;
  case WM_APP + 3: widgets_choice(); minutes(); closed(); return 0;
  case WM_TIMER: if (a == 1) second(); else if (a == 2) { KillTimer(w, 2); focus_stop(true); } else if (a == 3) { widgets_minute(); minutes(); } return 0;
  case WM_APP + 1: if (a == ABN_FULLSCREENAPP) hide(b != 0); return 0;
  case WM_CLOSE: if (islandW) island_toggle(); dog_close(); widgets_close(); closed(); return 0;
  case WM_DESTROY: SHAppBarMessage(ABM_REMOVE, &d); liveHost = 0; PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
extern "C" void live_close(void) { HWND w = FindWindowW(CLS, 0); if (w && w != liveHost) SendMessageTimeoutW(w, WM_CLOSE, 0, 0, SMTO_ABORTIFHUNG, 2000, 0); }
extern "C" void live_widgets(void) { HWND w = FindWindowW(CLS, 0); if (w) PostMessageW(w, WM_APP + 3, 0, 0); }
// mode: 1 the island, 2 the dog, 4 the widgets. Each call opens it, or closes it if it is open. due: a reminder for the dog to bring.
extern "C" int live(HINSTANCE h, int mode, int due) {
  HWND w = FindWindowW(CLS, 0); if (w) { DWORD id = 0; GetWindowThreadProcessId(w, &id); AllowSetForegroundWindow(id); PostMessageW(w, due ? WM_APP + 2 : WM_APP, due ? due : mode, 0); return 0; }
  inst = h; GdiplusStartupInput in; ULONG_PTR tk; if (GdiplusStartup(&tk, &in, 0) != Ok) return 1;
  HDC d = GetDC(0); sc = GetDeviceCaps(d, LOGPIXELSY) / 96.f; ReleaseDC(0, d); srand(GetTickCount());
  WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = h; c.lpszClassName = CLS; RegisterClassW(&c);
  liveHost = CreateWindowExW(WS_EX_TOOLWINDOW, CLS, L"Shubh Setup", WS_POPUP, 0, 0, 0, 0, 0, 0, h, 0); if (!liveHost) return 1;
  plan_load(); focus_read();
  HWINEVENTHOOK k = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, 0, front, 0, 0, WINEVENT_OUTOFCONTEXT);
  if (due) dog_tell(due); else toggle(mode);
  MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
  if (k) UnhookWinEvent(k);
  sync_finish(6000);
  GdiplusShutdown(tk); return 0;
}
