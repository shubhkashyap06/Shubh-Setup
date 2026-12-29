// The laptop's sync behind a pipe, for planner/tests/laptop.test.js: one command a line in, one answer a line out.
#include "../src/sync.h"
#include "../src/remind.h"
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
extern "C" void remind_plan(void) {}
void remind_clock(int m, wchar_t *o, int n) { swprintf(o, n, L"%d:%02d", m / 60, m % 60); }
static void out(const wchar_t *w) { int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, 0, 0, 0, 0); char *a = (char *)malloc(n); WideCharToMultiByte(CP_UTF8, 0, w, -1, a, n, 0, 0); puts(a); fflush(stdout); free(a); }
static DWORD WINAPI hold(void *ms) { wchar_t q[MAX_PATH + 40]; plan_path(q); HANDLE f = CreateFileW(q, GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0); Sleep((DWORD)(INT_PTR)ms); CloseHandle(f); return 0; } // another program has the file for itself
int main() {
  static char line[4000000]; static Json page; wchar_t p[MAX_PATH + 40]; plan_path(p); DeleteFileW(p); SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, p); wcscat(p, L"\\ShubhSetup\\Sync.json"); DeleteFileW(p); srand(7);
  while (fgets(line, sizeof line, stdin)) {
    int k = MultiByteToWideChar(CP_UTF8, 0, line, -1, 0, 0); wchar_t *w = (wchar_t *)malloc(k * 2); MultiByteToWideChar(CP_UTF8, 0, line, -1, w, k); w[wcscspn(w, L"\r\n")] = 0; wchar_t *a = wcschr(w, ' '); if (a) *a++ = 0; else a = w + wcslen(w);
    if (!wcscmp(w, L"cloud")) { sync_cloud(a); out(L"ok"); }
    else if (!wcscmp(w, L"say")) { sync_say(a); out(L"ok"); } else if (!wcscmp(w, L"info")) { wchar_t *t = sync_info(); out(t); free(t); }
    else if (!wcscmp(w, L"watch")) { sync_watch(_wtoi(a)); out(L"ok"); } else if (!wcscmp(w, L"go")) { sync_quick(15000); wchar_t *t = sync_info(); out(t); free(t); }
    else if (!wcscmp(w, L"plan")) { plan_load(); if (!plan()) out(L"{}"); else { wchar_t *t = Json::line(plan()); out(t); free(t); } }
    else if (!wcscmp(w, L"write")) { wchar_t q[MAX_PATH + 40]; plan_path(q); out(file_put(q, a) ? L"ok" : L"no"); }          // somebody else writes the file
    else if (!wcscmp(w, L"hold")) { CloseHandle(CreateThread(0, 0, hold, (void *)(INT_PTR)_wtoi(a), 0, 0)); Sleep(100); out(L"ok"); } else if (!wcscmp(w, L"forget")) { page.clear(); out(L"ok"); }
    else if (!wcscmp(w, L"know")) { page.read(a); out(L"ok"); } else if (!wcscmp(w, L"take")) { bool mixed; bool ok = plan_take(a, page, mixed); out(!ok ? L"no" : mixed ? L"mixed" : L"ok"); page.read(a); }
    else if (!wcscmp(w, L"act")) {
      int n = _wtoi(a), t = today(); plan_load(); const J *l = at(plan(), L"items"), *it = nullptr; int c = 0; if (l) for (const J *x = l->first; x; x = x->next) c++; if (c) { c = rand() % c; it = l->first; while (c--) it = it->next; } wchar_t id[80] = L"", s[200]; if (it) lstrcpynW(id, str_at(it, L"id"), 80);
      switch (n % 9) { case 0: swprintf(s, 200, L"laptop %d at 6 pm", n); plan_say(s); break; case 1: swprintf(s, 200, L"laptop daily %d every day at 7 am", n); plan_say(s); break; case 2: case 3: if (*id) plan_tick(id, t + rand() % 9); break; case 4: water_add(250); break; case 5: water_undo(); break; case 6: mood_set(1 + rand() % 5); break; case 7: focus_start(25); break; default: if (*id && rand() % 3 == 0) plan_remove(P_ITEM, id); }
      out(L"ok"); }
    else if (!wcscmp(w, L"end")) { sync_finish(8000); out(L"ok"); break; } else out(L"?");
    free(w); }
  return 0;
}
