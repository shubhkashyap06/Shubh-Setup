#include "plan.h"
#include "engine.h"
#include "remind.h"
#include "say.h"
#include "sync.h"
#include <shlobj.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

// ---- JSON
void *Json::take(size_t n) {
  n = (n + 7) & ~(size_t)7;
  if (!b || b->used + n > b->size) { size_t z = n > 32000 ? n : 32000; Block *k = (Block *)malloc(sizeof(Block) + z); if (!k) ExitProcess(8); k->next = b; k->used = 0; k->size = z; b = k; }
  void *r = (char *)(b + 1) + b->used; b->used += n; return r;
}
void Json::clear() { while (b) { Block *n = b->next; free(b); b = n; } root = nullptr; }
const wchar_t *Json::keep(const wchar_t *s, int n) { if (n < 0) n = (int)wcslen(s); wchar_t *r = (wchar_t *)take((n + 1) * sizeof(wchar_t)); memcpy(r, s, n * sizeof(wchar_t)); r[n] = 0; return r; }
J *Json::make(J::Type t) { J *v = (J *)take(sizeof(J)); memset(v, 0, sizeof *v); v->t = t; v->s = L""; return v; }
J *Json::num(double v) { J *j = make(J::NUM); wchar_t t[40]; if (v == floor(v) && fabs(v) < 1e15) swprintf(t, 40, L"%.0f", v); else swprintf(t, 40, L"%.10g", v); j->n = v; j->s = keep(t); return j; }
J *Json::str(const wchar_t *s) { J *j = make(J::STR); j->s = keep(s); return j; }
J *Json::yes(bool v) { J *j = make(J::BOOL); j->b = v; return j; }
static const wchar_t *skip(const wchar_t *p) { while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++; return p; }
const wchar_t *Json::quoted() { // p stands on the opening quote
  const wchar_t *e = ++p; while (*e && *e != '"') e += *e == '\\' && e[1] ? 2 : 1;
  if (!*e) return nullptr;
  wchar_t *r = (wchar_t *)take((e - p + 1) * sizeof(wchar_t)), *o = r;
  while (p < e) {
    if (*p != '\\') { *o++ = *p++; continue; }
    p++; wchar_t c = *p++;
    if (c == 'u') { wchar_t h[5] = {}; for (int i = 0; i < 4; i++) { if (!iswxdigit(p[i])) return nullptr; h[i] = p[i]; } p += 4; *o++ = (wchar_t)wcstoul(h, nullptr, 16); }
    else *o++ = c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' ? '\b' : c == 'f' ? '\f' : c;
  }
  *o = 0; p = e + 1; return r;
}
J *Json::value() {
  p = skip(p); if (++deep > 60) return nullptr;
  J *v = nullptr;
  if (*p == '{' || *p == '[') {
    bool obj = *p == '{'; wchar_t end = obj ? '}' : ']'; v = make(obj ? J::OBJ : J::ARR); p = skip(p + 1);
    if (*p == end) p++;
    else for (;;) {
      const wchar_t *k = nullptr; if (obj) { p = skip(p); if (*p != '"' || !(k = quoted())) return nullptr; p = skip(p); if (*p++ != ':') return nullptr; }
      J *c = value(); if (!c) return nullptr;
      c->k = k; push(v, c); p = skip(p);
      if (*p == ',') { p++; continue; }
      if (*p++ != end) return nullptr;
      break;
    }
  } else if (*p == '"') { const wchar_t *s = quoted(); if (s) { v = make(J::STR); v->s = s; } }
  else if (!wcsncmp(p, L"true", 4)) { v = yes(true); p += 4; } else if (!wcsncmp(p, L"false", 5)) { v = yes(false); p += 5; }
  else if (!wcsncmp(p, L"null", 4)) { v = make(J::NIL); p += 4; }
  else if (*p == '-' || iswdigit(*p)) { wchar_t *e; double d = wcstod(p, &e); if (e > p) { v = make(J::NUM); v->n = d; v->s = keep(p, (int)(e - p)); p = e; } }
  deep--; return v;
}
bool Json::read(const wchar_t *t) { clear(); p = t; deep = 0; J *v = value(); if (!v || *skip(p)) { clear(); return false; } root = v; return true; }
J *Json::push(J *a, J *v) { v->next = nullptr; if (a->last) a->last->next = v; else a->first = v; a->last = v; return v; }
void Json::drop(J *o, const wchar_t *k) {
  if (!o) return;
  for (J *v = o->first, *was = nullptr; v; was = v, v = v->next) if (!wcscmp(v->k ? v->k : L"", k)) { (was ? was->next : o->first) = v->next; if (o->last == v) o->last = was; return; }
}
void Json::cut(J *a, J *gone) { for (J *v = a->first, *was = nullptr; v; was = v, v = v->next) if (v == gone) { if (was) was->next = v->next; else a->first = v->next; if (a->last == v) a->last = was; return; } }
J *Json::put(J *o, const wchar_t *k, J *v) {
  v->k = k; for (J *x = o->first, *was = nullptr; x; was = x, x = x->next) if (!wcscmp(x->k ? x->k : L"", k)) { v->k = x->k; v->next = x->next; (was ? was->next : o->first) = v; if (o->last == x) o->last = v; return v; }
  v->k = keep(k); return push(o, v);
}
struct Out { wchar_t *p; size_t n, room; void add(const wchar_t *s, size_t k) { if (n + k + 1 > room) { room = (n + k + 1) * 2; p = (wchar_t *)realloc(p, room * sizeof(wchar_t)); if (!p) ExitProcess(8); } memcpy(p + n, s, k * sizeof(wchar_t)); n += k; p[n] = 0; } void add(const wchar_t *s) { add(s, wcslen(s)); } };
static void write_text(Out &o, const wchar_t *s) {
  o.add(L"\"", 1);
  for (; *s; s++) {
    wchar_t c = *s, e[8]; bool half = (c >= 0xd800 && c < 0xdc00 && !(s[1] >= 0xdc00 && s[1] < 0xe000)) || (c >= 0xdc00 && c < 0xe000);
    if (c >= 0xd800 && c < 0xdc00 && !half) { o.add(s, 2); s++; continue; }
    if (c == '"' || c == '\\') { e[0] = '\\'; e[1] = c; o.add(e, 2); } else if (c == '\n') o.add(L"\\n", 2); else if (c == '\t') o.add(L"\\t", 2); else if (c == '\r') o.add(L"\\r", 2);
    else if (c < 32 || half || c == 0x2028 || c == 0x2029) { swprintf(e, 8, L"\\u%04x", c); o.add(e, 6); } else o.add(&c, 1);
  }
  o.add(L"\"", 1);
}
static void write(Out &o, const J *v, int d) {
  if (v->t == J::ARR || v->t == J::OBJ) {
    bool obj = v->t == J::OBJ; if (!v->first) { o.add(obj ? L"{}" : L"[]", 2); return; }
    o.add(obj ? L"{" : L"[", 1);
    for (const J *c = v->first; c; c = c->next) { if (d >= 0) o.add(L"\n", 1); for (int i = 0; i <= d; i++) o.add(L" ", 1); if (obj) { write_text(o, c->k ? c->k : L""); o.add(L": ", d < 0 ? 1 : 2); } write(o, c, d < 0 ? d : d + 1); if (c->next) o.add(L",", 1); } // d < 0: on one line
    if (d >= 0) o.add(L"\n", 1); for (int i = 0; i < d; i++) o.add(L" ", 1);
    o.add(obj ? L"}" : L"]", 1); return;
  }
  if (v->t == J::STR) write_text(o, v->s); else o.add(v->t == J::NUM ? v->s : v->t == J::BOOL ? v->b ? L"true" : L"false" : L"null");
}
wchar_t *Json::text(const J *v) { Out o = {}; o.add(L"", 0); write(o, v, 0); return o.p; }
wchar_t *Json::line(const J *v) { Out o = {}; o.add(L"", 0); write(o, v, -1); return o.p; }
J *Json::copy(const J *v) { J *n = make(v->t); n->b = v->b; n->n = v->n; if (v->t == J::STR || v->t == J::NUM) n->s = keep(v->s); for (const J *c = v->first; c; c = c->next) { J *x = copy(c); if (c->k) x->k = keep(c->k); push(n, x); } return n; }
J *at(const J *o, const wchar_t *k) { if (o && o->t == J::OBJ) for (J *v = o->first; v; v = v->next) if (v->k && !wcscmp(v->k, k)) return v; return nullptr; }
const wchar_t *str_at(const J *o, const wchar_t *k) { J *v = at(o, k); return v && v->t == J::STR ? v->s : L""; }
double num_at(const J *o, const wchar_t *k, double none) { J *v = at(o, k); return v && v->t == J::NUM ? v->n : none; }
static bool truth(const J *v) { return v && (v->t == J::BOOL ? v->b : v->t == J::NUM ? v->n != 0 : v->t == J::STR ? *v->s != 0 : v->t != J::NIL); }
bool on_at(const J *o, const wchar_t *k) { return truth(at(o, k)); }

// ---- Days
int day_from(int y, int m, int d) { y -= m <= 2; int e = (y >= 0 ? y : y - 399) / 400; unsigned q = y - e * 400, s = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return e * 146097 + (int)(q * 365 + q / 4 - q / 100 + s) - 719468; }
void day_parts(int z, int &y, int &m, int &d) { z += 719468; int e = (z >= 0 ? z : z - 146096) / 146097; unsigned o = z - e * 146097, q = (o - o / 1460 + o / 36524 - o / 146096) / 365, r = o - (365 * q + q / 4 - q / 100), k = (5 * r + 2) / 153; d = r - (153 * k + 2) / 5 + 1; m = k < 10 ? k + 3 : k - 9; y = (int)q + e * 400 + (m <= 2); }
int weekday(int day) { return ((day + 4) % 7 + 7) % 7; }
int month_days(int y, int m) { return m == 12 ? 31 : day_from(y, m + 1, 1) - day_from(y, m, 1); }
int today() { SYSTEMTIME t; GetLocalTime(&t); return day_from(t.wYear, t.wMonth, t.wDay); }
int minute_now() { SYSTEMTIME t; GetLocalTime(&t); return t.wHour * 60 + t.wMinute; }
double now_ms() { FILETIME f; GetSystemTimeAsFileTime(&f); return (double)((((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime) - 116444736000000000ULL) / 10000); }
void day_text(int day, wchar_t *o) { int y, m, d; day_parts(day, y, m, d); swprintf(o, 11, L"%04d-%02d-%02d", y, m, d); }
void day_words(int day, const wchar_t *pic, wchar_t *o, int n) { int y, m, d; day_parts(day, y, m, d); SYSTEMTIME t = {(WORD)y, (WORD)m, 0, (WORD)d, 12, 0, 0, 0}; if (!GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &t, pic, o, n, 0)) day_text(day, o); }
static int read_day(const wchar_t *s) { // 2027-01-31
  for (int i = 0; i < 10; i++) if (i == 4 || i == 7 ? s[i] != '-' : !iswdigit(s[i])) return 0;
  int y = _wtoi(s), m = _wtoi(s + 5), d = _wtoi(s + 8); return s[10] || y < 1901 || y > 2199 || m < 1 || m > 12 || d < 1 || d > month_days(y, m) ? 0 : day_from(y, m, d);
}
int day_at(const J *o, const wchar_t *k) { return read_day(str_at(o, k)); }
int week_start(const J *p) {
  double v = num_at(at(p, L"profile"), L"weekStart", -1); if (v == 0 || v == 1 || v == 6) return (int)v;
  wchar_t w[4] = L""; GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_IFIRSTDAYOFWEEK, w, 4); return *w == '6' ? 0 : *w == '5' ? 6 : 1; // Windows counts from Monday
}

// ---- The file
Json planDoc; static J *data = nullptr; static FILETIME stamp; static DWORD bytes; static HANDLE gate = 0; static bool broken = false, held = false; // broken: it is there but no plan. held: another program has it open
UINT plan_message() { static UINT m = RegisterWindowMessageW(L"ShubhSetupPlan"); return m; }
void plan_path(wchar_t *o) { if (FAILED(SHGetFolderPathW(0, CSIDL_PERSONAL | CSIDL_FLAG_CREATE, 0, 0, o))) *o = 0; wcscat(o, L"\\Shubh Planner.json"); }
bool plan_exists() { wchar_t p[MAX_PATH + 40]; plan_path(p); return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
const J *plan() { return data; }
bool plan_held() { return held; }
J *plan_edit() { return data; }
static J *inside(J *root) { J *d = at(root, L"data"); return !wcscmp(str_at(root, L"app"), L"ambitious-planner") && d && d->t == J::OBJ ? d : at(root, L"items") && at(root, L"profile") ? root : nullptr; }
wchar_t *file_text(const wchar_t *path) { // the whole file as text
  HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); if (f == INVALID_HANDLE_VALUE) return nullptr;
  DWORD n = GetFileSize(f, 0), got = 0; char *a = n < 200000000 ? (char *)malloc(n + 1) : nullptr; wchar_t *w = nullptr;
  if (a && ReadFile(f, a, n, &got, 0) && got == n) { char *s = a; if (n >= 3 && !memcmp(a, "\xef\xbb\xbf", 3)) { s += 3; n -= 3; } int k = n ? MultiByteToWideChar(CP_UTF8, 0, s, n, 0, 0) : 0; w = (wchar_t *)malloc((k + 1) * sizeof(wchar_t)); if (w) { if (k) MultiByteToWideChar(CP_UTF8, 0, s, n, w, k); w[k] = 0; } }
  free(a); CloseHandle(f); return w;
}
bool plan_load() {
  wchar_t p[MAX_PATH + 40]; plan_path(p); WIN32_FILE_ATTRIBUTE_DATA a; broken = held = false;
  if (!GetFileAttributesExW(p, GetFileExInfoStandard, &a)) { bool had = data != nullptr; planDoc.clear(); data = nullptr; bytes = 0; return had; }
  if (data && a.nFileSizeLow == bytes && !CompareFileTime(&a.ftLastWriteTime, &stamp)) return false;
  wchar_t *t = file_text(p); if (!t) { held = true; return false; }
  Json test; J *d = test.read(t) ? inside(test.root) : nullptr;
  if (!d) { broken = true; free(t); return false; }
  planDoc.read(t); data = inside(planDoc.root); free(t); stamp = a.ftLastWriteTime; bytes = a.nFileSizeLow; return true;
}
static bool own(wchar_t *p, const wchar_t *name) { if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, p))) return false; wcscat(p, L"\\ShubhSetup"); CreateDirectoryW(p, 0); wcscat(p, name); return true; }
void plan_forget() { wchar_t p[MAX_PATH + 60]; if (own(p, L"\\Planner copy.json")) DeleteFileW(p); }
static void daily(const wchar_t *p) { // once a day, before the first change, the file as it was is copied aside
  wchar_t c[MAX_PATH + 60]; WIN32_FILE_ATTRIBUTE_DATA a; FILETIME f; SYSTEMTIME s, n; if (!own(c, L"\\Planner copy.json")) return; GetLocalTime(&n);
  if (GetFileAttributesExW(c, GetFileExInfoStandard, &a) && FileTimeToLocalFileTime(&a.ftCreationTime, &f) && FileTimeToSystemTime(&f, &s) && s.wDay == n.wDay && s.wMonth == n.wMonth && s.wYear == n.wYear) return;
  DeleteFileW(c); if (CopyFileW(p, c, FALSE)) { HANDLE h = CreateFileW(c, FILE_WRITE_ATTRIBUTES, 7, 0, OPEN_EXISTING, 0, 0); if (h != INVALID_HANDLE_VALUE) { GetSystemTimeAsFileTime(&f); SetFileTime(h, &f, 0, &f); CloseHandle(h); } }
}
static bool put_new(const wchar_t *path, const wchar_t *text) { // next to it first
  int k = (int)wcslen(text), n = WideCharToMultiByte(CP_UTF8, 0, text, k, 0, 0, 0, 0); char *a = (char *)malloc(n + 1); if (!a) return false;
  WideCharToMultiByte(CP_UTF8, 0, text, k, a, n, 0, 0); HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD done = 0; bool ok = f != INVALID_HANDLE_VALUE && WriteFile(f, a, n, &done, 0) && (int)done == n && FlushFileBuffers(f);
  if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
  free(a); if (!ok) DeleteFileW(path); return ok;
}
static bool swap_in(const wchar_t *from, const wchar_t *to) { for (int i = 0; i < 12; i++) { if (MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true; Sleep(40); } DeleteFileW(from); return false; } // another program may hold it for a moment
bool file_put(const wchar_t *path, const wchar_t *text) { wchar_t t[MAX_PATH + 60]; swprintf(t, MAX_PATH + 60, L"%ls.new", path); return put_new(t, text) && swap_in(t, path); }
static bool put_file(const wchar_t *text, bool bad) { // bad: what is there now is no plan, so it is put aside
  wchar_t p[MAX_PATH + 40], t[MAX_PATH + 50]; plan_path(p); swprintf(t, MAX_PATH + 50, L"%ls.new", p); if (!put_new(t, text)) return false;
  if (bad) { wchar_t w[MAX_PATH + 60]; swprintf(w, MAX_PATH + 60, L"%.*ls (unreadable).json", (int)wcslen(p) - 5, p); MoveFileExW(p, w, MOVEFILE_REPLACE_EXISTING); } else daily(p);
  return swap_in(t, p);
}
void plan_stamp(wchar_t *o) { wchar_t p[MAX_PATH + 40]; plan_path(p); WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExW(p, GetFileExInfoStandard, &a)) { wcscpy(o, L"none"); return; } swprintf(o, 40, L"%08lx%08lx-%lx", a.ftLastWriteTime.dwHighDateTime, a.ftLastWriteTime.dwLowDateTime, a.nFileSizeLow); }
double plan_came() { wchar_t p[MAX_PATH + 40]; plan_path(p); WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExW(p, GetFileExInfoStandard, &a)) return 0; auto ms = [](FILETIME f) { return (double)((((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime) - 116444736000000000ULL) / 10000); }; return max(ms(a.ftLastWriteTime), ms(a.ftCreationTime)); } // a copied file keeps the day it was written, but not the day it was made
bool plan_lock(int ms) { if (!gate) gate = CreateMutexW(0, FALSE, L"Local\\ShubhSetupPlan"); return WaitForSingleObject(gate, ms) != WAIT_TIMEOUT; }
static const wchar_t *BLANK = L"{\"app\": \"ambitious-planner\", \"v\": 1, \"saved\": \"\", \"data\": {\"v\": 1, \"profile\": {}, \"items\": [], \"water\": {}, \"habits\": [], \"goals\": [], \"focus\": {\"sessions\": [], \"active\": null}, \"journal\": {}, \"workout\": {}}}"; // what is left out here the planner fills in by itself
J *plan_read(Json &d, bool *bad) {
  wchar_t p[MAX_PATH + 40]; plan_path(p); wchar_t *t = file_text(p); for (int i = 0; !t && i < 20 && plan_exists(); i++) { Sleep(50); t = file_text(p); } if (!t && plan_exists()) return nullptr;
  J *r = t && d.read(t) ? inside(d.root) : nullptr; if (bad) *bad = t && !r; free(t); if (!r) { d.read(BLANK); r = inside(d.root); } return r;
}
static void dated(Json &d) { SYSTEMTIME t; GetSystemTime(&t); wchar_t s[32]; swprintf(s, 32, L"%04d-%02d-%02dT%02d:%02d:%02d.%03dZ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds); if (at(d.root, L"data")) d.put(d.root, L"saved", d.str(s)); }
bool plan_write(Json &d, bool bad) { dated(d); wchar_t *t = Json::text(d.root); bool ok = put_file(t, bad); free(t); return ok; }
void plan_tell() { PostMessageW(HWND_BROADCAST, plan_message(), GetCurrentProcessId(), 0); }
bool plan_open() {
  if (!plan_lock(3000)) return false;
  plan_load(); for (int i = 0; held && i < 20; i++) { Sleep(50); plan_load(); }
  if (held) { ReleaseMutex(gate); return false; }
  if (!data || broken) { planDoc.read(BLANK); data = inside(planDoc.root); }
  wchar_t s[40]; plan_stamp(s); sync_before(data, s); return true;
}
static bool saved(bool ok) {
  bytes = 0; plan_load(); for (int i = 0; ok && held && i < 20; i++) { Sleep(50); plan_load(); }
  if (ok) { wchar_t s[40]; plan_stamp(s); sync_after(held ? nullptr : data, s); } ReleaseMutex(gate); if (ok) { plan_tell(); remind_plan(); } return ok;
}
void plan_leave() { ReleaseMutex(gate); }
bool plan_save() { dated(planDoc); wchar_t *o = Json::text(planDoc.root); bool ok = put_file(o, broken); free(o); return saved(ok); }
bool plan_take(const wchar_t *text, Json &base, bool &mixed) {
  mixed = false; Json j; J *mine = j.read(text) ? inside(j.root) : nullptr; if (!mine || !plan_open()) return false;
  Recs now, knew, page; now.cut(data); if (base.root) knew.cut(inside(base.root)); mixed = !now.same(knew); if (!mixed) return saved(put_file(text, broken)); // the usual case
  page.cut(mine); recs_changed(knew, page, [&](const wchar_t *p, const Rec *r) { rec_put(planDoc, data, p, r ? r->v : nullptr, r ? r->i : -1); }); return plan_save(); // the phone or a widget was faster: only what changed in the page goes in
}
static const wchar_t *new_id() { static wchar_t o[24]; static unsigned n = GetTickCount() ^ GetCurrentProcessId() * 2654435761u; ULONGLONG v = (ULONGLONG)now_ms(); wchar_t *p = o + 23; *p = 0; n = n * 1664525 + 1013904223;
  unsigned r = n ^ n >> 13; for (int i = 0; i < 6; i++) { *--p = L"0123456789abcdefghijklmnopqrstuvwxyz"[r % 36]; r = r / 36 + n; } while (v) { *--p = L"0123456789abcdefghijklmnopqrstuvwxyz"[v % 36]; v /= 36; } return p; }

// ---- Repeats, the same rules as in the planner
bool occurs(const J *it, int day) {
  int from = day_at(it, L"date"); if (!from) return false;
  const J *r = at(it, L"repeat"); if (!r || r->t != J::OBJ) { int e = day_at(it, L"end"); return e ? day >= from && day <= e : day == from; }
  int until = day_at(r, L"until"); if (day < from || (until && day > until)) return false;
  wchar_t t[11]; day_text(day, t); if (const J *s = at(it, L"skip")) for (const J *x = s->first; x; x = x->next) if (!wcscmp(x->s, t)) return false;
  int every = (int)num_at(r, L"every", 1), y, m, d, fy, fm, fd; if (every < 1) every = 1;
  const wchar_t *f = str_at(r, L"freq"); day_parts(day, y, m, d); day_parts(from, fy, fm, fd);
  if (!wcscmp(f, L"day")) return (day - from) % every == 0;
  if (!wcscmp(f, L"week")) {
    const J *l = at(r, L"days"); bool in = false; if (l && l->first) { for (const J *x = l->first; x; x = x->next) in |= (int)x->n == weekday(day); } else in = weekday(day) == weekday(from);
    auto monday = [](int k) { return k - (weekday(k) + 6) % 7; }; return in && (monday(day) - monday(from)) / 7 % every == 0;
  }
  int last = month_days(y, m);
  if (!wcscmp(f, L"month")) {
    if (((y - fy) * 12 + m - fm) % every) return false;
    int nth = (int)num_at(r, L"nth", 0); if (nth) return weekday(day) == (int)num_at(r, L"wd", -1) && (nth < 0 ? d + 7 > last : (d + 6) / 7 == nth);
    if (!wcscmp(str_at(r, L"dom"), L"last")) return d == last;
    int dom = (int)num_at(r, L"dom", 0); return d == min(dom ? dom : fd, last);
  }
  return !wcscmp(f, L"year") && (y - fy) % every == 0 && m == fm && d == min(fd, last);
}
int time_on(const J *it, int day) { return at(it, L"end") && day_at(it, L"end") && day != day_at(it, L"date") ? -1 : (int)num_at(it, L"time", -1); }
static bool marked(const J *map, int day) { wchar_t t[11]; day_text(day, t); return on_at(map, t); }
bool done_on(const J *it, int day) { return at(it, L"repeat") && at(it, L"repeat")->t == J::OBJ ? marked(at(it, L"doneOn"), day) : on_at(it, L"done"); }
static double order(const J *it, int day) {
  int t = time_on(it, day); if (t >= 0) return t;
  if (day_at(it, L"end") && day != day_at(it, L"date")) return -1;
  const wchar_t *p = str_at(it, L"part"); return !wcscmp(p, L"morning") ? 539.5 : !wcscmp(p, L"afternoon") ? 839.5 : !wcscmp(p, L"evening") ? 1139.5 : 5000;
}
static int sorted(Occ *o, int n, int max, const Occ &x, bool byDay) { // keeps the first max in order
  int i = min(n, max); while (i > 0 && (byDay && o[i - 1].day != x.day ? o[i - 1].day > x.day : o[i - 1].order > x.order)) { if (i < max) o[i] = o[i - 1]; i--; }
  if (i < max) o[i] = x;
  return n + 1;
}
int plan_day(int day, Occ *o, int max) {
  int n = 0, i = 0; const J *l = at(data, L"items"); if (!l) return 0;
  for (const J *it = l->first; it; it = it->next, i++) if (occurs(it, day)) n = sorted(o, n, max, {it, day, time_on(it, day), done_on(it, day), order(it, day), i}, false);
  return n;
}
int plan_late(Occ *o, int max) {
  int n = 0, i = 0, t = today(); const J *l = at(data, L"items"); if (!l) return 0;
  for (const J *it = l->first; it; it = it->next, i++) {
    int d = day_at(it, L"date"), e = day_at(it, L"end"); if (!d || (e ? e : d) >= t || on_at(it, L"done") || on_at(it, L"cal") || truth(at(it, L"repeat"))) continue;
    n = sorted(o, n, max, {it, d, time_on(it, d), false, order(it, d), i}, true);
  }
  return n;
}
static J *by_id(const J *list, const wchar_t *id) { if (list) for (J *v = list->first; v; v = v->next) if (!wcscmp(str_at(v, L"id"), id)) return v; return nullptr; }
const J *plan_item(const J *p, const wchar_t *id) { return by_id(at(p, L"items"), id); }
static J *need(J *o, const wchar_t *k, J::Type t) { J *v = at(o, k); return v && v->t == t ? v : planDoc.put(o, k, planDoc.make(t)); }
static void flip(J *o, const wchar_t *map, int day) { wchar_t t[11]; day_text(day, t); J *m = need(o, map, J::OBJ); if (on_at(m, t)) Json::drop(m, t); else planDoc.put(m, t, planDoc.num(1)); }
void plan_tick(const wchar_t *id, int day) {
  plan_change([&](J *d) {
    J *it = by_id(at(d, L"items"), id); if (!it) return;
    if (truth(at(it, L"repeat"))) { flip(it, L"doneOn", day); return; }
    bool on = !on_at(it, L"done"); wchar_t t[11]; day_text(today(), t); planDoc.put(it, L"done", planDoc.yes(on)); planDoc.put(it, L"doneAt", on ? planDoc.str(t) : planDoc.make(J::NIL));
  });
}
bool plan_next(int day, int minute, int &d, int &m, const J *of) {
  const J *l = at(of ? of : data, L"items"); if (!l) return false;
  for (int k = day; k < day + 40; k++) {
    int best = 9999; for (const J *it = l->first; it; it = it->next) { int t = time_on(it, k); if (t >= 0 && t < best && (k > day || t > minute) && occurs(it, k) && !done_on(it, k)) best = t; }
    if (best < 9999) { d = k; m = best; return true; }
  }
  return false;
}

// ---- Habits, water, goals, workouts, mood
bool habit_due(const J *h, int day) { const J *l = at(h, L"days"); int n = 0; bool in = false; if (l) for (const J *x = l->first; x; x = x->next) { n++; in |= (int)x->n == weekday(day); } return !n || n == 7 || in; }
int habit_streak(const J *h, int day) {
  const J *log = at(h, L"log"); int made = day_at(h, L"created"), d = day, n = 0; if (!marked(log, d)) d--;
  for (int i = 0; i < 4000; i++, d--) { bool on = marked(log, d); if (made && d < made && !on) break; if (on) { n++; continue; } if (habit_due(h, d)) break; }
  return n;
}
void habit_tick(const wchar_t *id, int day) { plan_change([&](J *d) { if (J *h = by_id(at(d, L"habits"), id)) flip(h, L"log", day); }); }
static const double OZ = 29.5735;
bool water_oz() { return !wcscmp(str_at(at(data, L"profile"), L"unit"), L"oz"); }
double water_target() { return num_at(at(data, L"profile"), L"target", 2000); }
double water_glass() { const J *g = at(at(data, L"profile"), L"glass"); return water_oz() ? num_at(g, L"oz", 8) * OZ : num_at(g, L"ml", 250); }
static const J *glasses(int day) { wchar_t t[11]; day_text(day, t); return at(at(data, L"water"), t); }
double water_on(int day) { double n = 0; if (const J *l = glasses(day)) for (const J *x = l->first; x; x = x->next) n += num_at(x, L"ml", 0); return n; }
int water_count(int day) { int n = 0; if (const J *l = glasses(day)) for (const J *x = l->first; x; x = x->next) n++; return n; }
bool water_add(double ml, wchar_t *id) { return plan_change([&](J *d) { const wchar_t *k = new_id(); if (id) lstrcpynW(id, k, 24); wchar_t t[11]; day_text(today(), t); J *g = Json::push(need(need(d, L"water", J::OBJ), t, J::ARR), planDoc.make(J::OBJ)); planDoc.put(g, L"id", planDoc.str(k)); planDoc.put(g, L"ml", planDoc.num(ml)); }); }
void water_undo() { plan_change([&](J *d) { wchar_t t[11]; day_text(today(), t); J *w = at(d, L"water"), *l = at(w, t); if (!l || !l->last) return; Json::cut(l, l->last); if (!l->first) Json::drop(w, t); }); }
static int plan_year() { SYSTEMTIME t; GetLocalTime(&t); return max(2027, (int)t.wYear); }
static void amount(double n, wchar_t *o, int k) { swprintf(o, k, L"%.2f", n); wchar_t *e = o + wcslen(o); while (e[-1] == '0') *--e = 0; if (e[-1] == '.') e[-1] = 0; }
double goal_part(const J *g, wchar_t *w, int n) {
  *w = 0; const J *t = at(g, L"target"), *s = at(g, L"steps"); int linked = -1, all = 0, done = 0; wchar_t a[30], b[30];
  if (*str_at(g, L"habitId")) if (const J *h = by_id(at(data, L"habits"), str_at(g, L"habitId"))) { linked = 0; if (const J *l = at(h, L"log")) for (const J *x = l->first; x; x = x->next) linked += truth(x) && _wtoi(x->k) == plan_year(); }
  if (t && t->t == J::OBJ && num_at(t, L"n", 0) > 0) {
    double have = linked >= 0 ? linked : num_at(t, L"have", 0); amount(have, a, 30); amount(num_at(t, L"n", 0), b, 30); const wchar_t *u = str_at(t, L"unit");
    if (*u && wcschr(L"$\u20ac\u00a3\u00a5\u20b9", *u)) swprintf(w, n, L"%lc%ls of %lc%ls", *u, a, *u, b); else swprintf(w, n, L"%ls of %ls%ls%ls", a, b, *u ? L" " : L"", u);
    return min(1., have / num_at(t, L"n", 1));
  }
  if (linked >= 0) { swprintf(w, n, linked == 1 ? L"%d time" : L"%d times", linked); return -1; }
  if (s) for (const J *x = s->first; x; x = x->next) { all++; done += on_at(x, L"done"); }
  if (!all) return -1;
  swprintf(w, n, all == 1 ? L"%d of %d step" : L"%d of %d steps", done, all); return (double)done / all;
}
void finished_days(int year, bool *o) {
  memset(o, 0, 366); int first = day_from(year, 1, 1), n = day_from(year + 1, 1, 1) - first; auto mark = [&](int d) { if (d >= first && d < first + n) o[d - first] = true; };
  auto keys = [&](const J *m) { if (m) for (const J *x = m->first; x; x = x->next) if (truth(x) && x->k) mark(read_day(x->k)); }; auto list = [&](const J *o, const wchar_t *k) { const J *l = at(o, k); return l ? l->first : nullptr; };
  for (const J *it = list(data, L"items"); it; it = it->next) if (truth(at(it, L"repeat"))) keys(at(it, L"doneOn")); else if (on_at(it, L"done")) mark(day_at(it, L"doneAt") ? day_at(it, L"doneAt") : day_at(it, L"date"));
  for (const J *h = list(data, L"habits"); h; h = h->next) keys(at(h, L"log"));
  for (const J *g = list(data, L"goals"); g; g = g->next) { keys(at(g, L"marks")); for (const J *s = list(g, L"steps"); s; s = s->next) if (on_at(s, L"done")) mark(day_at(s, L"doneAt")); }
  for (const J *f = list(at(data, L"focus"), L"sessions"); f; f = f->next) mark(day_at(f, L"date"));
  for (const J *w = list(at(data, L"workout"), L"sessions"); w; w = w->next) if (list(w, L"sets")) mark(day_at(w, L"date"));
}
int sets_in(const J *l) { int n = 0; if (l) for (const J *x = l->first; x; x = x->next) n += (int)num_at(x, L"sets", 0); return n; }
const J *workout_plan(int day, bool &rest) {
  const J *w = at(data, L"workout"), *v; wchar_t t[11], k[2] = {(wchar_t)('0' + weekday(day)), 0}; day_text(day, t); v = at(at(w, L"dates"), t); if (!v) v = at(at(w, L"week"), k);
  rest = v && !wcscmp(v->s, L"rest"); return v && !rest && *v->s ? by_id(at(w, L"plans"), v->s) : nullptr;
}
const J *workout_done(int day) { const J *l = at(at(data, L"workout"), L"sessions"), *o = nullptr; if (l) for (const J *s = l->first; s; s = s->next) if (day_at(s, L"date") == day) o = s; return o; }
bool workout_over(const J *s, int day) { const J *l = at(s, L"sets"); return l && l->first && (on_at(s, L"done") || day < today()); }
int mood_on(int day) { wchar_t t[11]; day_text(day, t); return (int)num_at(at(at(data, L"journal"), t), L"mood", 0); }
void mood_set(int mood) {
  plan_change([&](J *d) { wchar_t t[11]; day_text(today(), t); J *j = need(d, L"journal", J::OBJ), *e = need(j, t, J::OBJ); bool off = (int)num_at(e, L"mood", 0) == mood; const wchar_t *x = str_at(e, L"text");
    if (off && !*x) { Json::drop(j, t); return; } if (!at(e, L"text")) planDoc.put(e, L"text", planDoc.str(L"")); planDoc.put(e, L"mood", off ? planDoc.make(J::NIL) : planDoc.num(mood)); });
}
int score(int &done, int &all) {
  static Occ o[80]; int t = today(), n = min(80, plan_day(t, o, 80)); double got = 0; done = all = n; done = 0; for (int i = 0; i < n; i++) done += o[i].done;
  if (const J *h = at(data, L"habits")) for (const J *x = h->first; x; x = x->next) if (habit_due(x, t)) { all++; done += marked(at(x, L"log"), t); }
  if (!all && water_on(t) <= 0) return -1;
  got = done + min(1., water_on(t) / max(1., water_target())); return (int)(got * 100 / (all + 1) + .5);
}

// ---- Adding
bool plan_add(const Plan &p, wchar_t *id) {
  if (p.kind == P_WATER) return water_add(p.ml, id);
  return plan_change([&](J *d) {
    const wchar_t *k = new_id(); if (id) lstrcpynW(id, k, 24);
    wchar_t t[11]; J *x = planDoc.make(J::OBJ); planDoc.put(x, L"id", planDoc.str(k));
    J *days = planDoc.make(J::ARR); for (int i = 0; i < 7; i++) if (p.days >> i & 1) Json::push(days, planDoc.num(i));
    if (p.kind == P_HABIT) { day_text(today(), t); planDoc.put(x, L"name", planDoc.str(p.title)); planDoc.put(x, L"days", p.freq == WEEKLY ? days : planDoc.make(J::ARR)); planDoc.put(x, L"created", planDoc.str(t)); planDoc.put(x, L"log", planDoc.make(J::OBJ)); Json::push(need(d, L"habits", J::ARR), x); return; }
    planDoc.put(x, L"title", planDoc.str(p.title)); if (p.day) day_text(p.day, t); planDoc.put(x, L"date", p.day ? planDoc.str(t) : planDoc.make(J::NIL));
    planDoc.put(x, L"time", p.time >= 0 ? planDoc.num(p.time) : planDoc.make(J::NIL)); planDoc.put(x, L"dur", p.dur > 0 && p.time >= 0 ? planDoc.num(p.dur) : planDoc.make(J::NIL)); planDoc.put(x, L"done", planDoc.yes(false));
    if (p.part && p.time < 0) planDoc.put(x, L"part", planDoc.str(p.part == 1 ? L"morning" : p.part == 2 ? L"afternoon" : L"evening"));
    if (p.freq && p.day) {
      static const wchar_t *F[] = {L"", L"day", L"week", L"month", L"year"}; J *r = planDoc.make(J::OBJ); planDoc.put(r, L"freq", planDoc.str(F[p.freq])); if (p.every > 1) planDoc.put(r, L"every", planDoc.num(p.every));
      if (p.freq == WEEKLY) planDoc.put(r, L"days", days);
      if (p.freq == MONTHLY) { int y, m, k; day_parts(p.day, y, m, k); planDoc.put(r, L"dom", planDoc.num(k)); }
      planDoc.put(x, L"repeat", r); planDoc.put(x, L"skip", planDoc.make(J::ARR)); planDoc.put(x, L"doneOn", planDoc.make(J::OBJ));
    }
    Json::push(need(d, L"items", J::ARR), x);
  });
}
void plan_remove(int kind, const wchar_t *id) {
  plan_change([&](J *d) {
    if (kind != P_WATER) { J *l = at(d, kind == P_HABIT ? L"habits" : L"items"), *v = by_id(l, id); if (v) Json::cut(l, v); return; }
    J *w = at(d, L"water"); if (w) for (J *day = w->first; day; day = day->next) if (J *v = by_id(day, id)) { Json::cut(day, v); if (!day->first) Json::drop(w, day->k); return; }
  });
}
void plan_words(const Plan &p, wchar_t *o, int n) {
  static const wchar_t *D[] = {L"Sun", L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat"}; wchar_t when[80] = L"", t[40] = L"";
  if (p.kind == P_WATER) { if (water_oz()) swprintf(o, n, L"%.0f oz of water", p.ml / OZ); else swprintf(o, n, L"%.0f ml of water", p.ml); return; }
  if (p.freq == DAILY) { if (p.every > 1) swprintf(when, 80, p.every == 2 ? L"every other day" : L"every %d days", p.every); else wcscpy(when, L"every day"); }
  else if (p.freq == WEEKLY) { wcscpy(when, p.every == 2 ? L"every other " : L"every "); if (p.days == 0x3e) wcscat(when, L"weekday"); else if (p.days == 0x41) wcscat(when, L"weekend"); else { bool f = true; for (int i = 1; i <= 7; i++) if (p.days >> i % 7 & 1) { if (!f) wcscat(when, L", "); wcscat(when, D[i % 7]); f = false; } } }
  else if (p.freq) wcscpy(when, p.freq == MONTHLY ? L"every month" : L"every year");
  else if (!p.day) wcscpy(when, L"for later"); else if (p.day == today()) wcscpy(when, p.part == 3 && p.time < 0 ? L"tonight" : L"today"); else if (p.day == today() + 1) wcscpy(when, L"tomorrow"); else day_words(p.day, L"ddd, d MMM", when, 80);
  if (p.kind == P_HABIT) { swprintf(o, n, L"Habit: %ls, %ls", p.title, p.freq ? when : L"every day"); return; }
  if (p.time >= 0) { wchar_t c[24]; remind_clock(p.time, c, 24); swprintf(t, 40, L" at %ls", c); }
  swprintf(o, n, L"%ls, %ls%ls", p.title, when, t);
}
extern "C" int plan_add_words(const wchar_t *w) { return plan_say(w); }
int plan_say(const wchar_t *w) { Plan p[6]; SYSTEMTIME t; GetLocalTime(&t); plan_load(); int n = read_plans(w, t, p, 6); if (!n) return 1; for (int i = 0; i < n; i++) if (!plan_add(p[i])) return 3; return 0; }

// ---- Focus
static double fEnd = 0, fLen = 0, fStart = 0; static bool fOver = false; // milliseconds
int focus_left() { double n = now_ms(); return fEnd > n ? (int)ceil((fEnd - n) / 1000) : 0; }
int focus_length() { return (int)(fLen / 1000); }
static int day_of_ms(double ms) { ULONGLONG v = (ULONGLONG)ms * 10000 + 116444736000000000ULL; FILETIME f = {(DWORD)v, (DWORD)(v >> 32)}, l; SYSTEMTIME t; FileTimeToLocalFileTime(&f, &l); FileTimeToSystemTime(&l, &t); return day_from(t.wYear, t.wMonth, t.wDay); }
static void based(double ms, wchar_t *o) { wchar_t t[24], *p = t + 23; *p = 0; ULONGLONG v = (ULONGLONG)ms; do { *--p = L"0123456789abcdefghijklmnopqrstuvwxyz"[v % 36]; v /= 36; } while (v); swprintf(o, 24, L"f%ls", p); } // the same on every device, so that one timer is saved once
static void session(J *d, double ms, double end) {
  J *f = need(d, L"focus", J::OBJ), *a = at(f, L"active"); int m = (int)(ms / 60000 + .5); if (m >= 1) {
    J *s = Json::push(need(f, L"sessions", J::ARR), planDoc.make(J::OBJ)); wchar_t t[11], id[24]; day_text(day_of_ms(end), t); based(num_at(a, L"start", end), id); planDoc.put(s, L"id", planDoc.str(id)); planDoc.put(s, L"date", planDoc.str(t)); planDoc.put(s, L"minutes", planDoc.num(m)); planDoc.put(s, L"label", planDoc.str(str_at(a, L"label"))); planDoc.put(s, L"at", planDoc.num(end)); }
  planDoc.put(f, L"active", planDoc.make(J::NIL));
}
void focus_start(int minutes) {
  fStart = now_ms(); fLen = minutes * 60000.; fEnd = fStart + fLen; fOver = true; if (!plan_exists()) return;
  plan_change([&](J *d) { J *a = planDoc.make(J::OBJ); planDoc.put(a, L"start", planDoc.num(fStart)); planDoc.put(a, L"length", planDoc.num(fLen)); planDoc.put(a, L"pausedAt", planDoc.make(J::NIL)); planDoc.put(a, L"paused", planDoc.num(0)); planDoc.put(a, L"itemId", planDoc.make(J::NIL)); planDoc.put(a, L"label", planDoc.str(L"")); planDoc.put(need(d, L"focus", J::OBJ), L"active", a); });
}
void focus_stop(bool keep) {
  double n = now_ms(), end = min(n, fEnd), ms = fLen - max(0., fEnd - n); bool on = fEnd > 0; fEnd = 0; fOver = false; if (!on || !plan_exists()) return;
  plan_change([&](J *d) { J *a = at(at(d, L"focus"), L"active"); if (a && a->t == J::OBJ) session(d, keep ? ms : 0, end); }); // the page may have saved it already
}
void focus_read() {
  const J *a = at(at(data, L"focus"), L"active"); if (!data) return;
  if (!a || a->t != J::OBJ) { fEnd = 0; fOver = false; return; }
  double s = num_at(a, L"start", 0), l = num_at(a, L"length", 0), p = num_at(a, L"pausedAt", 0), k = num_at(a, L"paused", 0); if (p > 0) { fEnd = 0; fOver = false; return; } // paused
  fStart = s; fLen = l; fEnd = s + k + l; fOver = true;
}
int focus_on(int day) { int n = 0; const J *l = at(at(data, L"focus"), L"sessions"); if (l) for (const J *s = l->first; s; s = s->next) if (day_at(s, L"date") == day) n += (int)num_at(s, L"minutes", 0); return n; }
int focus_over() { if (!fOver || fEnd > now_ms()) return 0; fOver = false; return now_ms() - fEnd < 90000 ? 1 : 2; }
