// Shubh Setup: applies Windows 11 productivity settings, then exits.
// No admin, no service, no startup entry. Only touches HKEY_CURRENT_USER
// and its own Start menu shortcuts. Originals are saved before the first change.
#ifndef UNICODE
#define UNICODE
#endif
#define COBJMACROS
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <stdio.h>
#include <wchar.h>

#define ADV L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced"
#define CDM L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager"
#define PERS L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"
#define APP L"Shubh Setup"
int live(HINSTANCE h, int mode); void live_close(void);
void ui_start(void); void ui_pet(HDC dc, int x, int y, float s);
void ui_button(HDC dc, const RECT *r, const wchar_t *t, int kind, UINT st, int on, float s);
#define ROOT L"Software\\ShubhSetup"
#define BK ROOT L"\\Backup"

enum { G_SPEED, G_TASKBAR, G_HIDE, G_COLOR, G_LEFT, G_CLOCK, G_QUIET, G_DEV, G_CLIP, G_DARK, G_KEYS, G_ISLAND, G_PET, G_TEMP, G_COUNT }; // keep KEYS, ISLAND, PET together
// What the big button applies. The two left out are a matter of taste.
#define USUAL (((1u << G_COUNT) - 1) & ~(1u << G_LEFT | 1u << G_CLOCK))
static const wchar_t *NAMES[G_COUNT] = {
  L"Faster menus, no transparency effects",
  L"Clean taskbar: smaller icons, no flashing, number badges or Task View",
  L"Taskbar hides until you move the pointer to it",
  L"Taskbar and Start take their colour from the wallpaper",
  L"Taskbar icons on the left (optional)",
  L"No clock on the taskbar (optional, the island shows the time while open)",
  L"Turn off tips, suggestions and suggested apps",
  L"Developer Explorer (file extensions, hidden files, End task)",
  L"Clipboard history (Win + V)",
  L"Dark mode",
  L"Shortcut keys: Ctrl+Alt+ T terminal, V VS Code, D Downloads, G GitHub, C Claude",
  L"Glass island: Ctrl+Alt+I opens and closes it",
  L"Bindu the pet: Ctrl+Alt+B opens and closes it",
  L"Delete temp files older than 7 days (undo cannot bring them back)",
};

typedef struct { int g; const wchar_t *key, *name; DWORD num; const wchar_t *str; } Tweak;
static const wchar_t SAVE[] = L"";  // only saved for undo: Windows itself changes these
#define DWM L"Software\\Microsoft\\Windows\\DWM"
#define ACC L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent"
static const Tweak T[] = { // append only: backups are stored by position
  {G_SPEED, L"Control Panel\\Desktop", L"MenuShowDelay", 0, L"50"},
  {G_SPEED, PERS, L"EnableTransparency", 0, 0},
  {G_TASKBAR, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", 1, 0},
  {G_TASKBAR, ADV, L"ShowTaskViewButton", 0, 0},
  {G_QUIET, CDM, L"SubscribedContent-338389Enabled", 0, 0},
  {G_QUIET, CDM, L"SubscribedContent-338393Enabled", 0, 0},
  {G_QUIET, CDM, L"SubscribedContent-353694Enabled", 0, 0},
  {G_QUIET, CDM, L"SubscribedContent-353696Enabled", 0, 0},
  {G_QUIET, CDM, L"SilentInstalledAppsEnabled", 0, 0},
  {G_QUIET, ADV, L"Start_IrisRecommendations", 0, 0},
  {G_DEV, ADV, L"HideFileExt", 0, 0},
  {G_DEV, ADV, L"Hidden", 1, 0},
  {G_DEV, ADV, L"LaunchTo", 1, 0},
  {G_DEV, ADV L"\\TaskbarDeveloperSettings", L"TaskbarEndTask", 1, 0},
  {G_CLIP, L"Software\\Microsoft\\Clipboard", L"EnableClipboardHistory", 1, 0},
  {G_DARK, PERS, L"AppsUseLightTheme", 0, 0},
  {G_DARK, PERS, L"SystemUsesLightTheme", 0, 0},
  {G_COLOR, DWM, L"AccentColor", 0, SAVE},
  {G_COLOR, DWM, L"ColorizationColor", 0, SAVE},
  {G_COLOR, DWM, L"ColorizationAfterglow", 0, SAVE},
  {G_COLOR, ACC, L"AccentPalette", 0, SAVE},
  {G_COLOR, ACC, L"AccentColorMenu", 0, SAVE},
  {G_COLOR, ACC, L"StartColorMenu", 0, SAVE},
  {G_COLOR, L"Control Panel\\Desktop", L"AutoColorization", 1, 0},
  {G_COLOR, PERS, L"ColorPrevalence", 1, 0},
  {G_TASKBAR, ADV, L"IconSizePreference", 0, 0}, // 0 always small, 1 never, 2 when full; older versions ignore it
  {G_TASKBAR, ADV, L"TaskbarBadges", 0, 0},
  {G_TASKBAR, ADV, L"TaskbarFlashing", 0, 0},
  {G_LEFT, ADV, L"TaskbarAl", 0, 0},
  {G_CLOCK, ADV, L"ShowSystrayDateTimeValueName", 0, 0},
};
#define NT ((int)(sizeof T / sizeof *T))

typedef struct { const wchar_t *file, *target, *args; wchar_t key; } Link;
static const Link L_[] = {
  {L"Terminal", L"%LOCALAPPDATA%\\Microsoft\\WindowsApps\\wt.exe", L"", 'T'},
  {L"VS Code", L"%LOCALAPPDATA%\\Programs\\Microsoft VS Code\\Code.exe", L"", 'V'},
  {L"Downloads", L"%WINDIR%\\explorer.exe", L"shell:Downloads", 'D'},
  {L"GitHub", L"%WINDIR%\\explorer.exe", L"https://github.com", 'G'},
  {L"Claude", L"%WINDIR%\\explorer.exe", L"https://claude.ai", 'C'},
};
#define NL ((int)(sizeof L_ / sizeof *L_))

// Backup value = DWORD existed, DWORD type, data...
static BOOL backup(int i) {
  wchar_t id[8]; swprintf(id, 8, L"%d", i);
  if (!RegGetValueW(HKEY_CURRENT_USER, BK, id, RRF_RT_ANY, 0, 0, 0)) return TRUE; // keep first original
  BYTE b[1032] = {0}; DWORD *h = (DWORD *)b, n = 1024, ty = 0;
  HKEY k; LONG r = RegOpenKeyExW(HKEY_CURRENT_USER, T[i].key, 0, KEY_READ, &k);
  if (!r) { r = RegQueryValueExW(k, T[i].name, 0, &ty, b + 8, &n); RegCloseKey(k); }
  if (r && r != ERROR_FILE_NOT_FOUND) return FALSE;
  h[0] = !r; h[1] = ty;
  return !RegSetKeyValueW(HKEY_CURRENT_USER, BK, id, REG_BINARY, b, r ? 8 : 8 + n);
}
static BOOL put(int i) {
  const Tweak *t = &T[i];
  if (!backup(i)) return FALSE; // never change what we cannot restore
  if (t->str == SAVE) return TRUE;
  if (t->str) return !RegSetKeyValueW(HKEY_CURRENT_USER, t->key, t->name, REG_SZ, t->str, (DWORD)(wcslen(t->str) + 1) * 2);
  return !RegSetKeyValueW(HKEY_CURRENT_USER, t->key, t->name, REG_DWORD, &t->num, 4);
}
static BOOL folder(wchar_t *p) {
  if (FAILED(SHGetFolderPathW(0, CSIDL_PROGRAMS | CSIDL_FLAG_CREATE, 0, 0, p))) return FALSE;
  wcscat(p, L"\\" APP); return TRUE;
}
static BOOL shortcut(const Link *l, const wchar_t *dir) {
  wchar_t tgt[MAX_PATH], out[MAX_PATH * 2]; IShellLinkW *s; IPersistFile *f;
  ExpandEnvironmentStringsW(l->target, tgt, MAX_PATH);
  swprintf(out, MAX_PATH * 2, L"%ls\\%ls.lnk", dir, l->file);
  if (FAILED(CoCreateInstance(&CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&s))) return FALSE;
  IShellLinkW_SetPath(s, tgt); IShellLinkW_SetArguments(s, l->args);
  IShellLinkW_SetHotkey(s, MAKEWORD(l->key, HOTKEYF_CONTROL | HOTKEYF_ALT));
  HRESULT h = IShellLinkW_QueryInterface(s, &IID_IPersistFile, (void **)&f);
  if (SUCCEEDED(h)) { h = IPersistFile_Save(f, out, TRUE); IPersistFile_Release(f); }
  IShellLinkW_Release(s);
  if (SUCCEEDED(h)) SHChangeNotify(SHCNE_CREATE, SHCNF_PATHW, out, 0);
  return SUCCEEDED(h);
}
// The island and pet shortcuts need the program to stay put, so it points at a copy.
static BOOL home(wchar_t *p) {
  if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, p))) return FALSE;
  wcscat(p, L"\\ShubhSetup"); return TRUE;
}
static BOOL add_live(const wchar_t *dir, const wchar_t *name, const wchar_t *arg, wchar_t key) {
  wchar_t me[MAX_PATH], to[MAX_PATH + 64];
  if (!GetModuleFileNameW(0, me, MAX_PATH) || !home(to)) return FALSE;
  CreateDirectoryW(to, 0); wcscat(to, L"\\ShubhSetup.exe");
  if (_wcsicmp(me, to)) { live_close(); Sleep(200); if (!CopyFileW(me, to, FALSE)) return FALSE; }
  Link l = {name, to, arg, key}; return shortcut(&l, dir);
}
static void refresh(void) {
  DWORD_PTR r; const wchar_t *a[] = {L"ImmersiveColorSet", L"TraySettings", L"Policy"};
  for (int i = 0; i < 3; i++) SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)a[i], SMTO_ABORTIFHUNG, 1000, &r);
  SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, 0, 0);
}
// The taskbar's own auto-hide switch, through the documented call.
static UINT bar(DWORD msg, LPARAM state) { APPBARDATA d = {sizeof d}; d.hWnd = FindWindowW(L"Shell_TrayWnd", 0); d.lParam = state; return (UINT)SHAppBarMessage(msg, &d); }
static BOOL bar_hide(void) {
  DWORD was = bar(ABM_GETSTATE, 0);
  if (RegGetValueW(HKEY_CURRENT_USER, ROOT, L"Taskbar", RRF_RT_REG_DWORD, 0, 0, 0) && RegSetKeyValueW(HKEY_CURRENT_USER, ROOT, L"Taskbar", REG_DWORD, &was, 4)) return FALSE;
  bar(ABM_SETSTATE, was | ABS_AUTOHIDE); return TRUE;
}
static void bar_back(void) {
  DWORD was, n = 4; if (RegGetValueW(HKEY_CURRENT_USER, ROOT, L"Taskbar", RRF_RT_REG_DWORD, 0, &was, &n)) return;
  bar(ABM_SETSTATE, was); RegDeleteKeyValueW(HKEY_CURRENT_USER, ROOT, L"Taskbar");
}
// Temp files: only this user's own Temp folder, only what is over 7 days old by both dates.
// Files in use stay, and links to other folders are never followed.
static ULONGLONG freed;
static ULONGLONG ft(FILETIME t) { return (ULONGLONG)t.dwHighDateTime << 32 | t.dwLowDateTime; }
static void sweep(const wchar_t *dir, ULONGLONG limit, int depth) {
  wchar_t p[1024]; WIN32_FIND_DATAW f; if (depth > 24 || wcslen(dir) > 700) return;
  swprintf(p, 1024, L"%ls\\*", dir); HANDLE h = FindFirstFileW(p, &f); if (h == INVALID_HANDLE_VALUE) return;
  do {
    if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..") || f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
    BOOL old = ft(f.ftCreationTime) < limit && ft(f.ftLastWriteTime) < limit;
    swprintf(p, 1024, L"%ls\\%ls", dir, f.cFileName);
    if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { sweep(p, limit, depth + 1); if (old) RemoveDirectoryW(p); } // only goes when empty
    else if (old && DeleteFileW(p)) freed += (ULONGLONG)f.nFileSizeHigh << 32 | f.nFileSizeLow;
  } while (FindNextFileW(h, &f));
  FindClose(h);
}
static void clean(void) {
  wchar_t t[MAX_PATH]; FILETIME n; freed = 0;
  if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, t)) || wcslen(t) < 4) return;
  wcscat(t, L"\\Temp"); DWORD a = GetFileAttributesW(t); // the fixed folder, not whatever TEMP is set to
  if (a == INVALID_FILE_ATTRIBUTES || a & FILE_ATTRIBUTE_REPARSE_POINT) return;
  GetSystemTimeAsFileTime(&n); sweep(t, ft(n) - 7ULL * 24 * 3600 * 10000000, 0);
}
static int apply(unsigned mask) { // returns number of failures
  int bad = 0;
  for (int i = 0; i < NT; i++) if (mask >> T[i].g & 1) bad += !put(i);
  if (mask >> G_KEYS & 7) {
    wchar_t d[MAX_PATH + 64];
    if (!folder(d)) bad++;
    else {
      CreateDirectoryW(d, 0);
      if (mask >> G_KEYS & 1) for (int i = 0; i < NL; i++) bad += !shortcut(&L_[i], d);
      if (mask >> G_ISLAND & 1) bad += !add_live(d, L"Island", L"/island", 'I');
      if (mask >> G_PET & 1) bad += !add_live(d, L"Bindu", L"/pet", 'B');
    }
  }
  if (mask >> G_HIDE & 1) bad += !bar_hide();
  if (mask >> G_TEMP & 1) clean();
  if (mask == 1u << G_TEMP) return bad; // nothing to undo
  DWORD one = 1; RegSetKeyValueW(HKEY_CURRENT_USER, ROOT, L"Applied", REG_DWORD, &one, 4);
  refresh(); return bad;
}
static BOOL applied(void) { return !RegGetValueW(HKEY_CURRENT_USER, ROOT, L"Applied", RRF_RT_REG_DWORD, 0, 0, 0); }
static int undo(void) {
  int bad = 0; bar_back();
  for (int i = 0; i < NT; i++) {
    wchar_t id[8]; swprintf(id, 8, L"%d", i);
    BYTE b[1032]; DWORD *h = (DWORD *)b, n = sizeof b;
    if (RegGetValueW(HKEY_CURRENT_USER, BK, id, RRF_RT_REG_BINARY, 0, b, &n) || n < 8) continue;
    LONG r = h[0] ? RegSetKeyValueW(HKEY_CURRENT_USER, T[i].key, T[i].name, h[1], b + 8, n - 8)
                  : RegDeleteKeyValueW(HKEY_CURRENT_USER, T[i].key, T[i].name);
    if (r && r != ERROR_FILE_NOT_FOUND) bad++;
    else RegDeleteKeyValueW(HKEY_CURRENT_USER, BK, id);
  }
  if (!bad) { RegDeleteKeyW(HKEY_CURRENT_USER, BK); RegDeleteKeyW(HKEY_CURRENT_USER, ROOT); }
  wchar_t d[MAX_PATH + 64], f[MAX_PATH * 2];
  live_close();
  if (folder(d)) {
    for (int i = 0; i < NL + 2; i++) {
      swprintf(f, MAX_PATH * 2, L"%ls\\%ls.lnk", d, i < NL ? L_[i].file : i == NL ? L"Island" : L"Bindu");
      if (DeleteFileW(f)) SHChangeNotify(SHCNE_DELETE, SHCNF_PATHW, f, 0);
    }
    RemoveDirectoryW(d); // only succeeds when empty
  }
  if (home(d)) {
    swprintf(f, MAX_PATH * 2, L"%ls\\ShubhSetup.exe", d); Sleep(200);
    DeleteFileW(f); RemoveDirectoryW(d); // stays if undo was started from this very copy
  }
  refresh(); return bad;
}

static HWND box[G_COUNT]; static HFONT font, big; static int dpi = 96;
#define S(x) MulDiv(x, dpi, 96)
static HWND mk(HWND w, const wchar_t *c, const wchar_t *t, DWORD st, int x, int y, int cx, int cy, int id, HFONT f) {
  HWND h = CreateWindowW(c, t, WS_CHILD | WS_VISIBLE | st, S(x), S(y), S(cx), S(cy), w, (HMENU)(INT_PTR)id, 0, 0);
  SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE); return h;
}
static void done(HWND w, int bad, const wchar_t *ok) {
  wchar_t m[300], f[60] = L""; if (freed) swprintf(f, 60, L" %.1f MB of temp files deleted.", freed / 1048576.0);
  if (bad) swprintf(m, 300, L"Finished, but Windows blocked %d change(s). The rest worked.\n\nSign out and back in to see everything.", bad);
  else swprintf(m, 300, L"%ls%ls\n\nSign out and back in to see everything.", ok, f);
  MessageBoxW(w, m, APP, bad ? MB_ICONWARNING : MB_ICONINFORMATION);
  DestroyWindow(w);
}
// Ids: 1 the big button, 2 Esc, 3 show the choices, 4 apply only what is ticked, 5 startup apps, 6 island and pet, 7 temp files.
#define WST (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN)
#define SMALL 304
#define TALL (SMALL + 4 + G_COUNT * 26 + 62)
static HWND more; static BOOL was; static HBRUSH bg;
static void size(HWND w, int h) {
  RECT r = {0, 0, S(610), S(h)}; AdjustWindowRect(&r, WST, FALSE);
  SetWindowPos(w, 0, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
  case WM_CREATE: {
    BOOL dark = TRUE; DwmSetWindowAttribute(w, 20, &dark, sizeof dark); // dark title bar
    was = applied();
    mk(w, L"STATIC", APP, 0, 104, 28, 440, 38, 0, big);
    mk(w, L"STATIC", was ? L"Your setup is on. One click puts your old settings back."
                         : L"By Shubh Kashyap. One click sets up the laptop and clears old temp files.", 0, 105, 66, 480, 22, 0, font);
    mk(w, L"BUTTON", was ? L"Undo everything" : L"Set up my laptop", BS_DEFPUSHBUTTON | WS_TABSTOP, 24, 112, 562, 68, 1, font);
    mk(w, L"BUTTON", L"Choose what changes", WS_TABSTOP, 24, 194, 276, 40, 3, font);
    mk(w, L"BUTTON", L"Show island and Bindu", WS_TABSTOP, 310, 194, 276, 40, 6, font);
    mk(w, L"BUTTON", L"Clean temp files", WS_TABSTOP, 24, 242, 276, 40, 7, font);
    mk(w, L"BUTTON", L"Startup apps", WS_TABSTOP, 310, 242, 276, 40, 5, font);
    for (int i = 0; i < G_COUNT; i++) {
      box[i] = mk(w, L"BUTTON", NAMES[i], BS_AUTOCHECKBOX | WS_TABSTOP, 24, SMALL + i * 26, 562, 25, 100 + i, font);
      SendMessageW(box[i], BM_SETCHECK, USUAL >> i & 1 ? BST_CHECKED : BST_UNCHECKED, 0); ShowWindow(box[i], SW_HIDE);
    }
    more = mk(w, L"BUTTON", L"Apply only these", WS_TABSTOP, 24, SMALL + 6 + G_COUNT * 26, 180, 40, 4, font); ShowWindow(more, SW_HIDE);
    return 0; }
  case WM_PAINT: { PAINTSTRUCT p; HDC d = BeginPaint(w, &p); ui_pet(d, S(22), S(18), dpi / 96.f); EndPaint(w, &p); return 0; }
  case WM_CTLCOLORSTATIC: SetBkMode((HDC)a, TRANSPARENT); SetTextColor((HDC)a, RGB(240, 243, 255)); return (LRESULT)bg;
  case WM_NOTIFY: {
    NMCUSTOMDRAW *n = (NMCUSTOMDRAW *)b; if (n->hdr.code != (UINT)NM_CUSTOMDRAW) break;
    if (n->dwDrawStage != CDDS_PREPAINT && n->dwDrawStage != CDDS_PREERASE) return CDRF_DODEFAULT;
    wchar_t t[120]; RECT r; GetWindowTextW(n->hdr.hwndFrom, t, 120); GetClientRect(n->hdr.hwndFrom, &r); int id = (int)n->hdr.idFrom;
    ui_button(n->hdc, &r, t, id == 1 ? 0 : id >= 100 ? 2 : 1, n->uItemState, id >= 100 && SendMessageW(n->hdr.hwndFrom, BM_GETCHECK, 0, 0) == BST_CHECKED, dpi / 96.f);
    return CDRF_SKIPDEFAULT; }
  case WM_COMMAND:
    switch (LOWORD(a)) {
    case 1:
      if (was) done(w, undo(), L"Your earlier settings are back.");
      else done(w, apply(USUAL), L"Done. Your laptop is set up.");
      break;
    case 2: DestroyWindow(w); break;
    case 3: {
      BOOL on = !IsWindowVisible(box[0]);
      for (int i = 0; i < G_COUNT; i++) ShowWindow(box[i], on ? SW_SHOW : SW_HIDE);
      ShowWindow(more, on ? SW_SHOW : SW_HIDE); size(w, on ? TALL : SMALL); break; }
    case 4: {
      unsigned k = 0; for (int i = 0; i < G_COUNT; i++) if (SendMessageW(box[i], BM_GETCHECK, 0, 0) == BST_CHECKED) k |= 1u << i;
      if (k) done(w, apply(k), L"Done. Your choices are applied.");
      break; }
    case 5: ShellExecuteW(w, 0, L"ms-settings:startupapps", 0, 0, SW_SHOWNORMAL); break;
    case 6: { wchar_t me[MAX_PATH]; if (GetModuleFileNameW(0, me, MAX_PATH)) ShellExecuteW(w, 0, me, L"/live", 0, SW_SHOWNORMAL); break; }
    case 7: {
      if (MessageBoxW(w, L"Delete your temp files that are older than 7 days?\n\nFiles in use are skipped. Deleted files cannot be brought back.", APP, MB_YESNO | MB_ICONQUESTION) != IDYES) break;
      wchar_t t[80]; clean(); swprintf(t, 80, L"Done. %.1f MB freed.", freed / 1048576.0); MessageBoxW(w, t, APP, MB_ICONINFORMATION); }
    }
    return 0;
  case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
int WINAPI wWinMain(HINSTANCE h, HINSTANCE p, LPWSTR cmd, int show) {
  CoInitialize(0);
  if (!wcscmp(cmd, L"/apply")) return apply(USUAL);
  if (!wcscmp(cmd, L"/undo")) return undo();
  SetProcessDPIAware();
  if (!wcscmp(cmd, L"/island")) return live(h, 1);
  if (!wcscmp(cmd, L"/pet")) return live(h, 2);
  if (!wcscmp(cmd, L"/live")) return live(h, 3);
  InitCommonControls(); ui_start();
  HDC dc = GetDC(0); dpi = GetDeviceCaps(dc, LOGPIXELSY); ReleaseDC(0, dc);
  font = CreateFontW(-S(14), 0, 0, 0, 400, 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI");
  big = CreateFontW(-S(28), 0, 0, 0, 600, 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI");
  WNDCLASSW c = {0}; c.lpfnWndProc = proc; c.hInstance = h; c.lpszClassName = L"ShubhSetup";
  c.hbrBackground = bg = CreateSolidBrush(RGB(18, 23, 46)); c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = LoadIcon(0, IDI_APPLICATION);
  RegisterClassW(&c);
  HWND w = CreateWindowW(L"ShubhSetup", APP, WST, CW_USEDEFAULT, CW_USEDEFAULT, 0, 0, 0, 0, h, 0);
  size(w, SMALL);
  ShowWindow(w, show); MSG m;
  while (GetMessageW(&m, 0, 0, 0) > 0) if (!IsDialogMessageW(w, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
  CoUninitialize(); return 0;
}
