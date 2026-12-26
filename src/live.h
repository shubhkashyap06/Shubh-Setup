// Shared by the island and the pet: one process, open only while one of them is on screen.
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
void glass(Canvas &c, int x, int y, int w, int h, float r, const Shot &s, int sx, int sy, const Look &l);
void push(HWND w, int x, int y, Canvas &c);
Color hsl(float h, float s, float l, BYTE a = 255);
void rr(GraphicsPath &p, float x, float y, float w, float h, float r);
void text(Graphics &g, const wchar_t *s, float size, int style, Color c, RectF r, StringAlignment al);
HWND layer(const wchar_t *cls, WNDPROC p, const wchar_t *title);
void closed();                                            // ends the process once nothing is open
void open_app(const wchar_t *file, const wchar_t *args, const wchar_t *name);

extern HWND islandW, petW, menuW;
void island_toggle(); void island_draw(); bool focusing(); void focus_toggle();
void pet_toggle(); void pet_wake(); void pet_menu(bool on);
void pet_paint(Graphics &g, float hue, bool nap, float hop, bool left);
