// Shubh Setup's settings. No admin, no service, no startup entry. Only touches HKEY_CURRENT_USER,
// its own Start menu shortcuts and its own scheduled reminders. Originals are saved before the first change.
#define COBJMACROS
#include "engine.h"
#include "remind.h"
#include <shlobj.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>

#define ADV L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced"
#define CDM L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager"
#define PERS L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"
#define BK ROOT L"\\Backup"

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
static BOOL restore(int i) {
  wchar_t id[8]; swprintf(id, 8, L"%d", i);
  BYTE b[1032]; DWORD *h = (DWORD *)b, n = sizeof b;
  if (RegGetValueW(HKEY_CURRENT_USER, BK, id, RRF_RT_REG_BINARY, 0, b, &n) || n < 8) return TRUE;
  LONG r = h[0] ? RegSetKeyValueW(HKEY_CURRENT_USER, T[i].key, T[i].name, h[1], b + 8, n - 8)
                : RegDeleteKeyValueW(HKEY_CURRENT_USER, T[i].key, T[i].name);
  if (r && r != ERROR_FILE_NOT_FOUND) return FALSE;
  RegDeleteKeyValueW(HKEY_CURRENT_USER, BK, id); return TRUE;
}

// Start menu shortcuts. Windows itself listens for their keys.
static BOOL link_path(const wchar_t *name, wchar_t *p) { // p: MAX_PATH * 2; no name: the folder
  if (FAILED(SHGetFolderPathW(0, CSIDL_PROGRAMS | CSIDL_FLAG_CREATE, 0, 0, p))) return FALSE;
  wcscat(p, L"\\" APP); if (name) { wcscat(p, L"\\"); wcscat(p, name); wcscat(p, L".lnk"); }
  return TRUE;
}
static BOOL has_link(const wchar_t *name) { wchar_t p[MAX_PATH * 2]; return link_path(name, p) && GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static void drop_link(const wchar_t *name) { wchar_t p[MAX_PATH * 2]; if (link_path(name, p) && DeleteFileW(p)) SHChangeNotify(SHCNE_DELETE, SHCNF_PATHW, p, 0); }
static BOOL put_link(const wchar_t *name, const wchar_t *target, const wchar_t *args, wchar_t key, int icon) { // icon: 0 the usual one
  wchar_t tgt[MAX_PATH * 2], out[MAX_PATH * 2]; IShellLinkW *s; IPersistFile *f;
  if (!link_path(0, out)) return FALSE;
  CreateDirectoryW(out, 0); link_path(name, out); ExpandEnvironmentStringsW(target, tgt, MAX_PATH * 2);
  if (FAILED(CoCreateInstance(&CLSID_ShellLink, 0, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&s))) return FALSE;
  IShellLinkW_SetPath(s, tgt); IShellLinkW_SetArguments(s, args); IShellLinkW_SetHotkey(s, MAKEWORD(key, HOTKEYF_CONTROL | HOTKEYF_ALT)); if (icon) IShellLinkW_SetIconLocation(s, tgt, -icon);
  HRESULT h = IShellLinkW_QueryInterface(s, &IID_IPersistFile, (void **)&f);
  if (SUCCEEDED(h)) { h = IPersistFile_Save(f, out, TRUE); IPersistFile_Release(f); }
  IShellLinkW_Release(s);
  if (SUCCEEDED(h)) SHChangeNotify(SHCNE_CREATE, SHCNF_PATHW, out, 0);
  return SUCCEEDED(h);
}
// Shortcuts and reminders need the program to stay put, so they start a copy in the user's own folder.
static BOOL home(wchar_t *p) {
  if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, p))) return FALSE;
  wcscat(p, L"\\ShubhSetup"); return TRUE;
}
BOOL installed(wchar_t *to) {
  wchar_t me[MAX_PATH]; WIN32_FILE_ATTRIBUTE_DATA a, b;
  if (!GetModuleFileNameW(0, me, MAX_PATH) || !home(to)) return FALSE;
  CreateDirectoryW(to, 0); wcscat(to, L"\\ShubhSetup.exe"); if (!_wcsicmp(me, to)) return TRUE;
  if (GetFileAttributesExW(me, GetFileExInfoStandard, &a) && GetFileAttributesExW(to, GetFileExInfoStandard, &b) && a.nFileSizeLow == b.nFileSizeLow && !CompareFileTime(&a.ftLastWriteTime, &b.ftLastWriteTime)) return TRUE;
  if (CopyFileW(me, to, FALSE)) return TRUE;
  live_close(); planner_close(); Sleep(200); return CopyFileW(me, to, FALSE); // the old copy was still running
}
void tidy(void) {
  wchar_t d[MAX_PATH * 2], f[MAX_PATH * 2];
  if (link_path(0, d)) RemoveDirectoryW(d); // only goes when empty
  if (state() & (BIT(G_ISLAND) | BIT(G_DOG) | BIT(G_PLAN) | BIT(G_WIDGETS)) || remind_any() || !home(d)) return;
  swprintf(f, MAX_PATH * 2, L"%ls\\ShubhSetup.exe", d); live_close(); planner_close();
  if (GetFileAttributesW(f) == INVALID_FILE_ATTRIBUTES) return;
  Sleep(200); DeleteFileW(f); RemoveDirectoryW(d); // stays when this very copy is the one running
}
void name_get(wchar_t *out) {
  DWORD n = NAME_ROOM * 2; if (RegGetValueW(HKEY_CURRENT_USER, ROOT, L"Name", RRF_RT_REG_SZ, 0, out, &n) || !*out) wcscpy(out, L"Gogo");
}
static void dog_links(BOOL on) {
  wchar_t n[NAME_ROOM], me[MAX_PATH + 64]; name_get(n); drop_link(n); drop_link(L"Reminders"); drop_link(L"Bindu");
  if (on && installed(me)) { put_link(n, me, L"/dog", 'P', 0); put_link(L"Reminders", me, L"/reminders", 'R', 0); }
}
void name_set(const wchar_t *in) {
  wchar_t old[NAME_ROOM], n[NAME_ROOM] = L""; int k = 0; name_get(old);
  while (*in == ' ') in++;
  for (; *in && k < 16; in++) if (*in >= ' ' && !wcschr(L"\\/:*?\"<>|&", *in)) n[k++] = *in; // it is also the name of a shortcut
  while (k && (n[k - 1] == ' ' || n[k - 1] == '.')) k--;
  n[k] = 0; if (!k) wcscpy(n, L"Gogo");
  if (!wcscmp(n, old)) return;
  BOOL on = (state() & BIT(G_DOG)) != 0; if (on) drop_link(old);
  RegSetKeyValueW(HKEY_CURRENT_USER, ROOT, L"Name", REG_SZ, n, (DWORD)(wcslen(n) + 1) * 2); if (on) dog_links(TRUE);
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
ULONGLONG clean(void) {
  wchar_t t[MAX_PATH]; FILETIME n; freed = 0;
  if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, t)) || wcslen(t) < 4) return 0;
  wcscat(t, L"\\Temp"); DWORD a = GetFileAttributesW(t); // the fixed folder, not whatever TEMP is set to
  if (a == INVALID_FILE_ATTRIBUTES || a & FILE_ATTRIBUTE_REPARSE_POINT) return 0;
  GetSystemTimeAsFileTime(&n); sweep(t, ft(n) - 7ULL * 24 * 3600 * 10000000, 0); return freed;
}

unsigned state(void) {
  unsigned on = 0; wchar_t v[NAME_ROOM];
  for (int i = 0; i < NT; i++) { swprintf(v, NAME_ROOM, L"%d", i); if (!RegGetValueW(HKEY_CURRENT_USER, BK, v, RRF_RT_ANY, 0, 0, 0)) on |= BIT(T[i].g); }
  if (!RegGetValueW(HKEY_CURRENT_USER, ROOT, L"Taskbar", RRF_RT_REG_DWORD, 0, 0, 0)) on |= BIT(G_HIDE);
  for (int i = 0; i < NL; i++) if (has_link(L_[i].file)) on |= BIT(G_KEYS);
  if (has_link(L"Island")) on |= BIT(G_ISLAND);
  if (has_link(L"Planner")) on |= BIT(G_PLAN);
  if (has_link(L"Widgets")) on |= BIT(G_WIDGETS);
  name_get(v); if (has_link(v)) on |= BIT(G_DOG);
  return on;
}
int apply(unsigned groups) {
  int bad = 0; wchar_t me[MAX_PATH + 64];
  for (int i = 0; i < NT; i++) if (groups >> T[i].g & 1) bad += !put(i);
  if (groups & BIT(G_KEYS)) for (int i = 0; i < NL; i++) bad += !put_link(L_[i].file, L_[i].target, L_[i].args, L_[i].key, 0);
  if (groups & (BIT(G_ISLAND) | BIT(G_DOG) | BIT(G_PLAN) | BIT(G_WIDGETS)) && !installed(me)) bad++;
  else {
    if (groups & BIT(G_ISLAND)) bad += !put_link(L"Island", me, L"/island", 'I', 0);
    if (groups & BIT(G_PLAN)) bad += !put_link(L"Planner", me, L"/planner", 'A', 2);
    if (groups & BIT(G_WIDGETS)) bad += !put_link(L"Widgets", me, L"/widgets", 'W', 3);
    if (groups & BIT(G_DOG)) dog_links(TRUE);
  }
  if (groups & BIT(G_HIDE)) bad += !bar_hide();
  if (groups & ~BIT(G_TEMP)) { DWORD v = 2; RegSetKeyValueW(HKEY_CURRENT_USER, ROOT, L"Version", REG_DWORD, &v, 4); }
  if (groups & BIT(G_TEMP)) clean();
  if (groups & ~BIT(G_TEMP)) refresh();
  return bad;
}
int undo(unsigned groups) {
  int bad = 0;
  if (groups & BIT(G_HIDE)) bar_back();
  for (int i = 0; i < NT; i++) if (groups >> T[i].g & 1) bad += !restore(i);
  if (groups & BIT(G_KEYS)) for (int i = 0; i < NL; i++) drop_link(L_[i].file);
  if (groups & BIT(G_ISLAND)) drop_link(L"Island");
  if (groups & BIT(G_PLAN)) drop_link(L"Planner");
  if (groups & BIT(G_WIDGETS)) drop_link(L"Widgets");
  if (groups & BIT(G_DOG)) dog_links(FALSE);
  if (groups == ALL) { live_close(); planner_forget(); remind_forget(); if (!bad) RegDeleteTreeW(HKEY_CURRENT_USER, ROOT); }
  tidy(); refresh(); return bad;
}
void upgrade(void) {
  if (has_link(L"Bindu")) apply(BIT(G_DOG)); // Gogo took over from Bindu in 1.6
  if (state() && RegGetValueW(HKEY_CURRENT_USER, ROOT, L"Version", RRF_RT_REG_DWORD, 0, 0, 0)) apply(BIT(G_PLAN) | BIT(G_WIDGETS)); // new in 2.0
}
