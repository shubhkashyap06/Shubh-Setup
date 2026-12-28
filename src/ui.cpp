// Drawing for the setup window. The controls stay real Windows buttons, check boxes and radio buttons.
#include "draw.h"
#include "ui.h"
#include <commctrl.h>
static const Hue BACK = 0xff000000 | UI_BACK, CARD = 0xff000000 | UI_CARD, DIM = 0xff000000 | UI_DIM, BLUE = 0xff000000 | UI_BLUE, WHITE = 0xffffffff, GREEN = 0xff32d15f, OVER = 0xff36363b, LINE = 0xff3a3a40;
void ui_start() { static ULONG_PTR t; GdiplusStartupInput in; GdiplusStartup(&t, &in, 0); type_start(); }
struct Sheet { Canvas c; Brush_ b; Ink k; RECT r; Sheet(const RECT &q, float s, Hue back) : c(q.right - q.left, q.bottom - q.top), b(c, s, 0, 0), k{c.bits, c.w, c.h, s, 0, 0, &b.g}, r(q) { if (c.bits) for (int i = 0; i < c.w * c.h; i++) c.bits[i] = back; } void show(HDC d) { BitBlt(d, r.left, r.top, c.w, c.h, c.dc, 0, 0, SRCCOPY); } };
void ui_panel(HDC dc, const RECT &r, float s, bool lit) { Sheet q(r, s, BACK); if (!q.c.bits) return; float w = q.c.w / s, h = q.c.h / s; box(q.k, 0, 0, w, h, 13, CARD); if (lit) frame(q.k, 0, 0, w, h, 13, 2, BLUE); q.show(dc); }
void ui_dog(HDC dc, const RECT &r, float s, int f) {
  Sheet q(r, s, BACK); if (!q.c.bits) return;
  Ink &k = q.k; float w = q.c.w / s, h = q.c.h / s, u = w / 158, e = 27 * u; box(k, 0, 0, w, h, e, 0xff2f93f7, 0xffa9e2ff); disc(k, 128 * u, 34 * u, 15 * u, 0xfffff0b0);
  hill(k, w, h, e, 34 * u, 268 * u, 144 * u, 0xff4fbf73); hill(k, w, h, e, 126 * u, 292 * u, 160 * u, 0xff37a862); int cell = max(1, (int)(w * s * .8f / 36)); gogo_paint(q.c.bits, q.c.w, q.c.h, q.c.w / 2 - 18 * cell, (int)(148 * u * s) - 34 * cell, cell, f, false, 355, true); q.show(dc);
}
void ui_alarm(HDC dc, const RECT &r, float s, const wchar_t *time, const wchar_t *what, const wchar_t *when) {
  Sheet q(r, s, BACK); if (!q.c.bits) return;
  Ink &k = q.k; float w = q.c.w / s, h = q.c.h / s; box(k, 0, 0, w, h, 12, CARD); icon(k, IC_BELL, 16, 0xfff59a0c, 21, h / 2); float a = say(k, time, SEMI, 14.5f, WHITE, 37, h / 2 + 5.2f), b = wide(k, when, TEXT, 12.5f); say(k, when, TEXT, 12.5f, DIM, w - 42 - b, h / 2 + 4.6f); say(k, what, TEXT, 14.5f, 0xffd9d9df, 47 + a, h / 2 + 5.2f, w - 100 - a - b); q.show(dc);
}
void ui_badge(HDC dc, const RECT &r, float s) {
  RECT b = {r.right - (int)(27 * s), r.top + (int)(3 * s), r.right - (int)(3 * s), r.top + (int)(27 * s)}; Sheet q(b, s, BACK); if (!q.c.bits) return;
  GdiFlush(); BitBlt(q.c.dc, 0, 0, q.c.w, q.c.h, dc, b.left, b.top, SRCCOPY); GdiFlush(); for (int i = 0; i < q.c.w * q.c.h; i++) q.c.bits[i] |= 0xff000000; disc(q.k, 12, 12, 10.5f, BACK); disc(q.k, 12, 12, 8.8f, BLUE); icon(q.k, IB_CHECK, 10.5f, WHITE, 12, 12.3f); q.show(dc);
}
void ui_draw(HDC dc, const RECT &r, const wchar_t *t, int kind, UINT st, bool on, float s, int ends, const wchar_t *sign, DWORD colour) {
  Sheet q(r, s, kind == K_CROSS ? CARD : BACK); if (!q.c.bits) return; // a cross sits on a panel
  Ink &k = q.k; float W = q.c.w / s, H = q.c.h / s; bool over = st & (CDIS_HOT | CDIS_SELECTED), focus = st & CDIS_FOCUS;
  if (kind == K_CARD) { // "Title. What it does", with a switch
    float a = ends & END_TOP ? 0 : -20, b = ends & END_BOTTOM ? H : H + 20; box(k, 0, a, W, b - a, 14, over ? OVER : CARD); if (!(ends & END_BOTTOM)) box(k, 52, H - .5f, W - 52, 1, .5f, LINE);
    box(k, 12, H / 2 - 15, 30, 30, 8.5f, mix(colour, WHITE, .14f), colour); icon(k, sign, 18, WHITE, 27, H / 2); wchar_t n[80]; lstrcpynW(n, t, 80); wchar_t *m = wcsstr(n, L". "); if (m) { *m = 0; m += 2; }
    say(k, n, SEMI, 14.5f, WHITE, 53, H / 2 - 2.5f, W - 112); if (m) say(k, m, TEXT, 12.5f, DIM, 53, H / 2 + 15, W - 112); float x = W - 53; box(k, x, H / 2 - 12.5f, 42, 25, 12.5f, on ? GREEN : 0xff47474d); float d = on ? x + 29.5f : x + 12.5f; disc(k, d, H / 2 + .6f, 10.8f, 0x30000000); disc(k, d, H / 2, 10.5f, WHITE); if (focus) frame(k, 1, 1, W - 2, H - 2, 13, 2, BLUE);
  } else if (kind == K_WIDGET) {
    if (over) box(k, 0, 0, W, H, 14, CARD);
    say(k, t, SEMI, 12.5f, on ? WHITE : DIM, 3, H - 9, W - 6, MIDDLE); if (focus) frame(k, 0, 0, W, H, 14, 2, BLUE);
  } else if (kind == K_CROSS) { disc(k, W / 2, H / 2, W / 2 - 3, over || focus ? 0xff55555c : 0xff3b3b41); icon(k, IB_X, 12, over || focus ? WHITE : DIM, W / 2, H / 2); }
  else if (kind == K_CHIP) { // one part of a segmented row
    float a = ends & END_LEFT ? 0 : -20, b = ends & END_RIGHT ? W : W + 20; box(k, a, 0, b - a, H, 11, CARD); if (on) { box(k, 3, 3.6f, W - 6, H - 6, 8.5f, 0x40000000); box(k, 3, 3, W - 6, H - 6, 8.5f, 0xff5d5d64); } else if (over) box(k, 3, 3, W - 6, H - 6, 8.5f, OVER);
    say(k, t, SEMI, 13.5f, on ? WHITE : over ? 0xffd6d6dc : DIM, 2, H / 2 + 4.8f, W - 4, MIDDLE); if (focus) frame(k, 3, 3, W - 6, H - 6, 8.5f, 2, BLUE);
  } else { bool blue = kind == K_MAIN || kind == K_STRONG; float e = kind == K_MAIN ? 17 : 13; box(k, 0, 0, W, H, e, blue ? over ? 0xff5aabff : 0xff469fff : over ? OVER : CARD, blue ? over ? 0xff2f86f5 : 0xff1c78ee : 0); if (focus) frame(k, 1.5f, 1.5f, W - 3, H - 3, e - 1.5f, 2, blue ? 0xc0ffffff : BLUE); say(k, t, SEMI, kind == K_MAIN ? 19.f : 14.5f, WHITE, 6, H / 2 + (kind == K_MAIN ? 6.8f : 5.2f), W - 12, MIDDLE); }
  q.show(dc);
}
