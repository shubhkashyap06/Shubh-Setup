#pragma once
#include <windows.h>
enum { WG_CLOCK, WG_DAY, WG_ADD, WG_TODAY, WG_NEXT, WG_WATER, WG_FOCUS, WG_HABITS, WG_GOGO, WG_MOOD, WG_WEEK, WG_MONTH, WG_GOALS, WG_WORKOUT, WG_YEAR, WG_COMING, WG_LATER, WG_TIME, WG_COUNT };
const wchar_t *widget_name(int i);
bool widget_on(int i); void widget_set(int i, bool on);
void widget_preview(HDC dc, const RECT &r, int i, COLORREF back, float strength); // a small live picture, for the setup window
void widgets_home();                                                  // forget where they were dragged to

void widgets_toggle(); void widgets_close(); bool widgets_open();     // for the process that shows them
void widgets_front(HWND f);                                           // another window came to the front
void widgets_plan(); void widgets_choice();                           // the plan, or the choice of widgets, has changed
void widgets_second();                                                // once a second while focus time runs
void widgets_minute();
