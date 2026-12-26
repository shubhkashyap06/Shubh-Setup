// Shubh Setup. Started without a word it shows its window; the words below are what its shortcuts and reminders use.
#include "engine.h"
#include "remind.h"
#include <objbase.h>
#include <wchar.h>
int WINAPI wWinMain(HINSTANCE h, HINSTANCE p, LPWSTR cmd, int show) {
  (void)p; if (FAILED(CoInitialize(0))) return 1;
  if (!wcscmp(cmd, L"/apply")) return apply(USUAL) + remind_usual();  // the same as the big button
  if (!wcscmp(cmd, L"/undo")) return undo(ALL);
  if (!wcsncmp(cmd, L"/alarm ", 7)) return remind_add(cmd + 7, 'D');  // ShubhSetup /alarm 6 pm gym
  SetProcessDPIAware();
  if (!wcsncmp(cmd, L"/remind ", 8)) return remind_due(h, _wtoi(cmd + 8));
  if (!wcscmp(cmd, L"/island")) return live(h, 1, 0);
  if (!wcscmp(cmd, L"/dog") || !wcscmp(cmd, L"/pet")) return live(h, 2, 0);
  if (!wcscmp(cmd, L"/live")) return live(h, 3, 0);
  return window(h, !wcscmp(cmd, L"/reminders"), show);
}
