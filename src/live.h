// Shared by the island and the dog: one process, open only while one of them is on screen.
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <objidl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <shellapi.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
using namespace Gdiplus;

struct Shot { int w = 0, h = 0; DWORD *p = nullptr; };   // blurred copy of what is behind a window
struct Look { bool light; float hue, sat; Color ink, dim, accent, onAccent; };
struct Canvas { int w, h; HDC dc; HBITMAP bm; HGDIOBJ old; DWORD *bits; Canvas(int w, int h); ~Canvas(); };

extern HINSTANCE inst; extern float sc; extern bool hidden;
inline int px(float v) { return (int)floorf(v * sc + .5f); }
bool grab(Shot &s, int x, int y, int w, int h, bool force);
Look look(const Shot &s, int x, int y, int w, int h);
void glass(Canvas &c, int x, int y, int w, int h, float r, const Shot &s, int sx, int sy, const Look &l, float tint = 0); // tint: how strongly it is coloured, 0 the usual
void push(HWND w, int x, int y, Canvas &c, BYTE alpha = 255);
Color hsl(float h, float s, float l, BYTE a = 255);
void rr(GraphicsPath &p, float x, float y, float w, float h, float r);
float text_width(const wchar_t *s, float size, int style);
void text(Graphics &g, const wchar_t *s, float size, int style, Color c, RectF r, StringAlignment al, bool wrap = false);
HWND layer(const wchar_t *cls, WNDPROC p, const wchar_t *title);
void closed();                                            // ends the process once nothing is open
void open_app(const wchar_t *file, const wchar_t *args, const wchar_t *name);

extern HWND islandW, dogW, menuW, sayW;
void island_toggle(); void island_draw(); bool focusing(); void focus_toggle();
void dog_toggle(); void dog_close(); void dog_tell(int id); void dog_hidden(bool on); void dog_focus_end(bool done);
enum { NAP, SIT, HAPPY, CRY, SOB, DRINK, REST, GYM, BELL, WALK, BLINK }; // what he can do
int gogo_frame(int pose, DWORD time);
// One frame of the dog. cell: screen pixels per drawn pixel. rim: a light edge, for dark backgrounds.
void gogo_paint(DWORD *bits, int bw, int bh, int x, int y, int cell, int frame, bool flip, float hue, bool rim);
