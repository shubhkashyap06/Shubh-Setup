// The host of the island and the dog, and the liquid glass they use.
#include "live.h"
#include "engine.h"
#include <dwmapi.h>
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x11
#endif
static const wchar_t *CLS = L"ShubhSetupLive";
HINSTANCE inst; float sc = 1; bool hidden = false;
static HWND host;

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
        memcpy(n, c.bits, w * h * 4); int rad = max(1, px(4));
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
Color hsl(float h, float s, float l, BYTE a) {
  h = fmodf(h + 720, 360) / 30; float q = s * min(l, 1 - l);
  auto f = [&](float n) { float k = fmodf(n + h, 12); return (BYTE)(255 * (l - q * max(-1.f, min(min(k - 3, 9 - k), 1.f)))); };
  return Color(a, f(0), f(8), f(4));
}
Look look(const Shot &s, int x, int y, int w, int h) {
  double r = 0, g = 0, b = 0; int n = 0;
  if (s.p) for (int j = max(0, y); j < min(s.h, y + h); j += 3) for (int i = max(0, x); i < min(s.w, x + w); i += 3) { DWORD v = s.p[j * s.w + i]; r += v >> 16 & 255; g += v >> 8 & 255; b += v & 255; n++; }
  if (n) { r /= n; g /= n; b /= n; }
  double mx = max(r, max(g, b)), d = mx - min(r, min(g, b)); Look l;
  l.hue = d < 6 ? 225 : (float)((mx == r ? fmod((g - b) / d + 6, 6) : mx == g ? (b - r) / d + 2 : (r - g) / d + 4) * 60);
  l.sat = d < 14 ? .3f : .75f; l.light = .299 * r + .587 * g + .114 * b > 140;
  l.ink = l.light ? Color(255, 14, 18, 32) : Color(255, 255, 255, 255); l.dim = l.light ? Color(255, 48, 54, 74) : Color(255, 222, 226, 240);
  l.accent = l.light ? hsl(l.hue, l.sat, .28f) : hsl(l.hue, l.sat, .8f); l.onAccent = l.light ? Color(255, 255, 255, 255) : Color(255, 14, 18, 32);
  return l;
}
// A rounded pane. Near its edge it looks further inwards, which bends the picture like a lens does.
void glass(Canvas &c, int x, int y, int w, int h, float r, const Shot &s, int sx, int sy, const Look &l, float strong) {
  if (!c.bits || !s.p) return;
  const float E = 17 * sc, bend = 40 * sc, mix = strong > 0 ? strong : l.light ? .46f : .42f, tint = l.light ? 255.f : 10.f, line = 1.6f * sc;
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
    float ax = i + .5f - w / 2.f, ay = j + .5f - h / 2.f, qx = fabsf(ax) - w / 2.f + r, qy = fabsf(ay) - h / 2.f + r, d, nx = 0, ny = 0;
    if (qx > 0 && qy > 0) { float m = sqrtf(qx * qx + qy * qy); d = r - m; nx = qx / m * (ax < 0 ? -1 : 1); ny = qy / m * (ay < 0 ? -1 : 1); }
    else if (qx > qy) { d = r - qx; nx = ax < 0 ? -1 : 1; } else { d = r - qy; ny = ay < 0 ? -1 : 1; }
    if (d <= 0) continue;
    float v = d < E ? (1 - d / E) * (1 - d / E) : 0;
    int gx = min(s.w - 1, max(0, (int)(x + sx + i - nx * v * bend))), gy = min(s.h - 1, max(0, (int)(y + sy + j - ny * v * bend)));
    DWORD p = s.p[gy * s.w + gx], o = 0; float rim = d < line ? (.2f + .55f * fabsf(nx * .5f + ny * .86f)) * (1 - d / line * .7f) : 0, a = min(1.f, d);
    for (int k = 0; k < 3; k++) { float z = (p >> (8 * k) & 255) * (1 - mix) + tint * mix; if (!l.light) z *= 1 + v * .3f; z = min(255.f, z); z += (255 - z) * rim; o |= (DWORD)(z * a) << (8 * k); }
    c.bits[(y + j) * c.w + x + i] = o | (DWORD)(a * 255) << 24;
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
void closed() { if (!islandW && !dogW && host) DestroyWindow(host); }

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
static void CALLBACK front(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) { hide(full()); }
static void toggle(int mode) { if (mode & 1) island_toggle(); if (mode & 2) dog_toggle(); closed(); }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  APPBARDATA d = {sizeof d, w, WM_APP + 1};
  switch (m) {
  case WM_CREATE: SHAppBarMessage(ABM_NEW, &d); return 0;           // only to be told about full-screen programs
  case WM_APP: toggle((int)a); return 0;
  case WM_APP + 2: dog_tell((int)a); return 0;
  case WM_APP + 1: if (a == ABN_FULLSCREENAPP) hide(b != 0); return 0;
  case WM_CLOSE: if (islandW) island_toggle(); dog_close(); closed(); return 0;
  case WM_DESTROY: SHAppBarMessage(ABM_REMOVE, &d); host = 0; PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
extern "C" void live_close(void) { HWND w = FindWindowW(CLS, 0); if (w) SendMessageTimeoutW(w, WM_CLOSE, 0, 0, SMTO_ABORTIFHUNG, 2000, 0); }
// mode: 1 the island, 2 the dog. Each call opens it, or closes it if it is open. due: a reminder for the dog to bring.
extern "C" int live(HINSTANCE h, int mode, int due) {
  HWND w = FindWindowW(CLS, 0); if (w) { PostMessageW(w, due ? WM_APP + 2 : WM_APP, due ? due : mode, 0); return 0; }
  inst = h; GdiplusStartupInput in; ULONG_PTR tk; if (GdiplusStartup(&tk, &in, 0) != Ok) return 1;
  HDC d = GetDC(0); sc = GetDeviceCaps(d, LOGPIXELSY) / 96.f; ReleaseDC(0, d); srand(GetTickCount());
  WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = h; c.lpszClassName = CLS; RegisterClassW(&c);
  host = CreateWindowExW(WS_EX_TOOLWINDOW, CLS, L"Shubh Setup", WS_POPUP, 0, 0, 0, 0, 0, 0, h, 0); if (!host) return 1;
  HWINEVENTHOOK k = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, 0, front, 0, 0, WINEVENT_OUTOFCONTEXT);
  if (due) dog_tell(due); else toggle(mode);
  MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) DispatchMessageW(&m);
  if (k) UnhookWinEvent(k);
  GdiplusShutdown(tk); return 0;
}
