// Water, breaks and alarms. Windows' own Task Scheduler starts the app at the right moment, the dog
// brings the message, and the app ends again. Nothing runs in between.
#pragma once
#include <windows.h>
enum { WATER = 1, BREAK = 2, PLANNED = 3, ALARM = 10, ALARMS = 8, TRY = 90, LATER = 100 }; // ALARM + 0 to 7; LATER + any of them: "in 10 minutes"
#ifdef __cplusplus
extern "C" {
#endif
int remind_every(int id);                          // WATER or BREAK: minutes, 0 off, -1 never chosen
BOOL remind_set(int id, int minutes);              // FALSE when Windows refused
int remind_usual(void);                            // water every hour, a break every 50 minutes, unless already chosen
int remind_add(const wchar_t *words, wchar_t usual); // 0 done, 1 no time in it, 2 all places taken, 3 Windows refused
void remind_remove(int i);
BOOL remind_any(void);
void remind_forget(void);
void remind_plan(void);                            // tells Windows when the next planned time is
BOOL remind_plan_on(void); void remind_plan_set(BOOL on);
int remind_due(HINSTANCE h, int id);               // what the scheduler starts
#ifdef __cplusplus
}
#include "when.h"
enum { SHOW_WATER, SHOW_BREAK, SHOW_GYM, SHOW_BELL };
struct Due { int id, show; wchar_t title[64], line[120], plea[120], yes[24], later[24], thanks[64], after[96]; };
bool remind_alarm(int i, Alarm &a);                // the alarm in place i, 0 to 7
void remind_words(const Alarm &a, wchar_t *out, int n); // "Gym, every day at 6:00 PM"
void remind_clock(int minutes, wchar_t *out, int n);
bool remind_read(int id, Due &d);                  // what to say; false when it is gone
void remind_done(int id, Due &d);                  // counts the glass, forgets a one-off, fills in the thanks
void remind_later(int id, int minutes);
bool remind_more();                                // another planned time is due as well
inline bool remind_loud(int id) { int b = id % LATER; return b >= ALARM || b == PLANNED; } // comes even over a full screen
#endif
