// The notch: the island's other shape. Both use the same window handle and only one is open at a time.
#pragma once
#include "live.h"
bool notch_wanted();                                       // the shape that was chosen: the notch, or the glass pill
void notch_open(); void notch_close(); void notch_draw(); void notch_flash();
void island_menu(HWND w);                                  // right click, on either shape
