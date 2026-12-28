// What the app can change on a laptop, and how it changes everything back.
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif
#define APP L"Shubh Setup"
#define ROOT L"Software\\ShubhSetup"
enum { G_SPEED, G_TASKBAR, G_HIDE, G_COLOR, G_LEFT, G_CLOCK, G_QUIET, G_DEV, G_CLIP, G_DARK, G_KEYS, G_ISLAND, G_DOG, G_PLAN, G_WIDGETS, G_TEMP, G_COUNT };
#define BIT(g) (1u << (g))
#define ALL (BIT(G_COUNT) - 1)
#define USUAL (ALL & ~(BIT(G_LEFT) | BIT(G_CLOCK)))  // what the big button does; those two are a matter of taste

int apply(unsigned groups);                 // how many changes Windows refused
int undo(unsigned groups);                  // ALL also removes the reminders, the name and the app's own copy
unsigned state(void);                       // the groups that are on now, read from what is really there
ULONGLONG clean(void);                      // deletes old temp files, returns the bytes freed
BOOL installed(wchar_t *path);              // the copy that shortcuts and reminders start; needs MAX_PATH + 64
void tidy(void);                            // removes that copy when nothing needs it any more
void upgrade(void);                         // replaces what older versions left
#define NAME_ROOM 20
void name_get(wchar_t *out);                // the dog's name
void name_set(const wchar_t *name);

int live(HINSTANCE h, int mode, int due);   // 1 the island, 2 the dog, 4 the widgets; due: a reminder to bring
void live_close(void);
void live_widgets(void);                    // another choice of widgets was made
int planner(HINSTANCE h, int view, int show); // the planner in its own window; view: -1 as it was, 0 today, 1 week, 2 goals, 3 habits, 4 workout, 5 focus, 6 journal
BOOL planner_ready(wchar_t *name);          // is there a planner page? its name, 80 places
BOOL planner_choose(HWND over);             // asks for the page once and keeps a copy
void planner_close(void);
void planner_forget(void);                  // removes that copy and what the window saved
int plan_add_words(const wchar_t *words);   // 0 done, 1 not understood, 3 could not be saved
int window(HINSTANCE h, int page, int show);
#ifdef __cplusplus
}
#endif
