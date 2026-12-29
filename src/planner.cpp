// The planner page in a window of its own. The page (the folder "planner" of this project) is inside the program; the web engine
// that is part of Windows shows it. The plan itself lives in the plan file, which the widgets and the dog share, so what changes
// here shows there and the other way round. The engine only runs while this window is open, and sleeps while it is minimized.
#include "engine.h"
#include "plan.h"
#include "remind.h"
#include "sync.h"
#include "webview.h"
#include <dwmapi.h>
#include <propsys.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#define CLS L"ShubhSetupPlanner"
#define NAME L"shubh-setup.example"                        // not a real site: the engine answers it from the folder below
#define HOST L"https://" NAME L"/"
static const COLORREF NIGHT = RGB(5, 7, 11);

// ---- The page. A copy of it is kept in the app's own folder.
static bool own(wchar_t *p, const wchar_t *name) { // p: MAX_PATH + 80
  if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, p))) return false;
  wcscat(p, L"\\ShubhSetup"); CreateDirectoryW(p, 0); wcscat(p, name); return true;
}
static bool write(const wchar_t *path, const void *d, DWORD n) { HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD done = 0; if (f == INVALID_HANDLE_VALUE) return false; bool ok = WriteFile(f, d, n, &done, 0) && done == n; CloseHandle(f); return ok; }
static bool unpack() { // the engine reads the page from a folder. planner/tools/pack.mjs made the package: for each file two bytes for the length of its name, the name, four bytes for its size, the file
  HRSRC r = FindResourceW(0, MAKEINTRESOURCEW(7), (LPCWSTR)RT_RCDATA); const BYTE *d = r ? (const BYTE *)LockResource(LoadResource(0, r)) : nullptr; wchar_t p[MAX_PATH + 200], name[100], mark[20]; if (!d || !own(p, L"\\Planner")) return false;
  DWORD n = SizeofResource(0, r); ULONGLONG h = 14695981039346656037ULL; for (DWORD i = 0; i < n; i++) h = (h ^ d[i]) * 1099511628211ULL; swprintf(mark, 20, L"%016llx", h); size_t k = wcslen(p); wcscpy(p + k, L"\\version.txt"); wchar_t *was = file_text(p); bool same = was && !wcscmp(was, mark); free(was); if (same) return true;
  p[k] = 0; CreateDirectoryW(p, 0); wcscpy(p + k, L"\\version.txt"); DeleteFileW(p);
  for (DWORD i = 0; i + 2 <= n;) { int l = d[i] | d[i + 1] << 8; int m = MultiByteToWideChar(CP_UTF8, 0, (const char *)d + i + 2, l, name, 99); name[m] = 0; i += 2 + l; DWORD z = d[i] | d[i + 1] << 8 | d[i + 2] << 16 | (DWORD)d[i + 3] << 24; i += 4;
    p[k] = '\\'; wcscpy(p + k + 1, name); for (wchar_t *q = p + k + 1; *q; q++) if (*q == '/') { *q = 0; CreateDirectoryW(p, 0); *q = '\\'; } if (i + z > n || !write(p, d + i, z)) return false; i += z; }
  wcscpy(p + k, L"\\version.txt"); return file_put(p, mark);
}
static void sweep(const wchar_t *dir, int depth) { // the app's own folder only
  wchar_t p[900]; WIN32_FIND_DATAW f; if (depth > 20 || wcslen(dir) > 600) return;
  swprintf(p, 900, L"%ls\\*", dir); HANDLE h = FindFirstFileW(p, &f); if (h == INVALID_HANDLE_VALUE) return;
  do { if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..")) continue; swprintf(p, 900, L"%ls\\%ls", dir, f.cFileName); if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) sweep(p, depth + 1); else DeleteFileW(p); } while (FindNextFileW(h, &f));
  FindClose(h); RemoveDirectoryW(dir);
}
extern "C" void planner_close(void) { // waits until its files are free
  HWND w = FindWindowW(CLS, 0); DWORD id = 0; if (w) GetWindowThreadProcessId(w, &id); if (!w || id == GetCurrentProcessId()) return;
  HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, id); PostMessageW(w, WM_CLOSE, 0, 0); if (p) { WaitForSingleObject(p, 5000); CloseHandle(p); }
}
extern "C" void planner_forget(void) {
  wchar_t p[MAX_PATH + 80]; planner_close(); plan_forget(); sync_forget(); if (own(p, L"\\Planner")) sweep(p, 0);
  if (own(p, L"\\Web")) for (int i = 0; i < 10; i++) { sweep(p, 0); if (GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) break; Sleep(300); } // the engine takes a moment to let go
}

// ---- The window
static HWND win; static WvFrame *frame; static WvView *view; static WvView3 *view3; static int want = 0; static bool closing = false, failed = false, asleep = false; static const wchar_t *name_ = L"Planner";
static const wchar_t *VIEWS[] = {L"today", L"week", L"goals", L"habits", L"workout", L"focus", L"journal"};
// What the page finds when it starts (planner/js/host.js): "first" with the plan, and a way to talk to this window
static const wchar_t SCRIPT[] = L"if (window.top === window && location.host === '" NAME L"') window.ShubhHost = { name: 'windows', send: function (t) { window.chrome.webview.postMessage(t); }, on: function (f) { window.chrome.webview.addEventListener('message', function (e) { f(String(e.data)); }); }, first: ";
static wchar_t *quote(const wchar_t *s) { // as a JavaScript string
  size_t n = wcslen(s); wchar_t *o = (wchar_t *)malloc((n * 6 + 3) * sizeof(wchar_t)), *p = o; if (!o) return nullptr;
  for (*p++ = '"'; *s; s++) if (*s < 32 || *s == '"' || *s == '\\' || *s == '<' || *s == 0x2028 || *s == 0x2029) p += swprintf(p, 8, L"\\u%04x", *s); else *p++ = *s;
  *p++ = '"'; *p = 0; return o;
}
// Every plan that goes to the page has a number, and the page says which one it knew when it sends its own. So a change that a
// widget or the phone makes in the same moment is not lost: only what is new in the page goes in
static struct { int rev; wchar_t *text; } given[8]; static int rev = 0; static Json known;
static void send_plan() { // the whole plan, for the page
  wchar_t *t = plan() ? Json::text(planDoc.root) : nullptr; if (!t || !view) { free(t); return; }
  size_t n = wcslen(t) + 40; wchar_t *o = (wchar_t *)malloc(n * sizeof(wchar_t)); auto &g = given[++rev % 8]; free(g.text); g = {rev, t}; if (o) { swprintf(o, n, L"plan:%d%d:%ls", remind_plan_on() ? 1 : 0, rev, t); view->say(o); free(o); }
}
static bool take(const wchar_t *s) { // "12:{...}"
  const wchar_t *t = wcschr(s, ':'); if (!t) return true; int r = _wtoi(s); for (auto &g : given) if (g.text && g.rev == r) known.read(g.text); for (auto &g : given) if (g.rev <= r) { free(g.text); g.text = nullptr; } bool mixed; // after that the page's own last word counts
  if (!plan_take(t + 1, known, mixed)) return false;
  known.read(t + 1); if (mixed) send_plan(); return true;
}
static void send_sync() { wchar_t *t = sync_info(); size_t n = wcslen(t) + 10; wchar_t *o = (wchar_t *)malloc(n * sizeof(wchar_t)); if (o && view) { swprintf(o, n, L"sync:%ls", t); view->say(o); } free(o); free(t); }
static void web(const wchar_t *uri) { if (!wcsncmp(uri, L"https://", 8) || !wcsncmp(uri, L"http://", 7) || !wcsncmp(uri, L"mailto:", 7)) ShellExecuteW(win, L"open", uri, 0, 0, SW_SHOWNORMAL); }
static void fit() { if (!frame) return; RECT r; GetClientRect(win, &r); frame->bounds(r); }
static void in_browser() { // without the engine the page still opens in the normal browser, only not connected to the widgets
  wchar_t p[MAX_PATH + 80]; if (failed || !own(p, L"\\Planner\\index.html")) return;
  failed = true; ShowWindow(win, SW_HIDE); MessageBoxW(0, L"Windows' web engine (Microsoft Edge WebView2) is missing or does not start, so your planner opens in your browser instead.\n\nWhat you add there does not show in the widgets.", APP, MB_ICONINFORMATION);
  ShellExecuteW(0, L"open", p, 0, 0, SW_SHOWNORMAL); DestroyWindow(win);
}
static bool busy() { const J *a = at(at(plan(), L"focus"), L"active"); return a && a->t == J::OBJ; } // focus time is running, so the page has to keep counting
static void doze(bool on) { // minimized: the page stops, and then the engine sleeps too
  if (!frame || on == asleep) return;
  asleep = on; if (on) { frame->visible(FALSE); if (view3 && !busy()) view3->sleep(new Tell<HRESULT, BOOL>(ID_SLEEP, [](HRESULT, BOOL) {})); } else { if (view3) view3->wake(); frame->visible(TRUE); send_plan(); send_sync(); }
  sync_watch(on ? 0 : 1, win, WM_APP + 3);
}
static void heard(WvView *, WvText *a) {
  LPWSTR s = nullptr, u = nullptr; bool ours = SUCCEEDED(a->source(&u)) && u && !wcsncmp(u, HOST, wcslen(HOST)); CoTaskMemFree(u); if (!ours || FAILED(a->text(&s)) || !s) return;
  if (!wcsncmp(s, L"save:", 5)) { if (!take(s + 5) && !closing) SetTimer(win, 2, 2500, 0); else KillTimer(win, 2); }
  else if (!wcsncmp(s, L"remind:", 7)) remind_plan_set(s[7] == '1');
  else if (!wcsncmp(s, L"sync:", 5)) sync_say(s + 5); else if (!wcsncmp(s, L"cloud:", 6)) { sync_cloud(s + 6); sync_watch(1, win, WM_APP + 3); }
  else if (!wcsncmp(s, L"note:", 5)) { if (GetForegroundWindow() != win) { FLASHWINFO f = {sizeof f, win, FLASHW_TRAY | FLASHW_TIMERNOFG, 0, 0}; FlashWindowEx(&f); } }
  else if (!wcscmp(s, L"hidden:")) { if (closing) PostMessageW(win, WM_APP + 1, 0, 0); }
  else if (!wcscmp(s, L"ready:")) { frame->focus(0); SetTimer(win, 1, 60, 0); send_sync(); }
  CoTaskMemFree(s);
}
static void framed(HRESULT e, WvFrame *c) {
  if (FAILED(e) || !c || FAILED(c->view(&view)) || !view) { in_browser(); return; }
  frame = c; c->AddRef(); WvFrame2 *c2 = nullptr; if (SUCCEEDED(c->QueryInterface(ID_FRAME2, (void **)&c2))) { c2->back({255, 5, 7, 11}); c2->Release(); }
  WvSettings *s = nullptr; if (SUCCEEDED(view->settings(&s))) { s->set_status_line(FALSE); s->set_tools(FALSE); s->Release(); }
  INT64 t; wchar_t d[MAX_PATH + 80]; view->QueryInterface(ID_VIEW3, (void **)&view3); if (!view3 || !own(d, L"\\Planner") || FAILED(view3->folder(NAME, d, 0))) { in_browser(); return; }
  view->on_text(new Tell<WvView *, WvText *>(ID_TEXT, heard), &t);
  view->on_start(new Tell<WvView *, WvStart *>(ID_START, [](WvView *, WvStart *a) { // everything but the planner opens in the browser
    LPWSTR u = nullptr; if (FAILED(a->uri(&u)) || !u) return; if (wcsncmp(u, HOST, wcslen(HOST)) && wcsncmp(u, L"blob:", 5) && wcsncmp(u, L"data:", 5) && wcsncmp(u, L"about:", 6)) { a->cancel(TRUE); web(u); } CoTaskMemFree(u); }), &t);
  view->on_popup(new Tell<WvView *, WvPopup *>(ID_POPUP, [](WvView *, WvPopup *a) { LPWSTR u = nullptr; a->handled(TRUE); if (SUCCEEDED(a->uri(&u)) && u) web(u); CoTaskMemFree(u); }), &t);
  view->on_failed(new Tell<WvView *, WvFailed *>(ID_FAILED, [](WvView *, WvFailed *a) { int k = 9; a->kind(&k); if (k == 1) view->reload(); else if (!k) PostMessageW(win, WM_APP + 2, 0, 0); }), &t);
  plan_load(); for (int i = 0; plan_held() && i < 60; i++) { Sleep(50); plan_load(); }
  if (plan_held()) { ShowWindow(win, SW_HIDE); MessageBoxW(0, L"Another program is using your plan file, so the planner cannot open it now.\n\nThe file is Shubh Planner in your Documents folder. If that folder is in OneDrive, check that you are online. Then open the planner again.", APP, MB_ICONWARNING); DestroyWindow(win); return; }
  wchar_t *p = plan() ? Json::text(planDoc.root) : nullptr, *q = p ? quote(p) : _wcsdup(L"null"), *y = sync_info(); if (p) known.read(p);
  size_t n = wcslen(SCRIPT) + (q ? wcslen(q) : 0) + wcslen(y) + 200; wchar_t *js = (wchar_t *)malloc(n * sizeof(wchar_t)); if (js && q) { swprintf(js, n, L"%ls{ plan: %ls, remind: %ls, view: '%ls', sync: %ls } };", SCRIPT, q, remind_plan_on() ? L"true" : L"false", want > 0 && want < 7 ? VIEWS[want] : L"type", y); fit(); view->first_script(js, new Tell<HRESULT, LPCWSTR>(ID_SCRIPT, [](HRESULT, LPCWSTR) { if (view) view->go(HOST L"index.html"); })); } free(js); free(q); free(p); free(y); // the page only loads once the script is in place
}
static bool engine_at(const wchar_t *dir, wchar_t *dll) { swprintf(dll, MAX_PATH * 2, L"%ls\\EBWebView\\x64\\EmbeddedBrowserWebView.dll", dir); return GetFileAttributesW(dll) != INVALID_FILE_ATTRIBUTES; }
static bool find_engine(wchar_t *dll) { // Windows writes down where it is; if not, take the newest one in its usual place
  for (HKEY r : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) {
    HKEY k; wchar_t d[MAX_PATH] = L""; DWORD n = sizeof d; if (RegOpenKeyExW(r, L"SOFTWARE\\Microsoft\\EdgeUpdate\\ClientState\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}", 0, KEY_READ | KEY_WOW64_32KEY, &k)) continue;
    bool ok = !RegGetValueW(k, 0, L"EBWebView", RRF_RT_REG_SZ, 0, d, &n); RegCloseKey(k); if (ok && engine_at(d, dll)) return true; }
  wchar_t b[MAX_PATH], p[MAX_PATH * 2], best[MAX_PATH * 2] = L""; WIN32_FIND_DATAW f; if (FAILED(SHGetFolderPathW(0, CSIDL_PROGRAM_FILESX86, 0, 0, b))) return false;
  wcscat(b, L"\\Microsoft\\EdgeWebView\\Application"); swprintf(p, MAX_PATH * 2, L"%ls\\*.*.*.*", b); HANDLE h = FindFirstFileW(p, &f); if (h == INVALID_HANDLE_VALUE) return false;
  int top[4] = {}; do { int v[4] = {}; if (swscanf(f.cFileName, L"%d.%d.%d.%d", v, v + 1, v + 2, v + 3) != 4) continue; swprintf(p, MAX_PATH * 2, L"%ls\\%ls", b, f.cFileName); if (engine_at(p, dll) && memcmp(top, v, sizeof v) && (v[0] > top[0] || (v[0] == top[0] && (v[2] > top[2] || (v[2] == top[2] && v[3] > top[3]))))) { memcpy(top, v, sizeof v); wcscpy(best, dll); } } while (FindNextFileW(h, &f));
  FindClose(h); wcscpy(dll, best); return *best != 0;
}
static bool start_engine() {
  typedef HRESULT(STDMETHODCALLTYPE * Make)(bool, int, PCWSTR, IUnknown *, Heard<HRESULT, WvEngine *> *);
  wchar_t dll[MAX_PATH * 2], d[MAX_PATH + 80]; if (!find_engine(dll) || !own(d, L"\\Web")) return false;
  HMODULE m = LoadLibraryExW(dll, 0, LOAD_WITH_ALTERED_SEARCH_PATH); Make f = m ? (Make)(void *)GetProcAddress(m, "CreateWebViewEnvironmentWithOptionsInternal") : nullptr;
  return f && SUCCEEDED(f(true, 0, d, 0, new Tell<HRESULT, WvEngine *>(ID_ENGINE, [](HRESULT e, WvEngine *v) { if (FAILED(e) || !v || FAILED(v->frame(win, new Tell<HRESULT, WvFrame *>(ID_FRAME, framed)))) in_browser(); })));
}
static void own_button() { // its own button on the taskbar, and "Pin to taskbar" opens the planner again
  static const GUID G = {0x9f4c2855, 0x9f79, 0x4b39, {0xa8, 0xd0, 0xe1, 0xd4, 0x2d, 0xe1, 0xd5, 0xf3}}, ID = {0x886d8eeb, 0x8cf2, 0x4446, {0x8d, 0x02, 0xcd, 0xba, 0x1d, 0xbd, 0xcf, 0x99}};
  IPropertyStore *s; wchar_t me[MAX_PATH + 64], cmd[MAX_PATH + 90], ico[MAX_PATH + 70]; if (!GetModuleFileNameW(0, me, MAX_PATH) || FAILED(SHGetPropertyStoreForWindow(win, ID, (void **)&s))) return;
  swprintf(cmd, MAX_PATH + 90, L"\"%ls\" /planner", me); swprintf(ico, MAX_PATH + 70, L"%ls,-2", me); const struct { DWORD id; const wchar_t *v; } V[] = {{5, L"ShubhKashyap.ShubhSetup.Planner"}, {2, cmd}, {3, ico}, {4, L"Planner"}};
  for (auto &x : V) { PROPERTYKEY k = {G, x.id}; PROPVARIANT p; PropVariantInit(&p); p.vt = VT_LPWSTR; p.pwszVal = (LPWSTR)x.v; s->SetValue(k, p); } s->Release();
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  if (m == plan_message()) { if (a != GetCurrentProcessId() && !closing) { plan_load(); if (!asleep) send_plan(); } return 0; }
  switch (m) {
  case WM_SIZE: if (a == SIZE_MINIMIZED) doze(true); else { doze(false); fit(); } return 0;
  case WM_MOVE: if (frame) frame->moved(); return 0;
  case WM_SETFOCUS: if (frame) frame->focus(0); return 0;
  case WM_ERASEBKGND: { RECT r; GetClientRect(w, &r); FillRect((HDC)a, &r, (HBRUSH)GetClassLongPtrW(w, GCLP_HBRBACKGROUND)); return 1; }
  case WM_PAINT: { PAINTSTRUCT p; HDC d = BeginPaint(w, &p); RECT r; GetClientRect(w, &r); HFONT f = CreateFontW(-MulDiv(18, GetDeviceCaps(d, LOGPIXELSY), 96), 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); HGDIOBJ o = SelectObject(d, f); SetBkMode(d, TRANSPARENT); SetTextColor(d, RGB(150, 164, 196)); DrawTextW(d, L"Opening your planner...", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); SelectObject(d, o); DeleteObject(f); EndPaint(w, &p); return 0; }
  case WM_TIMER: if (a == 2) { KillTimer(w, 2); if (view) view->run(L"WP.store.change(function () {}, { silent: true })", nullptr); } else if (a == 1) { KillTimer(w, 1); fit(); } else if (a == 3) DestroyWindow(w); return 0; // 2: the file was busy, so once more
  case WM_APP: if (IsIconic(w)) ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); if (view && a < 7) { wchar_t t[30]; swprintf(t, 30, L"view:%ls", VIEWS[a]); view->say(t); } return 0;
  case WM_APP + 3: if (!asleep && !closing) send_sync(); return 0;
  case WM_CLOSE: { // out of sight at once; the page puts away what is still being typed, then it ends
    if (closing) return 0;
    closing = true; WINDOWPLACEMENT p = {sizeof p}; if (GetWindowPlacement(w, &p)) RegSetKeyValueW(HKEY_CURRENT_USER, ROOT, L"PlannerWindow", REG_BINARY, &p, sizeof p);
    ShowWindow(w, SW_HIDE); if (!frame || asleep) { DestroyWindow(w); return 0; } frame->visible(FALSE); SetTimer(w, 3, 2000, 0); return 0; }
  case WM_ENDSESSION: if (a && frame) { SendMessageW(w, WM_CLOSE, 0, 0); MSG q; DWORD t = GetTickCount(); while (GetTickCount() - t < 600 && IsWindow(w)) { while (PeekMessageW(&q, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&q); Sleep(10); } } return 0;
  case WM_APP + 1: DestroyWindow(w); return 0;
  case WM_APP + 2: // the engine broke down: start afresh, but only once
    if (closing) DestroyWindow(w); else if (want == -2) in_browser(); else { wchar_t me[MAX_PATH]; DestroyWindow(w); if (GetModuleFileNameW(0, me, MAX_PATH)) ShellExecuteW(0, 0, me, L"/planner -2", 0, SW_SHOWNORMAL); }
    return 0;
  case WM_DESTROY: if (frame) { frame->close(); frame->Release(); frame = nullptr; } PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
extern "C" int planner(HINSTANCE h, int v, int show) {
  if (HWND w = FindWindowW(CLS, 0)) { DWORD id; GetWindowThreadProcessId(w, &id); AllowSetForegroundWindow(id); SetForegroundWindow(w); PostMessageW(w, WM_APP, v, 0); return 0; }
  if (!unpack()) { MessageBoxW(0, L"The planner could not be put into its folder. Is the disk full?", APP, MB_ICONWARNING); return 1; }
  want = v; SetCurrentProcessExplicitAppUserModelID(L"ShubhKashyap.ShubhSetup.Planner");
  WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = h; c.lpszClassName = CLS; c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = LoadIconW(h, MAKEINTRESOURCEW(2)); c.hbrBackground = CreateSolidBrush(NIGHT); RegisterClassW(&c);
  RECT a; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); int aw = a.right - a.left, ah = a.bottom - a.top, ww = aw * 88 / 100, wh = ah * 90 / 100;
  win = CreateWindowExW(0, CLS, name_, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, a.left + (aw - ww) / 2, a.top + (ah - wh) / 2, ww, wh, 0, 0, h, 0); if (!win) return 1;
  BOOL dark = TRUE; COLORREF text = RGB(214, 222, 240); DwmSetWindowAttribute(win, 20, &dark, sizeof dark); DwmSetWindowAttribute(win, 35, &NIGHT, sizeof NIGHT); DwmSetWindowAttribute(win, 36, &text, sizeof text); own_button();
  WINDOWPLACEMENT p; DWORD n = sizeof p; if (!RegGetValueW(HKEY_CURRENT_USER, ROOT, L"PlannerWindow", RRF_RT_REG_BINARY, 0, &p, &n) && n == sizeof p && p.length == sizeof p) { if (p.showCmd == SW_SHOWMINIMIZED) p.showCmd = SW_SHOWNORMAL; p.flags = 0; SetWindowPlacement(win, &p); } else ShowWindow(win, show);
  SetForegroundWindow(win); UpdateWindow(win); if (!start_engine()) in_browser();
  MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
  sync_finish(6000); return 0;
}
