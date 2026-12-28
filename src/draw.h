// Smooth shapes and clean type for everything the app draws itself. A shape is worked out from the distance between
// each pixel and its edge, so it looks the same on every laptop. The fonts are inside the program.
#pragma once
#include "live.h"
#include "icons.h"
typedef DWORD Hue;                                          // 0xAARRGGBB
enum Face { TEXT, SEMI, BIG, ICON, FACES };
struct Ink { DWORD *b; int w, h; float s, x, y; Graphics *g; }; // s: pixels for one unit. x, y: where 0,0 lies, in pixels
struct Brush_ { Bitmap im; Graphics g; Brush_(Canvas &c, float s, float x, float y); }; // what Ink::g points to
void type_start();                                          // loads the fonts, once
const FontFamily *face(Face f);
inline Hue al(Hue c, float a) { return (c & 0xffffff) | (DWORD)((c >> 24) * a + .5f) << 24; }
Hue mix(Hue a, Hue b, float t);

void box(Ink &k, float x, float y, float w, float h, float r, Hue top, Hue bottom = 0, float n = 2.5f); // n: 2 a plain round corner, more is softer
void frame(Ink &k, float x, float y, float w, float h, float r, float thick, Hue c, float n = 2.5f);
void disc(Ink &k, float cx, float cy, float r, Hue c);
void ring(Ink &k, float cx, float cy, float r, float thick, float part, Hue a, Hue b); // from the top, clockwise. a at its start, b at its end
void line(Ink &k, float x0, float y0, float x1, float y1, float thick, Hue c);
void smile(Ink &k, float cx, float cy, float r, float thick, float half, bool up, Hue c); // half: how far to each side, in radians
void shade(Ink &k, float x, float y, float w, float h, float r, float blur, Hue c);
void bar_of(Ink &k, float x, float y, float w, float h, Hue a, Hue b); // a pill that goes from one colour to another
void wave(Ink &k, float w, float h, float r, float y, float tall, float often, float from, Hue top, Hue bottom); // water in a tile of w by h with corners of r
void hill(Ink &k, float w, float h, float r, float cx, float cy, float size, Hue c);

enum { LEFT, MIDDLE, RIGHT };
float wide(Ink &k, const wchar_t *s, Face f, float size);
float say(Ink &k, const wchar_t *s, Face f, float size, Hue c, float x, float base, float w = 0, int align = LEFT); // too long for w: it ends in "…". Returns its width
float width_of(const wchar_t *s, Face f, float size);       // in units, without a picture to draw on
void say_lines(Ink &k, const wchar_t *s, Face f, float size, Hue c, float x, float base, float w, float step, int most, int align); // breaks at spaces
void icon(Ink &k, const wchar_t *i, float size, Hue c, float cx, float cy);
inline Hue of(Color c) { return c.GetValue(); }
