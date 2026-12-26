// Drawing for the setup window. The controls stay real Windows buttons and check boxes.
#include "live.h"
#include <commctrl.h>
extern "C" void ui_start(void) { static ULONG_PTR t; GdiplusStartupInput in; GdiplusStartup(&t, &in, 0); }
extern "C" void ui_pet(HDC dc, int x, int y, float s) { Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); g.TranslateTransform((REAL)x, (REAL)y); g.ScaleTransform(s, s); pet_paint(g, 50, false, 0, false); }
// kind: 0 main, 1 other, 2 check box. st: CDIS_ flags; on: ticked.
extern "C" void ui_button(HDC dc, const RECT *r, const wchar_t *t, int kind, UINT st, int on, float s) {
  int w = r->right - r->left, h = r->bottom - r->top; Bitmap im(w, h, PixelFormat32bppPARGB); Graphics g(&im); g.Clear(Color(255, 18, 23, 46));
  g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(s, s);
  float W = w / s, H = h / s; bool hot = st & (CDIS_HOT | CDIS_SELECTED), foc = st & CDIS_FOCUS; Color white(255, 255, 255, 255);
  if (kind == 2) {
    GraphicsPath p; rr(p, 3, H / 2 - 9, 18, 18, 6); SolidBrush f(on ? Color(255, 255, 214, 92) : Color(255, 42, 49, 84)); g.FillPath(&f, &p);
    if (hot || foc) { Pen q(white, 1.6f); g.DrawPath(&q, &p); }
    if (on) { Pen q(Color(255, 40, 28, 0), 2.4f); PointF a[] = {{7.5f, H / 2}, {11, H / 2 + 4}, {17, H / 2 - 4}}; g.DrawLines(&q, a, 3); }
    text(g, t, 14, 0, Color(255, 232, 236, 252), RectF(30, 0, W - 30, H), StringAlignmentNear);
  } else {
    GraphicsPath p; float rad = kind ? H / 2 - 2 : 22; rr(p, 2, 2, W - 4, H - 4, rad);
    LinearGradientBrush f(PointF(0, 0), PointF(0, H), kind ? Color(255, hot ? 66 : 46, hot ? 76 : 54, hot ? 122 : 92) : hot ? Color(255, 255, 232, 150) : Color(255, 255, 222, 120), kind ? Color(255, hot ? 56 : 36, hot ? 64 : 43, hot ? 108 : 76) : Color(255, 255, 198, 62));
    g.FillPath(&f, &p); Pen q(foc ? white : Color(70, 255, 255, 255), foc ? 2.f : 1.f); g.DrawPath(&q, &p);
    text(g, t, kind ? 14.f : 21.f, FontStyleBold, kind ? white : Color(255, 40, 28, 0), RectF(0, 0, W, H), StringAlignmentCenter);
  }
  Graphics o(dc); o.DrawImage(&im, r->left, r->top, w, h);
}
