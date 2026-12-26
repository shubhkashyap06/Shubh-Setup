#pragma once
#include <windows.h>
#define UI_BACK 0x12172e  // the window's colour, 0xRRGGBB
enum { UI_MAIN, UI_STRONG, UI_PLAIN, UI_CHIP, UI_CARD, UI_CROSS };
void ui_start();
void ui_panel(HDC dc, const RECT &r, float scale, bool lit);                     // the frame around a text field or an alarm
void ui_dog(HDC dc, int x, int y, int cell, int frame);
void ui_draw(HDC dc, const RECT &r, const wchar_t *t, int kind, UINT state, bool on, float scale); // state: CDIS_ flags
