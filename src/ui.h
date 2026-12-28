#pragma once
#include <windows.h>
#define UI_BACK 0x1b1b1e  // the window's colour, 0xRRGGBB
#define UI_CARD 0x29292d
#define UI_DIM 0x9d9da6
#define UI_BLUE 0x3a97ff
enum { K_MAIN, K_STRONG, K_PLAIN, K_CHIP, K_CARD, K_CROSS, K_WIDGET, K_GOOD }; // what a button looks like. K_CHIP: one part of a row; K_WIDGET: its name, and room for its picture
enum { END_LEFT = 1, END_RIGHT = 2, END_TOP = 1, END_BOTTOM = 2 };                // which ends of a row of chips, or of a list of cards, are round
void ui_start();
void ui_panel(HDC dc, const RECT &r, float scale, bool lit);                     // the frame around a text field or an alarm
void ui_dog(HDC dc, const RECT &r, float scale, int frame);                      // the dog in his small landscape
void ui_alarm(HDC dc, const RECT &r, float scale, const wchar_t *time, const wchar_t *what, const wchar_t *when);
void ui_badge(HDC dc, const RECT &r, float scale);                               // the tick on a chosen widget
void ui_draw(HDC dc, const RECT &r, const wchar_t *t, int kind, UINT state, bool on, float scale, int ends, const wchar_t *sign, DWORD colour); // state: CDIS_ flags. sign, colour: the small icon on a card
