#include "draw.h"
#include <string.h>
Hue mix(Hue a, Hue b, float t) { Hue o = 0; for (int k = 0; k < 32; k += 8) { float x = (float)(a >> k & 255), y = (float)(b >> k & 255); o |= (DWORD)(x + (y - x) * t + .5f) << k; } return o; }
static inline void lay(DWORD &d, Hue c, float cover) { // c over what is there; the picture holds colours already multiplied by their alpha
  float a = (c >> 24) * cover / 255.f; if (a <= 0) return;
  DWORD o = 0; for (int k = 0; k < 24; k += 8) { float v = (c >> k & 255) * a + (d >> k & 255) * (1 - a); o |= (DWORD)(v + .5f) << k; }
  d = o | (DWORD)(255 * a + (d >> 24) * (1 - a) + .5f) << 24;
}
template <class D, class P> static void shape(Ink &k, float x0, float y0, float x1, float y1, D dist, P paint) {
  int l = max(0, (int)floorf(x0 * k.s + k.x) - 1), t = max(0, (int)floorf(y0 * k.s + k.y) - 1), r = min(k.w, (int)ceilf(x1 * k.s + k.x) + 1), b = min(k.h, (int)ceilf(y1 * k.s + k.y) + 1);
  for (int j = t; j < b; j++) for (int i = l; i < r; i++) { float u = (i + .5f - k.x) / k.s, v = (j + .5f - k.y) / k.s, a = .5f - dist(u, v) * k.s; if (a > 0) lay(k.b[j * k.w + i], paint(u, v), min(a, 1.f)); }
}
static float corner(float x, float y, float n) { return n == 2 ? sqrtf(x * x + y * y) : powf(powf(x, n) + powf(y, n), 1 / n); }
static float box_at(float u, float v, float cx, float cy, float hw, float hh, float r, float n) { float x = fabsf(u - cx) - hw + r, y = fabsf(v - cy) - hh + r; return x > 0 && y > 0 ? corner(x, y, n) - r : max(x, y) - r; }
void box(Ink &k, float x, float y, float w, float h, float r, Hue top, Hue bottom, float n) {
  r = min(r, min(w, h) / 2); if (r >= min(w, h) / 2 - .01f) n = 2; // a pill has plain round ends
  shape(k, x, y, x + w, y + h, [=](float u, float v) { return box_at(u, v, x + w / 2, y + h / 2, w / 2, h / 2, r, n); }, [=](float, float v) { return bottom ? mix(top, bottom, max(0.f, min(1.f, (v - y) / h))) : top; });
}
void frame(Ink &k, float x, float y, float w, float h, float r, float t, Hue c, float n) {
  r = min(r, min(w, h) / 2); if (r >= min(w, h) / 2 - .01f) n = 2;
  shape(k, x, y, x + w, y + h, [=](float u, float v) { float d = box_at(u, v, x + w / 2, y + h / 2, w / 2, h / 2, r, n); return fabsf(d + t / 2) - t / 2; }, [=](float, float) { return c; });
}
void disc(Ink &k, float cx, float cy, float r, Hue c) { shape(k, cx - r, cy - r, cx + r, cy + r, [=](float u, float v) { return sqrtf((u - cx) * (u - cx) + (v - cy) * (v - cy)) - r; }, [=](float, float) { return c; }); }
void ring(Ink &k, float cx, float cy, float r, float t, float part, Hue a, Hue b) {
  if (part <= 0) return;
  const float full = 6.2831853f, end = min(part, 1.f) * full, ex = cx + sinf(end) * r, ey = cy - cosf(end) * r, o = r + t / 2;
  shape(k, cx - o, cy - o, cx + o, cy + o, [=](float u, float v) {
    float x = u - cx, y = v - cy, at = atan2f(x, -y); if (at < 0) at += full; float d = fabsf(sqrtf(x * x + y * y) - r); if (part >= 1 || at <= end) return d - t / 2;
    float p = sqrtf((u - cx) * (u - cx) + (v - cy + r) * (v - cy + r)), q = sqrtf((u - ex) * (u - ex) + (v - ey) * (v - ey)); return min(p, q) - t / 2; },
    [=](float u, float v) { if (a == b) return a; float at = atan2f(u - cx, cy - v); if (at < 0) at += full; if (part >= 1) return mix(a, b, .5f - .5f * cosf(at)); if (at > end) at = at > end + (full - end) / 2 ? 0 : end; return mix(a, b, at / end); }); // a full ring has no seam
}
void line(Ink &k, float x0, float y0, float x1, float y1, float t, Hue c) {
  float dx = x1 - x0, dy = y1 - y0, l = max(1e-6f, dx * dx + dy * dy), h = t / 2;
  shape(k, min(x0, x1) - h, min(y0, y1) - h, max(x0, x1) + h, max(y0, y1) + h, [=](float u, float v) { float q = max(0.f, min(1.f, ((u - x0) * dx + (v - y0) * dy) / l)), x = u - x0 - q * dx, y = v - y0 - q * dy; return sqrtf(x * x + y * y) - h; }, [=](float, float) { return c; });
}
void smile(Ink &k, float cx, float cy, float r, float t, float half, bool up, Hue c) { // up: the corners point up
  float s = up ? 1.f : -1.f, ex = sinf(half) * r, ey = cosf(half) * r, o = r + t;
  shape(k, cx - o, cy - o, cx + o, cy + o, [=](float u, float v) { float x = fabsf(u - cx), y = (v - cy) * s; if (atan2f(x, y) <= half) return fabsf(sqrtf(x * x + y * y) - r) - t / 2; return sqrtf((x - ex) * (x - ex) + (y - ey) * (y - ey)) - t / 2; }, [=](float, float) { return c; });
}
void shade(Ink &k, float x, float y, float w, float h, float r, float blur, Hue c) {
  int l = max(0, (int)((x - blur) * k.s + k.x)), t = max(0, (int)((y - blur) * k.s + k.y)), e = min(k.w, (int)((x + w + blur) * k.s + k.x) + 1), b = min(k.h, (int)((y + h + blur) * k.s + k.y) + 1);
  for (int j = t; j < b; j++) for (int i = l; i < e; i++) { float d = box_at((i + .5f - k.x) / k.s, (j + .5f - k.y) / k.s, x + w / 2, y + h / 2, w / 2, h / 2, r, 2), q = max(0.f, min(1.f, .5f - d / blur / 2)); if (d < blur) lay(k.b[j * k.w + i], c, q * q * (3 - 2 * q)); }
}

void bar_of(Ink &k, float x, float y, float w, float h, Hue a, Hue b) { shape(k, x, y, x + w, y + h, [=](float u, float v) { return box_at(u, v, x + w / 2, y + h / 2, w / 2, h / 2, h / 2, 2); }, [=](float u, float) { return mix(a, b, max(0.f, min(1.f, (u - x) / w))); }); }
void wave(Ink &k, float w, float h, float r, float y, float tall, float often, float from, Hue top, Hue bottom) {
  shape(k, 0, max(0.f, y - tall), w, h, [=](float u, float v) { return max(box_at(u, v, w / 2, h / 2, w / 2, h / 2, r, 2.5f), y + sinf(u * often + from) * tall - v); }, [=](float, float v) { return mix(top, bottom, max(0.f, min(1.f, (v - y) / max(1.f, h - y)))); });
}
void hill(Ink &k, float w, float h, float r, float cx, float cy, float size, Hue c) { shape(k, 0, cy - size, w, h, [=](float u, float v) { return max(box_at(u, v, w / 2, h / 2, w / 2, h / 2, r, 2.5f), sqrtf((u - cx) * (u - cx) + (v - cy) * (v - cy)) - size); }, [=](float, float) { return c; }); }

// ---- Type
static PrivateFontCollection *own; static FontFamily *fam[FACES], *other[2];
void type_start() {
  if (own) return;
  static const wchar_t *N[] = {L"Shubh Text", L"Shubh Semi", L"Shubh Big", L"Shubh Icons"}; own = new PrivateFontCollection;
  for (int i = 0; i < FACES; i++) if (HRSRC r = FindResourceW(0, MAKEINTRESOURCEW(20 + i), (LPCWSTR)RT_RCDATA)) { void *p = LockResource(LoadResource(0, r)); DWORD n = SizeofResource(0, r), one = 0; own->AddMemoryFont(p, n); AddFontMemResourceEx(p, n, 0, &one); } // the second one is for real Windows controls
  for (int i = 0; i < FACES; i++) { fam[i] = new FontFamily(N[i], own); if (!fam[i]->IsAvailable()) { delete fam[i]; fam[i] = nullptr; } }
  other[0] = new FontFamily(L"Segoe UI"); other[1] = new FontFamily(L"Segoe UI Semibold"); if (!other[1]->IsAvailable()) { delete other[1]; other[1] = nullptr; }
}
static const FontFamily *spare(Face f, int &style) { // for other alphabets: Windows' own font, which knows where to find them all
  style = f == TEXT ? FontStyleRegular : FontStyleBold; if (f != TEXT && other[1]) { style = FontStyleRegular; return other[1]; }
  return other[0]->IsAvailable() ? other[0] : FontFamily::GenericSansSerif();
}
const FontFamily *face(Face f) { int s; type_start(); return fam[f] ? fam[f] : spare(f, s); }
static bool known(const wchar_t *s) { for (; *s; s++) if (!((*s >= 0x20 && *s < 0x7f) || (*s >= 0xa0 && *s < 0x180 && *s != 0xad && *s != 0x149) || wcschr(L"\u2013\u2014\u2018\u2019\u201c\u201d\u2022\u2026\u20ac\u20b9\u2212", *s))) return false; return true; }
struct Type { Font f; float up; Type(const FontFamily *m, float size, int st) : f(m, size, st, UnitPixel), up(size * m->GetCellAscent(st) / max(1, (int)m->GetEmHeight(st))) {} };
static Type *type_for(const wchar_t *s, Face f, float size) { int st = 0; type_start(); const FontFamily *m = fam[f] && (f == ICON || known(s)) ? fam[f] : spare(f, st); return new Type(m, size, st); }
static float width(Ink &k, const wchar_t *s, int n, Type *t) { StringFormat q(StringFormat::GenericTypographic()); q.SetFormatFlags(q.GetFormatFlags() | StringFormatFlagsMeasureTrailingSpaces | StringFormatFlagsNoWrap); RectF r; k.g->MeasureString(s, n, &t->f, PointF(0, 0), &q, &r); return r.Width; }
float wide(Ink &k, const wchar_t *s, Face f, float size) { Type *t = type_for(s, f, size); float w = width(k, s, -1, t); delete t; return w; }
float say(Ink &k, const wchar_t *s, Face f, float size, Hue c, float x, float base, float w, int align) {
  if (!*s) return 0;
  Type *t = type_for(s, f, size); float n = width(k, s, -1, t); wchar_t cut[200];
  if (w > 0 && n > w + .5f) { int l = min(197, (int)(wcslen(s) * w / n) + 2); do { while (l && s[l - 1] == ' ') l--; memcpy(cut, s, l * sizeof(wchar_t)); cut[l] = 0x2026; cut[l + 1] = 0; n = width(k, cut, -1, t); } while (n > w && --l > 0); s = cut; }
  StringFormat q(StringFormat::GenericTypographic()); q.SetFormatFlags(q.GetFormatFlags() | StringFormatFlagsNoWrap | StringFormatFlagsNoClip); SolidBrush b(Color((ARGB)c)); if (align) x += (w - n) * (align == MIDDLE ? .5f : 1);
  k.g->DrawString(s, -1, &t->f, PointF(x, base - t->up), &q, &b); k.g->Flush(FlushIntentionSync); delete t; return n;
}
float width_of(const wchar_t *s, Face f, float size) { HDC d = CreateCompatibleDC(0); float w; { Graphics g(d); Ink k = {nullptr, 0, 0, 1, 0, 0, &g}; w = wide(k, s, f, size); } DeleteDC(d); return w; }
void say_lines(Ink &k, const wchar_t *s, Face f, float size, Hue c, float x, float base, float w, float step, int most, int align) {
  wchar_t t[200]; for (int n = 1; *s; n++, base += step) {
    if (n == most) { say(k, s, f, size, c, x, base, w, align); return; }
    int end = 0, i = 0; for (;; i++) if (!s[i] || s[i] == ' ') { int l = min(i, 198); lstrcpynW(t, s, l + 1); if (end && wide(k, t, f, size) > w) break; end = i; if (!s[i]) break; }
    lstrcpynW(t, s, min(end, 198) + 1); say(k, t, f, size, c, x, base, w, align); s += end; while (*s == ' ') s++; }
}
void icon(Ink &k, const wchar_t *i, float size, Hue c, float cx, float cy) { say(k, i, ICON, size, c, cx - size / 2, cy + size / 2); }
Brush_::Brush_(Canvas &c, float s, float x, float y) : im(c.w, c.h, c.w * 4, PixelFormat32bppPARGB, (BYTE *)c.bits), g(&im) { g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.SetSmoothingMode(SmoothingModeAntiAlias); g.TranslateTransform(x, y); g.ScaleTransform(s, s); }
