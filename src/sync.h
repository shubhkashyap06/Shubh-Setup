// The plan on the phone, the web and this laptop: one account, one plan. Each change is a record with a time, and for each
// record the newest change wins (planner/js/records.js and sync.js explain it; this does the same). It only talks to the server
// while the planner or the widgets are on the screen, and just before a reminder. Without signing in nothing is ever sent.
#pragma once
#include "plan.h"

// ---- The plan, cut into records: "items/m1x", "habits/k2f/log/2027-01-05"
struct Rec { const wchar_t *path; const J *v; int i; ULONGLONG h; };   // i: its place in its list, -1 for none. h: tells whether two values are the same
struct Recs {
  Rec *r = nullptr; int n = 0, room = 0; Json words; ~Recs() { free(r); } Recs() {} Recs(const Recs &) = delete;
  void cut(const J *plan); const Rec *find(const wchar_t *path) const; bool same(const Recs &o) const;
};
bool rec_put(Json &doc, J *plan, const wchar_t *path, const J *v, int i); // v null takes it out. False when it has no place there
template <class F> void recs_changed(const Recs &was, const Recs &now, F f) { // f(name, what it is now or null)
  for (int a = 0, b = 0; a < was.n || b < now.n;) { int c = a >= was.n ? 1 : b >= now.n ? -1 : wcscmp(was.r[a].path, now.r[b].path); if (c < 0) f(was.r[a++].path, (const Rec *)nullptr); else { if (c || was.r[a].h != now.r[b].h) f(now.r[b].path, &now.r[b]); if (!c) a++; b++; } }
}

// ---- plan.cpp calls these around every change, while nobody else can touch the file
void sync_before(const J *plan, const wchar_t *stamp); void sync_after(const J *plan, const wchar_t *stamp);

// ---- for the windows
bool sync_on();                                            // signed in, or was until lately
void sync_watch(int how, HWND tell = 0, UINT message = 0); // 0 not at all, 1 the planner is on the screen, 2 the widgets are. tell hears when something changed
void sync_soon(int ms);                                    // after a change
void sync_say(const wchar_t *json);                        // what the planner page asks for: {"signin":true}, {"calendar":"connect"}, ...
void sync_cloud(const wchar_t *json);                      // the page knows which Supabase project it is
wchar_t *sync_info();                                      // what the page shows about it. free() it
void sync_quick(int ms);                                   // before a reminder: is it done already on the phone?
void sync_finish(int ms);                                  // before the program ends: sends what still waits
extern "C" void sync_end(int ms);                         // the same, for main.c
extern "C" void sync_forget(void);                         // undo: signs out and removes what is remembered
