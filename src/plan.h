// The plan: one file in the Documents folder that the planner page, the widgets and the dog share.
// It is the planner's own backup format, so the planner can also load it by hand and other programs can read it.
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <algorithm>
using std::min; using std::max;

// ---- JSON. Everything that is read stays in the text when it is written again, also what this app does not know.
struct J {
  enum Type : unsigned char { NIL, BOOL, NUM, STR, ARR, OBJ } t; bool b; double n;
  const wchar_t *s, *k;                                   // s: the text, or a number the way it was written. k: its name inside an object
  J *first, *last, *next;
};
class Json {
  struct Block { Block *next; size_t used, size; } *b = nullptr; const wchar_t *p = nullptr; int deep = 0;
  J *value(); const wchar_t *quoted(); void *take(size_t n);
public:
  J *root = nullptr;
  bool read(const wchar_t *text); void clear(); ~Json() { clear(); }
  const wchar_t *keep(const wchar_t *s, int n = -1);
  J *make(J::Type t); J *num(double v); J *str(const wchar_t *s); J *yes(bool v);
  J *put(J *o, const wchar_t *k, J *v);                   // sets a value inside an object
  J *copy(const J *v);                                    // the same value, kept here
  static J *push(J *a, J *v); static void drop(J *o, const wchar_t *k); static void cut(J *a, J *v);
  static wchar_t *text(const J *v); static wchar_t *line(const J *v); // on many lines, or on one. free() it
};
J *at(const J *o, const wchar_t *k);                      // null when it is not there
const wchar_t *str_at(const J *o, const wchar_t *k);      // "" when it is not there
double num_at(const J *o, const wchar_t *k, double none);
bool on_at(const J *o, const wchar_t *k);
int day_at(const J *o, const wchar_t *k);                 // 0 when it is not there

// ---- Days are counted from 1 January 1970, so they can be added and compared
int day_from(int y, int m, int d); void day_parts(int day, int &y, int &m, int &d); int weekday(int day); // 0 is Sunday
int today(); int minute_now(); int month_days(int y, int m); double now_ms();
void day_text(int day, wchar_t *out);                     // 2027-01-31, needs 11 places
void day_words(int day, const wchar_t *picture, wchar_t *out, int n); // "ddd, d MMM" in the user's language
int week_start(const J *plan);                            // 0 Sunday, 1 Monday, 6 Saturday

// ---- The file
void plan_path(wchar_t *out);                             // MAX_PATH + 40
bool plan_exists();
bool plan_load();                                         // true when something changed since last time
bool plan_held();                                         // it is there, but another program does not let go of it
const J *plan();                                          // null until there is a file
bool plan_open(); J *plan_edit(); extern Json planDoc; bool plan_save(); void plan_leave(); // open, change, save; leave gives up
template <class F> bool plan_change(F f) { if (!plan_open()) return false; f(plan_edit()); return plan_save(); }
bool plan_take(const wchar_t *text, Json &base, bool &mixed); // what the planner page sends: the whole plan. base: how the page knew it before. mixed: something else had changed too, and both are kept
UINT plan_message(); void plan_tell();                    // sent to every window of ours after a change
void plan_forget();                                       // the daily copy in the app's own folder
// For the sync and the reminders, which work on another thread: the file in a document of its own. Between plan_lock and plan_leave.
// Null when it is there but cannot be read now. bad: it is there but no plan. stamp: 40 places. came: when it was put there
bool plan_lock(int ms); J *plan_read(Json &d, bool *bad = nullptr); bool plan_write(Json &d, bool bad); void plan_stamp(wchar_t *out); double plan_came();
wchar_t *file_text(const wchar_t *path); bool file_put(const wchar_t *path, const wchar_t *text); // all or nothing. free() the text

// ---- What it means
bool occurs(const J *item, int day); int time_on(const J *item, int day); bool done_on(const J *item, int day); // time: minutes, -1 none
struct Occ { const J *it; int day, time; bool done; double order; int i; };
int plan_day(int day, Occ *out, int max);                 // sorted the way the planner does; returns how many there are
int plan_late(Occ *out, int max);                         // not done, from earlier days
const J *plan_item(const J *plan, const wchar_t *id);
void plan_tick(const wchar_t *id, int day);
bool habit_due(const J *habit, int day); int habit_streak(const J *habit, int day);
void habit_tick(const wchar_t *id, int day);
double water_on(int day); double water_target(); double water_glass(); bool water_oz(); int water_count(int day);
bool water_add(double ml, wchar_t *id = nullptr); void water_undo();
double goal_part(const J *goal, wchar_t *words, int n);   // 0 to 1, or -1 when it has nothing to count
void finished_days(int year, bool *days);                 // 366 places
const J *workout_plan(int day, bool &rest); const J *workout_done(int day); int sets_in(const J *list); bool workout_over(const J *session, int day);
int mood_on(int day); void mood_set(int mood);
bool plan_next(int day, int minute, int &d, int &m, const J *plan = nullptr); // the next moment something not done has a time
int score(int &done, int &all);                           // today in percent: plans, habits and water. -1 when there is nothing

struct Plan { int kind; wchar_t title[120]; int day, time, dur, part; int freq, every; unsigned days; double ml; }; // day 0: no day
enum { P_ITEM, P_HABIT, P_WATER }; enum { ONCE, DAILY, WEEKLY, MONTHLY, YEARLY };
bool plan_add(const Plan &p, wchar_t *id = nullptr);      // id: 24 places, to take it back later
void plan_remove(int kind, const wchar_t *id);
void plan_words(const Plan &p, wchar_t *out, int n);      // "Gym, every weekday at 6:00 PM"
int plan_say(const wchar_t *words);                       // adds a typed sentence. 0 done, 1 not understood, 3 could not be saved

// ---- Focus time. Kept in the file when there is one, so the page, the widgets and the island show the same clock.
void focus_start(int minutes); void focus_stop(bool keep); // keep: save the minutes so far
int focus_left(); int focus_length();                      // seconds left, 0 when it is off; length in seconds
void focus_read();                                         // takes over what the page started or stopped
int focus_on(int day);                                      // minutes
int focus_over();                                          // once, when the time is up: 1 just now, 2 a while ago
