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
enum { G_SPEED, G_TASKBAR, G_HIDE, G_COLOR, G_LEFT, G_CLOCK, G_QUIET, G_DEV, G_CLIP, G_DARK, G_KEYS, G_ISLAND, G_DOG, G_TEMP, G_COUNT };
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

int live(HINSTANCE h, int mode, int due);   // 1 the island, 2 the dog; due: a reminder to bring
void live_close(void);
int window(HINSTANCE h, int page, int show);
#ifdef __cplusplus
}
#endif
