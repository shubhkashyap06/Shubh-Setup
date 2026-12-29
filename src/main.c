// Shubh Setup. Started without a word it shows its window; the words below are what its shortcuts and reminders use.
#include "engine.h"
#include "remind.h"
void sync_end(int ms);
#include <objbase.h>
#include <wchar.h>
int WINAPI wWinMain(HINSTANCE h, HINSTANCE p, LPWSTR cmd, int show) {
  (void)p; if (FAILED(CoInitialize(0))) return 1;
  if (!wcscmp(cmd, L"/apply")) return apply(USUAL) + remind_usual();  // the same as the big button
  if (!wcscmp(cmd, L"/undo")) return undo(ALL);
  if (!wcsncmp(cmd, L"/alarm ", 7)) return remind_add(cmd + 7, 'D');  // ShubhSetup /alarm 6 pm gym
  if (!wcsncmp(cmd, L"/add", 4)) { int r = plan_add_words(cmd + 4); sync_end(6000); return r; }      // ShubhSetup /add call mom tomorrow at 7 pm
  SetProcessDPIAware();
  if (!wcsncmp(cmd, L"/remind ", 8)) return remind_due(h, _wtoi(cmd + 8));
  if (!wcscmp(cmd, L"/island")) return live(h, 1, 0);
  if (!wcscmp(cmd, L"/dog") || !wcscmp(cmd, L"/pet")) return live(h, 2, 0);
  if (!wcscmp(cmd, L"/live")) return live(h, 3, 0);
  if (!wcscmp(cmd, L"/widgets")) return live(h, 4, 0);
  if (!wcsncmp(cmd, L"/planner", 8)) return planner(h, cmd[8] ? _wtoi(cmd + 8) : -1, show);
  return window(h, !wcscmp(cmd, L"/reminders") ? 1 : !wcscmp(cmd, L"/choose") ? 2 : 0, show);
}
