// What is playing, and how loud. Both come from Windows itself: the song from the same place as its own media keys.
#pragma once
#include "draw.h"
struct Song {
  bool any = false, playing = false; wchar_t title[160] = L"", artist[160] = L"";
  int at = 0, length = 0; ULONGLONG when = 0;              // seconds, and the tick at which `at` was true. length 0: not known
  DWORD *cover = nullptr; int side = 0; Hue tone = 0;      // a square picture, or none. tone: its colour, bright enough for black
};
void media_start(HWND w, UINT song, UINT volume, int side); // both messages go to w. side: how large the cover should be, in pixels
void media_stop();
bool media_take(Song &s);                                  // after the song message: the news, true when it is another song
void media_do(int what);                                   // -1 the one before, 0 play or pause, 1 the next
int media_at(const Song &s);                               // where it is now, in seconds

int volume(bool &mute);                                    // 0 to 100, -1 when there is no speaker
void volume_set(int v);                                    // also takes mute off
void volume_mute();
void volume_again();                                       // another speaker may be in use now
