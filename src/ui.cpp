// Drawing for the setup window. The controls stay real Windows buttons, check boxes and radio buttons.
#include "live.h"
#include "ui.h"
#include <commctrl.h>
static const Color WHITE(255, 255, 255, 255), DIM(255, 172, 181, 216), DARK(255, 40, 28, 0), PANEL(255, 30, 37, 69), PANEL2(255, 39, 47, 86), CHIP(255, 45, 53, 92), CHIP2(255, 62, 72, 118), SUN(255, 255, 214, 92), SUN2(255, 255, 229, 142);
void ui_start() { static ULONG_PTR t; GdiplusStartupInput in; GdiplusStartup(&t, &in, 0); }
void ui_panel(HDC dc, const RECT &r, float s, bool lit) {
  Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); GraphicsPath p; rr(p, r.left + .5f, r.top + .5f, r.right - r.left - 1.f, r.bottom - r.top - 1.f, 13 * s);
  SolidBrush f(PANEL); g.FillPath(&f, &p); Pen o(lit ? SUN : Color(255, 58, 67, 112), lit ? 1.8f * s : s); g.DrawPath(&o, &p);
}
void ui_dog(HDC dc, int x, int y, int cell, int frame) {
  int w = 38 * cell, h = 36 * cell; Canvas c(w, h); if (!c.bits) return;
  for (int i = 0; i < w * h; i++) c.bits[i] = 0xff000000 | UI_BACK;
  gogo_paint(c.bits, w, h, cell, cell, cell, frame, false, 355, true); BitBlt(dc, x, y, w, h, c.dc, 0, 0, SRCCOPY);
}
void ui_draw(HDC dc, const RECT &r, const wchar_t *t, int kind, UINT st, bool on, float s) {
  int w = r.right - r.left, h = r.bottom - r.top; Bitmap im(w, h, PixelFormat32bppPARGB); Graphics g(&im); g.Clear(kind == UI_CROSS ? PANEL : Color(0xff000000 | UI_BACK)); // a cross sits on a panel
  g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(s, s);
  float W = w / s, H = h / s; bool hover = st & (CDIS_HOT | CDIS_SELECTED), focus = st & CDIS_FOCUS; GraphicsPath p;
  if (kind == UI_CARD) { // "Title. What it does", with a switch
    rr(p, 1, 1, W - 2, H - 2, 13); SolidBrush f(hover ? PANEL2 : PANEL); g.FillPath(&f, &p); Pen o(focus ? WHITE : Color(255, 50, 59, 102), focus ? 2.f : 1.f); g.DrawPath(&o, &p);
    wchar_t a[80]; lstrcpynW(a, t, 80); wchar_t *n = wcsstr(a, L". "); if (n) { *n = 0; n += 2; }
    text(g, a, 15, FontStyleBold, WHITE, RectF(13, 6, W - 74, 22), StringAlignmentNear); if (n) text(g, n, 13, 0, DIM, RectF(13, 27, W - 70, 19), StringAlignmentNear);
    GraphicsPath q; rr(q, W - 56, H / 2 - 12, 43, 24, 11.9f); SolidBrush k(on ? SUN : Color(255, 66, 75, 118)), b(on ? DARK : Color(255, 205, 211, 236)); g.FillPath(&k, &q); g.FillEllipse(&b, on ? W - 34 : W - 53, H / 2 - 9, 18.f, 18.f);
  } else if (kind == UI_CROSS) {
    if (hover || focus) { SolidBrush f(CHIP2); g.FillEllipse(&f, 1.f, 1.f, W - 2, H - 2); }
    Pen o(hover ? WHITE : DIM, 2); float x = W / 2, y = H / 2; g.DrawLine(&o, x - 4.5f, y - 4.5f, x + 4.5f, y + 4.5f); g.DrawLine(&o, x + 4.5f, y - 4.5f, x - 4.5f, y + 4.5f);
  } else {
    bool sun = kind == UI_MAIN || kind == UI_STRONG || (kind == UI_CHIP && on); rr(p, 2, 2, W - 4, H - 4, min(H / 2 - 2.1f, 22.f));
    LinearGradientBrush f(PointF(0, 0), PointF(0, H), sun ? hover ? SUN2 : Color(255, 255, 222, 120) : hover ? CHIP2 : CHIP, sun ? hover ? SUN : Color(255, 255, 200, 66) : hover ? Color(255, 54, 63, 106) : Color(255, 38, 45, 80));
    g.FillPath(&f, &p); Pen o(focus ? WHITE : Color(60, 255, 255, 255), focus ? 2.f : 1.f); g.DrawPath(&o, &p);
    text(g, t, kind == UI_MAIN ? 21.f : 14.5f, FontStyleBold, sun ? DARK : WHITE, RectF(0, 0, W, H - 1), StringAlignmentCenter);
  }
  Graphics o(dc); o.DrawImage(&im, (INT)r.left, (INT)r.top, w, h);
}
