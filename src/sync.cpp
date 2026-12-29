#include <winsock2.h>
#include "sync.h"
#include "engine.h"
#include "remind.h"
#include <bcrypt.h>
#include <math.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <ws2tcpip.h>
typedef unsigned char U8;

// ---- What is kept apart inside a plan
enum { ONE, WORDS, ONES, EACH, LIST, PARTS, END };          // one value; a list of words; names with values; names with more inside; things with an id; fixed names
struct Shape { int kind; const wchar_t *name; const Shape *in; };
static const Shape NONE[] = {{END}}, THINGS[] = {{LIST, L"", NONE}}, CHECKS[] = {{ONES, L"on"}, {END}}, DAY[] = {{ONE, L"text"}, {ONE, L"mood"}, {END}}, DAYS[] = {{PARTS, L"", DAY}}, SETS[] = {{LIST, L"sets", NONE}, {END}},
  ITEM[] = {{ONES, L"doneOn"}, {WORDS, L"skip"}, {LIST, L"checks", CHECKS}, {END}}, HABIT[] = {{ONES, L"log"}, {END}}, GOAL[] = {{LIST, L"steps", NONE}, {ONES, L"marks"}, {END}}, FOCUS[] = {{LIST, L"sessions", NONE}, {ONE, L"active"}, {END}},
  TRAIN[] = {{LIST, L"exercises", NONE}, {LIST, L"plans", NONE}, {ONES, L"week"}, {ONES, L"dates"}, {ONES, L"rests"}, {LIST, L"sessions", SETS}, {ONE, L"timer"}, {END}},
  TOP[] = {{ONES, L"profile"}, {LIST, L"items", ITEM}, {EACH, L"water", THINGS}, {LIST, L"habits", HABIT}, {LIST, L"goals", GOAL}, {PARTS, L"focus", FOCUS}, {EACH, L"journal", DAYS}, {PARTS, L"workout", TRAIN}, {END}}, PLAN = {PARTS, L"", TOP};
static bool here(const wchar_t *p) { return !wcscmp(p, L"profile/reminders") || !wcscmp(p, L"profile/sound") || !wcscmp(p, L"profile/weekView"); } // these belong to a device, not to the person
static const Shape *part(const Shape *in, const wchar_t *k) { for (; in && in->kind != END; in++) if (!wcscmp(in->name, k)) return in; return nullptr; }
static bool empty(const J *v) { return !v || v->t == J::NIL || (v->t == J::STR && !*v->s) || (v->t == J::BOOL && !v->b) || ((v->t == J::ARR || v->t == J::OBJ) && !v->first); }
static void mix(ULONGLONG &h, const void *p, size_t n) { for (const U8 *b = (const U8 *)p; n--; b++) h = (h ^ *b) * 1099511628211ULL; }
static void mix(ULONGLONG &h, const J *v) { // the same value gives the same number, whatever order it was written in
  U8 t = v ? v->t : J::NIL; mix(h, &t, 1); if (!v) return;
  if (v->t == J::STR) { mix(h, v->s, wcslen(v->s) * 2 + 2); return; } if (v->t == J::NUM) { double d = v->n ? v->n : 0; mix(h, &d, 8); return; } if (v->t == J::BOOL) { mix(h, &v->b, 1); return; }
  if (v->t == J::ARR) for (const J *c = v->first; c; c = c->next) mix(h, c);
  if (v->t == J::OBJ) for (const wchar_t *last = nullptr;;) { const J *m = nullptr; for (const J *c = v->first; c; c = c->next) if (c->k && !empty(c) && (!last || wcscmp(c->k, last) > 0) && (!m || wcscmp(c->k, m->k) < 0)) m = c; if (!m) break; mix(h, m->k, wcslen(m->k) * 2 + 2); mix(h, m); last = m->k; }
  t = 99; mix(h, &t, 1);
}
static const int ROOM_ = 1500;
static int name(wchar_t *path, int n, const wchar_t *k, bool more) { for (; *k && n < ROOM_ - 8; k++) if (*k == '%') { wcscpy(path + n, L"%25"); n += 3; } else if (*k == '/') { wcscpy(path + n, L"%2F"); n += 3; } else path[n++] = *k; if (more) path[n++] = '/'; path[n] = 0; return n; }
static const wchar_t *id_of(const J *v) { const J *i = at(v, L"id"); return i && (i->t == J::STR || i->t == J::NUM) ? i->s : L""; }
static void add(Recs &o, const wchar_t *path, const J *v, int i) { if (o.n == o.room) { o.room = o.room ? o.room * 2 : 256; o.r = (Rec *)realloc(o.r, o.room * sizeof(Rec)); if (!o.r) ExitProcess(8); } ULONGLONG h = 14695981039346656037ULL; mix(h, v); o.r[o.n++] = {o.words.keep(path), v, i, h}; }
static void walk(Recs &o, const Shape *s, const J *x, wchar_t *p, int n) {
  static J yes; if (s->kind == ONE) { if (!empty(x)) add(o, p, x, -1); return; } // yes: a word that is in a list
  if (s->kind == PARTS) { for (const Shape *a = s->in; a->kind != END; a++) { int m = name(p, n, a->name, a->kind != ONE); walk(o, a, at(x, a->name), p, m); } return; }
  if (!x) return;
  if (s->kind == WORDS) { yes.t = J::NUM; yes.n = 1; yes.s = L"1"; if (x->t == J::ARR) for (const J *c = x->first; c; c = c->next) if (c->t == J::STR) { name(p, n, c->s, false); add(o, p, &yes, -1); } return; }
  if (s->kind == ONES) { if (x->t == J::OBJ) for (const J *c = x->first; c; c = c->next) if (c->k) { name(p, n, c->k, false); if (!here(p)) add(o, p, c, -1); } return; }
  if (s->kind == EACH) { if (x->t == J::OBJ) for (const J *c = x->first; c; c = c->next) if (c->k) walk(o, s->in, c, p, name(p, n, c->k, true)); return; }
  int i = 0; if (x->t == J::ARR) for (const J *c = x->first; c; c = c->next, i++) {
    const wchar_t *id = id_of(c); if (!*id) continue; bool twice = false; for (const J *b = x->first; b != c && !twice; b = b->next) twice = i < 400 && !wcscmp(id_of(b), id); if (twice) continue;
    J *own = o.words.make(J::OBJ); for (const J *f = c->first; f; f = f->next) if (f->k && wcscmp(f->k, L"id") && !part(s->in, f->k) && !empty(f)) { J *g = o.words.make(f->t); *g = *f; Json::push(own, g); }
    int m = name(p, n, id, false); add(o, p, own, i); p[m++] = '/'; for (const Shape *a = s->in; a->kind != END; a++) walk(o, a, at(c, a->name), p, name(p, m, a->name, true)); }
}
void Recs::cut(const J *plan) { wchar_t p[ROOM_ + 40] = L""; n = 0; words.clear(); walk(*this, &PLAN, plan, p, 0); std::sort(r, r + n, [](const Rec &a, const Rec &b) { return wcscmp(a.path, b.path) < 0; }); int k = 0; for (int i = 0; i < n; i++) if (!k || wcscmp(r[k - 1].path, r[i].path)) r[k++] = r[i]; n = k; }
const Rec *Recs::find(const wchar_t *p) const { int a = 0, b = n; while (a < b) { int m = (a + b) / 2, c = wcscmp(r[m].path, p); if (!c) return r + m; if (c < 0) a = m + 1; else b = m; } return nullptr; }
bool Recs::same(const Recs &o) const { if (n != o.n) return false; for (int i = 0; i < n; i++) if (r[i].h != o.r[i].h || wcscmp(r[i].path, o.r[i].path)) return false; return true; }
static bool a_day(const wchar_t *s) { for (int i = 0; i < 10; i++) if (i == 4 || i == 7 ? s[i] != '-' : !iswdigit(s[i])) return false; return !s[10]; }
bool rec_put(Json &d, J *plan, const wchar_t *path, const J *v, int i) {
  if (here(path)) return false;
  wchar_t seg[ROOM_]; const Shape *s = &PLAN; J *o = plan, *up[8], *in[8]; int deep = 0;
  auto prune = [&] { while (deep) { deep--; J *x = in[deep]; if (!a_day(x->k)) return; for (const J *c = x->first; c; c = c->next) if (x->t == J::ARR || !empty(c)) return; Json::drop(up[deep], x->k); } }; // a day with nothing left on it goes too
  for (const wchar_t *p = path;;) {
    int n = 0; for (; *p && *p != '/' && n < ROOM_ - 1; p++) if (*p == '%' && p[1] == '2' && (p[2] == '5' || p[2] == 'F')) { seg[n++] = p[2] == '5' ? '%' : '/'; p += 2; } else seg[n++] = *p;
    seg[n] = 0; bool last = !*p; if (!last) p++;
    if (s->kind == WORDS) { if (!last) return false; J *x = o->first; while (x && wcscmp(x->s, seg)) x = x->next; if (!v) { if (x) Json::cut(o, x); } else if (!x) Json::push(o, d.str(seg)); return true; }
    if (s->kind == LIST) {
      J *x = o->first; while (x && wcscmp(id_of(x), seg)) x = x->next;
      if (last) {
        if (!v) { if (x) Json::cut(o, x); prune(); return x != nullptr; } if (v->t != J::OBJ) return false;
        if (!x) { x = d.make(J::OBJ); d.put(x, L"id", d.str(seg)); int k = 0; J *b = o->first, *was = nullptr; while (b && k < i) { was = b; b = b->next; k++; } if (i < 0 || !b) Json::push(o, x); else { x->next = b; (was ? was->next : o->first) = x; } }
        for (J *f = x->first, *next; f; f = next) { next = f->next; if (f->k && wcscmp(f->k, L"id") && !part(s->in, f->k)) Json::drop(x, f->k); } for (const J *f = v->first; f; f = f->next) if (f->k && wcscmp(f->k, L"id") && !part(s->in, f->k)) d.put(x, f->k, d.copy(f)); return true;
      }
      if (!x) return false; const Shape *a = nullptr; o = x; { // the next word names a part of it
        int m = 0; for (; *p && *p != '/' && m < ROOM_ - 1; p++) seg[m++] = *p; seg[m] = 0; last = !*p; if (!last) p++; a = part(s->in, seg); } if (!a || last) return false; s = a;
    } else if (s->kind == PARTS) { s = part(s->in, seg); if (!s) return false; }
    else if (s->kind == ONES || s->kind == EACH) { if (s->kind == EACH) s = s->in; else { if (!last) return false; if (v) d.put(o, seg, d.copy(v)); else { Json::drop(o, seg); prune(); } return true; } }
    else return false;
    if (s->kind == ONE) { if (!last) return false; if (v) d.put(o, seg, d.copy(v)); else { Json::drop(o, seg); prune(); } return true; }
    if (last || deep > 6) return false;
    J::Type want = s->kind == LIST || s->kind == WORDS ? J::ARR : J::OBJ; J *x = at(o, seg); if (!x || x->t != want) { if (!v) return false; x = d.put(o, seg, d.make(want)); } up[deep] = o; in[deep++] = x; o = x;
  }
}

// ---- What is remembered about it: Sync.json in the app's own folder. Whoever reads or writes it holds the plan's lock
static bool file(wchar_t *p) { if (FAILED(SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, p))) return false; wcscat(p, L"\\ShubhSetup"); CreateDirectoryW(p, 0); wcscat(p, L"\\Sync.json"); return true; }
static bool load(Json &s) { wchar_t p[MAX_PATH + 40]; wchar_t *t = file(p) ? file_text(p) : nullptr; bool ok = t && s.read(t) && s.root->t == J::OBJ; free(t); if (!ok) s.read(L"{}"); return ok; }
static void save(Json &s) { wchar_t p[MAX_PATH + 40]; if (!file(p)) return; wchar_t *t = Json::line(s.root); file_put(p, t); free(t); }
struct Lock { bool ok; Lock() { ok = plan_lock(5000); } ~Lock() { if (ok) plan_leave(); } }; // one program at a time
static double clock_of(const J *st) { return now_ms() + num_at(st, L"skew", 0); }
static double next_time(Json &s, J *st) { double t = max(clock_of(st), max(num_at(st, L"t", 0), num_at(st, L"seen", 0)) + 1); s.put(st, L"t", s.num(floor(t))); return floor(t); } // always later than anything seen so far
static Recs *was = nullptr; static bool outside = false; static double came = 0;
bool sync_on() { wchar_t p[MAX_PATH + 40]; if (!file(p) || GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) return false; Lock l; Json s; return l.ok && load(s) && at(s.root, L"st"); }
void sync_before(const J *plan, const wchar_t *stamp) {
  delete was; was = nullptr; wchar_t p[MAX_PATH + 40]; if (!file(p) || GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) return;
  Json s; if (!load(s) || !at(s.root, L"st")) return;
  was = new Recs; was->cut(plan); outside = wcscmp(str_at(s.root, L"file"), stamp) != 0; came = plan_came(); // somebody else wrote the file: a backup was put back, or another program did it
}
static void all_new(Json &s, J *st, const Recs &r, double t) { J *d = s.make(J::OBJ); for (int i = 0; i < r.n; i++) { J *v = s.num(t); v->k = s.keep(r.r[i].path); Json::push(d, v); } s.put(st, L"dirty", d); s.put(st, L"seq", s.num(0)); s.put(st, L"fresh", s.yes(false)); }
void sync_after(const J *plan, const wchar_t *stamp) {
  if (!was) return; if (!plan) { delete was; was = nullptr; return; } // it could not be read back. The stamp says so later, and then everything is compared
  Json s; load(s); J *st = at(s.root, L"st"); if (st) {
    Recs now; now.cut(plan); J *d = at(st, L"dirty"); if (!d) d = s.put(st, L"dirty", s.make(J::OBJ)); double t = 0;
    if (outside) all_new(s, st, *was, floor(max(1., min(came, now_ms()) + num_at(st, L"skew", 0))));              // then every record is compared with the server once
    d = at(st, L"dirty"); recs_changed(*was, now, [&](const wchar_t *p, const Rec *) { if (!t) t = next_time(s, st); s.put(d, p, s.num(t)); });
    s.put(s.root, L"file", s.str(stamp)); save(s); if (t || outside) sync_soon(600);
  }
  delete was; was = nullptr;
}

// ---- Text and numbers on the way
static char *utf(const wchar_t *w, int &n) { int k = (int)wcslen(w); n = WideCharToMultiByte(CP_UTF8, 0, w, k, 0, 0, 0, 0); char *a = (char *)malloc(n + 1); if (!a) ExitProcess(8); WideCharToMultiByte(CP_UTF8, 0, w, k, a, n, 0, 0); a[n] = 0; return a; }
static wchar_t *wide(const char *a, int n) { int k = n ? MultiByteToWideChar(CP_UTF8, 0, a, n, 0, 0) : 0; wchar_t *w = (wchar_t *)malloc((k + 1) * sizeof(wchar_t)); if (!w) ExitProcess(8); if (k) MultiByteToWideChar(CP_UTF8, 0, a, n, w, k); w[k] = 0; return w; }
static void b64(const U8 *u, int n, wchar_t *o) { static const wchar_t *T = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"; for (int i = 0; i < n; i += 3) { int v = u[i] << 16 | (i + 1 < n ? u[i + 1] << 8 : 0) | (i + 2 < n ? u[i + 2] : 0); *o++ = T[v >> 18]; *o++ = T[v >> 12 & 63]; if (i + 1 < n) *o++ = T[v >> 6 & 63]; if (i + 2 < n) *o++ = T[v & 63]; } *o = 0; }
static int un64(const wchar_t *s, U8 *o) { int v = 0, b = 0, n = 0; for (; *s; s++) { int c = *s, x = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '-' ? 62 : c == '_' ? 63 : -1; if (x < 0) break; v = v << 6 | x; b += 6; if (b >= 8) { b -= 8; o[n++] = (U8)(v >> b); } } return n; }
static void encoded(const wchar_t *s, wchar_t *o) { int n; char *a = utf(s, n); for (int i = 0; i < n; i++) if (isalnum((U8)a[i]) || strchr("-._~", a[i])) *o++ = a[i]; else o += swprintf(o, 4, L"%%%02X", (U8)a[i]); *o = 0; free(a); }

// ---- The account. Its keys are locked with the Windows account (DPAPI), so a copy of the file is of no use elsewhere
struct Me { wchar_t url[200], key[400], provider[20], user[60], email[200], *at, *rt; double exp; Me() { memset(this, 0, sizeof *this); } ~Me() { free(at); free(rt); } Me(const Me &) = delete; };
static bool me_read(Json &s, Me &m) { // true when signed in
  const J *c = at(s.root, L"cloud"), *a = at(s.root, L"me"); lstrcpynW(m.url, str_at(c, L"url"), 200); lstrcpynW(m.key, str_at(c, L"key"), 400); lstrcpynW(m.provider, *str_at(c, L"provider") ? str_at(c, L"provider") : L"google", 20); lstrcpynW(m.user, str_at(a, L"user"), 60); lstrcpynW(m.email, str_at(a, L"email"), 200); m.exp = num_at(a, L"exp", 0);
  const wchar_t *k = str_at(a, L"keys"); if (!*m.url || !*k) return false; U8 *b = (U8 *)malloc(wcslen(k) + 4); if (!b) return false; DATA_BLOB in = {(DWORD)un64(k, b), b}, out = {}; bool ok = CryptUnprotectData(&in, 0, 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &out); free(b); if (!ok) return false;
  wchar_t *t = wide((char *)out.pbData, out.cbData), *e = wcschr(t, '\n'); SecureZeroMemory(out.pbData, out.cbData); LocalFree(out.pbData); if (!e) { free(t); return false; } *e = 0; m.at = _wcsdup(t); m.rt = _wcsdup(e + 1); free(t); return true;
}
static void me_write(Json &s, const J *answer) { // what the server says after signing in
  const J *u = at(answer, L"user"), *old = at(s.root, L"me"); const wchar_t *a = str_at(answer, L"access_token"), *r = str_at(answer, L"refresh_token"); size_t z = wcslen(a) + wcslen(r) + 2; wchar_t *t = (wchar_t *)malloc(z * sizeof(wchar_t)); if (!t) return; swprintf(t, z, L"%ls\n%ls", a, r); int n; char *b = utf(t, n);
  DATA_BLOB in = {(DWORD)n, (U8 *)b}, out = {}; if (CryptProtectData(&in, L"Shubh Setup", 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &out)) { wchar_t *k = (wchar_t *)malloc((out.cbData * 4 / 3 + 8) * sizeof(wchar_t)); b64(out.pbData, out.cbData, k); LocalFree(out.pbData); J *m = s.make(J::OBJ);
    s.put(m, L"user", s.str(u ? str_at(u, L"id") : str_at(old, L"user"))); s.put(m, L"email", s.str(u ? str_at(u, L"email") : str_at(old, L"email"))); s.put(m, L"exp", s.num(floor(now_ms() + num_at(answer, L"expires_in", 3600) * 1000))); s.put(m, L"keys", s.str(k)); s.put(s.root, L"me", m); free(k); }
  SecureZeroMemory(b, n); free(b); SecureZeroMemory(t, z * sizeof(wchar_t)); free(t);
}

// ---- Requests
struct Answer { int code = 0; Json j; };
static int patience = 15000;                                 // milliseconds
static bool post(const Me &m, const wchar_t *path, const wchar_t *token, const wchar_t *body, Answer &a, int ms = 0) { // false without a connection
  URL_COMPONENTS u = {}; wchar_t host[256]; u.dwStructSize = sizeof u; u.lpszHostName = host; u.dwHostNameLength = 256; if (!WinHttpCrackUrl(m.url, 0, 0, &u)) return false; bool safe = u.nScheme == INTERNET_SCHEME_HTTPS, ok = false; if (!safe && wcscmp(host, L"localhost") && wcscmp(host, L"127.0.0.1")) return false;
  HINTERNET n = WinHttpOpen(L"Shubh Setup", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0); if (!n) n = WinHttpOpen(L"Shubh Setup", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0); if (!n) return false; if (!ms) ms = patience; WinHttpSetTimeouts(n, min(ms, 8000), min(ms, 8000), ms, ms);
  HINTERNET c = WinHttpConnect(n, host, u.nPort, 0), q = c ? WinHttpOpenRequest(c, L"POST", path, 0, 0, 0, safe ? WINHTTP_FLAG_SECURE : 0) : 0; size_t z = wcslen(m.key) + (token ? wcslen(token) : 0) + 120; wchar_t *h = (wchar_t *)malloc(z * sizeof(wchar_t)); int k; char *b = utf(body, k);
  if (q && h) {
    DWORD all = WINHTTP_DECOMPRESSION_FLAG_ALL; WinHttpSetOption(q, WINHTTP_OPTION_DECOMPRESSION, &all, sizeof all); if (token) swprintf(h, z, L"content-type: application/json\r\napikey: %ls\r\nauthorization: Bearer %ls\r\n", m.key, token); else swprintf(h, z, L"content-type: application/json\r\napikey: %ls\r\n", m.key);
    if (WinHttpSendRequest(q, h, (DWORD)-1, b, k, k, 0) && WinHttpReceiveResponse(q, 0)) {
      DWORD code = 0, l = sizeof code, got; WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &code, &l, 0); size_t used = 0, room = 65536; char *r = (char *)malloc(room); ok = r != nullptr;
      while (ok) { if (room - used < 16384) { room *= 2; char *x = (char *)realloc(r, room); if (!x) ExitProcess(8); r = x; } if (!WinHttpReadData(q, r + used, 16000, &got)) { ok = false; break; } if (!got) break; used += got; if (used > 60000000) ok = false; }
      a.code = code; if (ok) { wchar_t *t = wide(r, (int)used); if (!a.j.read(t)) a.j.clear(); free(t); } free(r); } }
  free(b); free(h); if (q) WinHttpCloseHandle(q); if (c) WinHttpCloseHandle(c); WinHttpCloseHandle(n); return ok;
}
static HANDLE door() { static HANDLE d = CreateMutexW(0, FALSE, L"Local\\ShubhSetupAccount"); return d; } // one program at a time renews the keys
typedef const wchar_t *Why;                                 // what went wrong: offline, signin, server, ... null when nothing did
static Why renew(Me &m, bool fresh) { // a key that is good for at least another minute
  HANDLE d = door(); WaitForSingleObject(d, 20000); Why w = nullptr; wchar_t *old = m.at; m.at = nullptr; free(m.rt); m.rt = nullptr; bool in; { Lock l; Json s; load(s); in = me_read(s, m); }
  if (!in) w = L"signin"; else if ((fresh && old && !wcscmp(old, m.at)) || m.exp - now_ms() < 60000) {
    Answer a; Json b; b.root = b.make(J::OBJ); b.put(b.root, L"refresh_token", b.str(m.rt)); wchar_t *t = Json::line(b.root); bool ok = post(m, L"/auth/v1/token?grant_type=refresh_token", 0, t, a); SecureZeroMemory(t, wcslen(t) * 2); free(t);
    if (!ok) w = L"offline"; else if (a.code == 200 && *str_at(a.j.root, L"access_token")) { Lock l; Json s; load(s); me_write(s, a.j.root); save(s); free(m.at); free(m.rt); m.at = m.rt = nullptr; if (!me_read(s, m)) w = L"signin"; }
    else if (a.code >= 400 && a.code < 500 && a.code != 429) { Lock l; Json s; load(s); Json::drop(s.root, L"me"); save(s); w = L"signin"; } else w = L"server"; }
  free(old); ReleaseMutex(d); return w;
}
static Why ask(Me &m, const wchar_t *path, const wchar_t *body, Answer &a, int ms = 0) {
  if (!m.at || m.exp - now_ms() < 60000) if (Why w = renew(m, false)) return w;
  if (!post(m, path, m.at, body, a, ms)) return L"offline"; if (a.code == 401) { if (Why w = renew(m, true)) return w; a.j.clear(); if (!post(m, path, m.at, body, a, ms)) return L"offline"; }
  return a.code == 401 || a.code == 403 ? L"signin" : nullptr;
}
static Why exchange(Me &m, double since, const J *put, Answer &a) { // planner_sync
  Json b; b.root = b.make(J::OBJ); b.put(b.root, L"since", b.num(since)); J *p = b.make(J::ARR); if (put) *p = *put; b.put(b.root, L"put", p); wchar_t *t = Json::line(b.root); Why w = ask(m, L"/rest/v1/rpc/planner_sync", t, a); free(t);
  if (w) return w; if (a.code == 404) return L"nostore"; if (a.code != 200 || !a.j.root) return L"server"; const wchar_t *e = str_at(a.j.root, L"error"); static const wchar_t *E[] = {L"clock", L"full", L"signin", L"refused"}; if (*e) { for (const wchar_t *x : E) if (!wcscmp(x, e)) return x; return L"server"; } return at(a.j.root, L"get") ? nullptr : L"server";
}

// ---- One exchange
static int depth(const wchar_t *p) { int n = 0; for (; *p; p++) n += *p == '/'; return n; }
static void fix_clock(Json &s, J *st, double skew) { double by = skew - num_at(st, L"skew", 0); if (fabs(by) < 2000) return; J *d = at(st, L"dirty"); if (d) for (J *v = d->first; v; v = v->next) if (v->n > 1) { J *n = s.num(max(v->n + by, num_at(st, L"seen", 0) + 1)); v->n = n->n; v->s = n->s; } s.put(st, L"t", s.num(0)); s.put(st, L"skew", s.num(floor(skew))); }
struct In { const wchar_t *path; const J *v; double t; int i, deep; };
static bool sentItems = false, changedHere = false;          // for the calendar; for how often to look
static void told() { PostMessageW(HWND_BROADCAST, plan_message(), 0, 0); } // everybody, also our own windows
static Why round_(bool &again) {
  again = false; Me m; Json s, p; Recs all; double seq, since; bool fresh, more; wchar_t user[60]; Json b; J *put = b.make(J::ARR); int size = 0;
  { Lock l; if (!l.ok) return L"server"; if (!load(s) || !at(s.root, L"st")) return L"off"; me_read(s, m); J *st = at(s.root, L"st"), *d = at(st, L"dirty"); lstrcpynW(user, str_at(st, L"user"), 60); seq = since = num_at(st, L"seq", 0); fresh = on_at(st, L"fresh"); more = !fresh;
    if (fresh && d && d->first) { const J *plan = plan_read(p); if (!plan) return L"file"; all.cut(plan); int n = 0; for (J *v = d->first; v; v = v->next) n++; J **o = (J **)malloc(n * sizeof(J *)); if (!o) ExitProcess(8); n = 0; for (J *v = d->first; v; v = v->next) o[n++] = v; std::sort(o, o + n, [](const J *x, const J *y) { int a = depth(x->k), c = depth(y->k); return a != c ? a < c : wcscmp(x->k, y->k) < 0; }); // a thing before what is inside it
      int k = 0; for (; k < n && k < 400 && size < 2000000; k++) { const Rec *r = all.find(o[k]->k); J *e = Json::push(put, b.make(J::ARR)); Json::push(e, b.str(o[k]->k)); Json::push(e, b.num(o[k]->n)); size += (int)wcslen(o[k]->k); if (r) { J *v = b.copy(r->v); Json::push(e, v); if (r->i >= 0) Json::push(e, b.num(r->i)); wchar_t *t = Json::line(v); size += (int)wcslen(t); free(t); } } more = k < n; free(o); } }
  In *got = nullptr; int n = 0, room = 0; Json kept; double skew = 0; J *cal = nullptr; bool first = true, page; Why w = nullptr;
  do {
    double asked = now_ms(); Answer a; w = exchange(m, since, first ? put : nullptr, a); if (w) {
      if (!wcscmp(w, L"clock") && first) { Lock l; Json z; load(z); J *st = at(z.root, L"st"); if (st && !on_at(st, L"clocked") && !wcscmp(str_at(st, L"user"), user)) { fix_clock(z, st, num_at(a.j.root, L"now", 0) - now_ms()); z.put(st, L"clocked", z.yes(true)); save(z); again = true; free(got); return nullptr; } }
      free(got); return w; }
    skew = num_at(a.j.root, L"now", 0) - (asked + now_ms()) / 2; cal = at(a.j.root, L"cal") ? kept.copy(at(a.j.root, L"cal")) : nullptr;
    for (const J *r = at(a.j.root, L"get")->first; r; r = r->next) { const J *x = r->first, *t = x ? x->next : nullptr, *v = t ? t->next : nullptr; if (!t || x->t != J::STR || t->t != J::NUM) continue; if (n == room) { room = room ? room * 2 : 256; got = (In *)realloc(got, room * sizeof(In)); if (!got) ExitProcess(8); } got[n++] = {kept.keep(x->s), v ? kept.copy(v) : nullptr, t->n, v && v->next ? (int)v->next->n : 0, depth(x->s)}; }
    since = num_at(a.j.root, L"seq", since); page = on_at(a.j.root, L"more"); first = false;
  } while (page);
  std::sort(got, got + n, [](const In &a, const In &b) { return a.deep != b.deep ? a.deep < b.deep : a.i < b.i; });
  bool wrote = false; { Lock l; Json z; if (!l.ok || !load(z)) { free(got); return l.ok ? L"off" : L"server"; } J *st = at(z.root, L"st"); if (!st || wcscmp(str_at(st, L"user"), user)) { free(got); return L"off"; } if (num_at(st, L"seq", 0) != seq) { free(got); again = true; return nullptr; } // another program was faster
    J *d = at(st, L"dirty"); if (!d) d = z.put(st, L"dirty", z.make(J::OBJ)); double seen = num_at(st, L"seen", 0); bool calm = !put->first && !n && fresh && !on_at(st, L"clean");
    for (const J *e = put->first; e; e = e->next) { const wchar_t *k = e->first->s; double t = e->first->next->n; if (num_at(d, k, -1) == t) Json::drop(d, k); seen = max(seen, t); if (!wcsncmp(k, L"items/", 6)) sentItems = true; }
    Json q; bool bad; J *plan = plan_read(q, &bad); if (!plan) { free(got); return L"file"; } Recs old; old.cut(plan); wchar_t stamp[40]; plan_stamp(stamp); bool clean = on_at(st, L"clean"); if (wcscmp(stamp, str_at(z.root, L"file")) && fresh) { sync_before(plan, stamp); sync_after(plan, stamp); free(got); again = true; return nullptr; } // the file was changed from outside meanwhile
    if (clean) { const J *sound = at(at(plan, L"profile"), L"sound"); J *pr = q.make(J::OBJ); if (sound) q.put(pr, L"sound", q.copy(sound)); static const wchar_t *K[] = {L"items", L"water", L"habits", L"goals", L"focus", L"journal", L"workout"}; for (const wchar_t *k : K) Json::drop(plan, k); q.put(plan, L"profile", pr); }
    for (int i = 0; i < n; i++) { seen = max(seen, got[i].t); double mine = num_at(d, got[i].path, -1); if (mine >= got[i].t) { const Rec *r = old.find(got[i].path); ULONGLONG h = 14695981039346656037ULL; mix(h, got[i].v); if (r && got[i].v && r->h == h) Json::drop(d, got[i].path); continue; } Json::drop(d, got[i].path); rec_put(q, plan, got[i].path, got[i].v, got[i].i); }
    Recs now; now.cut(plan); if (clean || !now.same(old)) { wrote = plan_write(q, bad); if (!wrote) { free(got); return L"file"; } plan_stamp(stamp); } // not written, so it has to come again
    z.put(st, L"seen", z.num(seen)); z.put(st, L"seq", z.num(since)); z.put(st, L"fresh", z.yes(true)); Json::drop(st, L"clocked"); Json::drop(st, L"clean"); if (cal) z.put(st, L"cal", z.copy(cal)); else Json::drop(st, L"cal"); fix_clock(z, st, skew);
    if (!calm || now_ms() - num_at(st, L"last", 0) > 30000 || cal) { z.put(st, L"last", z.num(now_ms())); z.put(z.root, L"file", z.str(stamp)); save(z); } if (more && d->first) again = true; }
  free(got); if (wrote) { changedHere = true; told(); } return nullptr;
}
static CRITICAL_SECTION one; static bool ready = false; static void setup() { if (!ready) { ready = true; InitializeCriticalSection(&one); } }
static Why everything() { EnterCriticalSection(&one); Why w = nullptr; bool again = true; for (int i = 0; again && !w && i < 200; i++) w = round_(again); LeaveCriticalSection(&one); return w ? w : L"ok"; }

// ---- The thread that does all this, so that no window has to wait
static DWORD tid = 0; static HANDLE thread = 0; static HWND tell_ = 0; static UINT say_ = 0; static volatile int how = 0, fails = 0; static Why word = L"ok", trouble = L"", calWord = L""; static volatile bool asks = false, busy = false, calBusy = false; static DWORD lively = 0; static double tried = 0;
enum { W_ROUND = WM_APP + 40, W_SAY, W_CODE, W_HOW, W_END };
static void shown() { if (tell_) PostMessageW(tell_, say_, 0, 0); }
static bool wants_calendar(bool &soon) { Lock l; Json s; load(s); const J *c = at(at(s.root, L"st"), L"cal"); double n = now_ms(); const wchar_t *p = str_at(c, L"problem"); soon = false; if (!c || !wcscmp(p, L"signin") || !wcscmp(p, L"setup")) return false; if (n - tried < 10000) { soon = sentItems; return false; } return sentItems || n - max(num_at(c, L"ran", 0), tried) > 300000; }
static void calendar(Json &b) {
  Me m; { Lock l; Json s; load(s); me_read(s, m); } sentItems = false; tried = now_ms(); calBusy = true; shown(); Answer a; wchar_t *t = Json::line(b.root); Why w = ask(m, L"/functions/v1/calendar", t, a, 60000); free(t); static const wchar_t *E[] = {L"signin", L"scope", L"setup", L"google"}; const wchar_t *e = str_at(a.j.root, L"error");
  if (!w && a.code == 404) w = L"setup"; else if (!w && *e) { w = L"server"; for (const wchar_t *x : E) if (!wcscmp(x, e)) w = x; } else if (!w && !a.j.root) w = L"server"; calWord = w && wcscmp(w, L"offline") ? w : L""; calBusy = false;
}
static DWORD run() { // answers when to look again
  busy = true; shown(); word = everything(); bool soon = false; if (!wcscmp(word, L"ok") && wants_calendar(soon)) { Json b; b.root = b.make(J::OBJ); calendar(b); word = everything(); }
  busy = false; shown(); bool ok = !wcscmp(word, L"ok"); fails = ok || !wcscmp(word, L"signin") || !wcscmp(word, L"off") ? 0 : fails + 1; if (changedHere) { changedHere = false; lively = GetTickCount(); remind_plan(); }
  if (!how || !wcscmp(word, L"off") || !wcscmp(word, L"signin")) return 0; if (fails) return min(300000, 5000 << min(6, (int)fails)); if (soon) return 10000; if (how == 1) return lively && GetTickCount() - lively < 120000 ? 8000 : 25000;
  SYSTEM_POWER_STATUS b; LASTINPUTINFO i = {sizeof i, 0}; GetLastInputInfo(&i); return (GetSystemPowerStatus(&b) && !b.ACLineStatus) || GetTickCount() - i.dwTime > 600000 ? 300000 : 60000; // seldom on battery, and when nobody is there
}
static void begin(bool mine) { // starts syncing this device with the account
  asks = false; trouble = L""; { Lock l; Json s, p; load(s); Me m; me_read(s, m); const J *plan = plan_read(p); if (!plan) { trouble = L"file"; return; } Recs r; if (mine) r.cut(plan); wchar_t f[40]; plan_stamp(f); J *st = s.make(J::OBJ); s.put(st, L"user", s.str(m.user)); all_new(s, st, r, 1); if (!mine) s.put(st, L"clean", s.yes(true)); s.put(s.root, L"st", st); s.put(s.root, L"file", s.str(f)); save(s); }
}
static void arrive() { // signed in: is there a synced plan already, and one here? Only then there is something to ask
  Me m; bool same; { Lock l; Json s; load(s); if (!me_read(s, m)) return; const J *st = at(s.root, L"st"); same = st && !wcscmp(str_at(st, L"user"), m.user); if (st && !same) { Json::drop(s.root, L"st"); save(s); } } if (same) return;
  busy = true; shown(); Answer a; Why w = exchange(m, 0, nullptr, a); busy = false; if (w) { trouble = w; shown(); return; } bool there = num_at(a.j.root, L"seq", 0) > 0, own = false; { Lock l; Json p; Recs r; const J *plan = plan_read(p); if (!plan) { trouble = L"file"; shown(); return; } r.cut(plan); for (int i = 0; i < r.n; i++) own |= wcsncmp(r.r[i].path, L"profile/", 8) != 0; } if (there && own) { asks = true; shown(); } else begin(!there);
}
static void code(wchar_t *t, bool cal) { // back from Google: "code|proof"
  wchar_t *proof = wcschr(t, '|'); if (!proof) { free(t); return; } *proof++ = 0; Me m; bool had; { Lock l; Json s; load(s); had = me_read(s, m); } Json b; b.root = b.make(J::OBJ); b.put(b.root, L"auth_code", b.str(t)); b.put(b.root, L"code_verifier", b.str(proof)); wchar_t *q = Json::line(b.root), k[600]; Answer a; bool ok = post(m, L"/auth/v1/token?grant_type=pkce", 0, q, a); free(q); free(t);
  if (!ok || a.code != 200 || !*str_at(a.j.root, L"access_token")) { trouble = ok ? L"google" : L"offline"; shown(); return; } lstrcpynW(k, str_at(a.j.root, L"provider_refresh_token"), 600);
  if (cal && had && wcscmp(str_at(at(a.j.root, L"user"), L"id"), m.user)) { Answer x; post(m, L"/auth/v1/logout?scope=local", str_at(a.j.root, L"access_token"), L"{}", x); } else { Lock l; Json s; load(s); me_write(s, a.j.root); save(s); } // another Google account may bring the calendar
  if (cal) { if (*k) { Json c; c.root = c.make(J::OBJ); c.put(c.root, L"token", c.str(k)); wchar_t z[80]; { Lock l; Json s; load(s); lstrcpynW(z, str_at(s.root, L"zone"), 80); } if (*z) c.put(c.root, L"zone", c.str(z)); calendar(c); } else calWord = L"scope"; }
  arrive();
}
static volatile LONG turn = 0;                               // a new try ends the one before
struct Trip { bool cal; LONG turn; };
static DWORD WINAPI browser(void *v) { // Google's page opens in the normal browser. It comes back to this program, on this computer only
  Trip t = *(Trip *)v; delete (Trip *)v; WSADATA d; if (WSAStartup(0x202, &d)) return 1; SOCKET s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); int z = sizeof a; if (s == INVALID_SOCKET || bind(s, (sockaddr *)&a, sizeof a) || listen(s, 4) || getsockname(s, (sockaddr *)&a, &z)) { trouble = L"google"; shown(); return 1; }
  U8 r[32], h[32]; wchar_t proof[50], hash[50], scopes[300], mail[700], home[80], back[200], *u = (wchar_t *)malloc(3000 * sizeof(wchar_t)); if (!u) return 1; BCryptGenRandom(0, r, 32, BCRYPT_USE_SYSTEM_PREFERRED_RNG); b64(r, 32, proof); int n; char *p = utf(proof, n); BCRYPT_ALG_HANDLE sha; if (BCryptOpenAlgorithmProvider(&sha, BCRYPT_SHA256_ALGORITHM, 0, 0) >= 0) { BCRYPT_HASH_HANDLE x; if (BCryptCreateHash(sha, &x, 0, 0, 0, 0, 0) >= 0) { BCryptHashData(x, (U8 *)p, n, 0); BCryptFinishHash(x, h, 32, 0); BCryptDestroyHash(x); } BCryptCloseAlgorithmProvider(sha, 0); } free(p); b64(h, 32, hash);
  Me m; { Lock l; Json q; load(q); me_read(q, m); } swprintf(home, 80, L"http://127.0.0.1:%d/", ntohs(a.sin_port)); encoded(home, back); encoded(L"https://www.googleapis.com/auth/calendar.events https://www.googleapis.com/auth/calendar.app.created", scopes); encoded(m.email, mail);
  int k = swprintf(u, 3000, L"%ls/auth/v1/authorize?provider=%ls&redirect_to=%ls&code_challenge=%ls&code_challenge_method=s256", m.url, m.provider, back, hash); if (t.cal) swprintf(u + k, 3000 - k, L"&scopes=%ls&access_type=offline&prompt=consent&include_granted_scopes=true%ls%ls", scopes, *mail ? L"&login_hint=" : L"", mail); else wcscat(u, L"&prompt=select_account"); ShellExecuteW(0, L"open", u, 0, 0, SW_SHOWNORMAL); free(u);
  for (int i = 0; i < 600 && t.turn == turn; i++) { // for ten minutes
    fd_set f; FD_ZERO(&f); FD_SET(s, &f); timeval one = {1, 0}; if (select(0, &f, 0, 0, &one) <= 0) continue; SOCKET c = accept(s, 0, 0); if (c == INVALID_SOCKET) continue; DWORD wait = 3000; setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (char *)&wait, sizeof wait); char q[6000]; int g = 0, x; while (g < 5999 && (x = recv(c, q + g, 5999 - g, 0)) > 0) { g += x; q[g] = 0; if (strstr(q, "\r\n\r\n")) break; } q[g] = 0;
    char *e = strstr(q, " HTTP/"); if (e) *e = 0; char *is = strstr(q, "?code="); if (!is) is = strstr(q, "&code="); bool no = strstr(q, "error=") != nullptr, done = is || no;
    static const char *GOOD = "You are signed in", *BAD = "Nothing was changed"; char o[1500]; int len = snprintf(o, 1500, "<!doctype html><meta charset=utf-8><title>Shubh Setup</title><body style=\"margin:0;height:100vh;display:grid;place-content:center;text-align:center;background:#05070b;color:#fff;font:400 17px 'Segoe UI',sans-serif\"><h1 style=\"font-weight:600;font-size:34px;margin:0 0 10px\">%s</h1><p style=\"margin:0;color:#b9c2d8\">You can close this page and go back to your planner.</p>", is ? GOOD : BAD); char hd[200]; int hl = snprintf(hd, 200, done ? "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" : "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", len); send(c, hd, hl, 0); if (done) send(c, o, len, 0); shutdown(c, SD_SEND); while (recv(c, o, 1000, 0) > 0) {} closesocket(c); if (!done) continue;
    if (is) { is += 6; char *z = is; while (*z && *z != '&') z++; *z = 0; wchar_t *w = (wchar_t *)malloc((strlen(is) + 60) * sizeof(wchar_t)); swprintf(w, strlen(is) + 60, L"%hs|%ls", is, proof); PostThreadMessageW(tid, W_CODE, t.cal, (LPARAM)w); } break; }
  closesocket(s); WSACleanup(); return 0;
}
static void said(wchar_t *t) { // what the page asked for
  Json j; if (!j.read(t)) { free(t); return; } free(t); const J *r = j.root; const wchar_t *c = str_at(r, L"calendar"), *zone = str_at(r, L"zone"); if (*zone) { Lock l; Json s; load(s); s.put(s.root, L"zone", s.str(zone)); save(s); }
  if (on_at(r, L"signin") || !wcscmp(c, L"connect")) { trouble = L""; CloseHandle(CreateThread(0, 0, browser, new Trip{!on_at(r, L"signin"), InterlockedIncrement(&turn)}, 0, 0)); return; }
  if (*c) { Json b; b.root = b.make(J::OBJ); if (*zone) b.put(b.root, L"zone", b.str(zone)); if (!wcscmp(c, L"leave")) b.put(b.root, L"leave", b.yes(true)); if (wcsstr(c, L"days")) b.put(b.root, L"days", b.yes(*c == 'd')); calendar(b); return; }
  if (at(r, L"mine")) { begin(on_at(r, L"mine")); return; }
  bool out = on_at(r, L"out"), leave = on_at(r, L"leave"); if (!out && !leave) return; Me m; { Lock l; Json s; load(s); me_read(s, m); } Answer a; Why w = nullptr; if (leave) { w = ask(m, L"/rest/v1/rpc/planner_leave", L"{}", a); if (w || a.code >= 300) { trouble = L"leave"; shown(); return; } }
  { Lock l; Json s; load(s); Json::drop(s.root, L"me"); Json::drop(s.root, L"st"); save(s); } asks = false; trouble = L""; word = L"ok"; calWord = L""; if (out && m.at) post(m, L"/auth/v1/logout?scope=local", m.at, L"{}", a, 4000); shown();
}
static DWORD WINAPI work(void *up) {
  MSG m; PeekMessageW(&m, 0, WM_USER, WM_USER, PM_NOREMOVE); bool com = SUCCEEDED(CoInitialize(0)), wait = false; DWORD at_ = 0; SetEvent((HANDLE)up); auto in = [&](DWORD ms) { DWORD t = GetTickCount() + ms; if (!wait || (int)(at_ - t) > 0) { at_ = t; wait = true; } };
  for (;;) {
    int left = wait ? (int)(at_ - GetTickCount()) : 0; if (!wait || left > 0) MsgWaitForMultipleObjects(0, 0, FALSE, wait ? left : INFINITE, QS_ALLINPUT);
    while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) switch (m.message) {
      case W_ROUND: lively = GetTickCount(); in((DWORD)m.wParam); break; case W_HOW: if (how) { arrive(); wait = false; in(0); } break; case W_SAY: said((wchar_t *)m.lParam); wait = false; in(0); break; case W_CODE: code((wchar_t *)m.lParam, m.wParam != 0); wait = false; in(0); break;
      case W_END: if (wait) run(); if (com) CoUninitialize(); return 0; }
    if (wait && (int)(at_ - GetTickCount()) <= 0) { wait = false; DWORD n = run(); if (n) in(n); }
  }
}
static bool start() { setup(); if (thread) return true; HANDLE up = CreateEventW(0, FALSE, FALSE, 0); thread = CreateThread(0, 0, work, up, 0, &tid); if (thread) WaitForSingleObject(up, 5000); CloseHandle(up); return thread != 0; }
void sync_watch(int w, HWND tell, UINT message) { tell_ = tell; say_ = message; if (how == w) return; how = w; if (w && start()) PostThreadMessageW(tid, W_HOW, 0, 0); }
void sync_soon(int ms) { if (start()) PostThreadMessageW(tid, W_ROUND, ms, 0); }
void sync_say(const wchar_t *j) { if (start()) PostThreadMessageW(tid, W_SAY, 0, (LPARAM)_wcsdup(j)); }
void sync_cloud(const wchar_t *t) { Json j; if (!j.read(t)) return; const wchar_t *u = str_at(j.root, L"url"), *k = str_at(j.root, L"key"); Lock l; Json s; load(s); const J *c = at(s.root, L"cloud"); if (!*u || !*k || (!wcscmp(str_at(c, L"url"), u) && !wcscmp(str_at(c, L"key"), k))) return; if (wcscmp(str_at(c, L"url"), u)) Json::drop(s.root, L"me"); s.put(s.root, L"cloud", s.copy(j.root)); save(s); }
wchar_t *sync_info() {
  Lock l; Json s, o; load(s); o.root = o.make(J::OBJ); J *r = o.root; const J *st = at(s.root, L"st"), *c = at(st, L"cal"), *d = at(st, L"dirty"); int n = 0; if (d) for (const J *v = d->first; v; v = v->next) n++; bool in = at(s.root, L"me") != nullptr; const wchar_t *w = word;
  o.put(r, L"on", o.yes(st != nullptr)); o.put(r, L"email", o.str(str_at(at(s.root, L"me"), L"email"))); o.put(r, L"word", o.str(st && !in ? L"signin" : busy ? L"busy" : w)); o.put(r, L"ask", o.yes(asks)); w = trouble; if (*w) o.put(r, L"trouble", o.str(w)); if (calBusy) o.put(r, L"calbusy", o.yes(true));
  if (st) { o.put(r, L"last", o.num(num_at(st, L"last", 0))); o.put(r, L"waiting", o.num(n)); w = calWord; if (c) { J *k = o.put(r, L"cal", o.copy(c)); if (*w) o.put(k, L"problem", o.str(w)); } } return Json::line(r);
}
void sync_quick(int ms) { if (!sync_on()) return; setup(); int was_ = patience; patience = ms; word = everything(); patience = was_; }
void sync_finish(int ms) { how = 0; if (!thread) return; PostThreadMessageW(tid, W_END, 0, 0); WaitForSingleObject(thread, ms); }
extern "C" void sync_end(int ms) { sync_finish(ms); }
extern "C" void sync_forget(void) { Me m; bool in; { Lock l; Json s; load(s); in = me_read(s, m); wchar_t p[MAX_PATH + 40]; if (file(p)) DeleteFileW(p); } if (in) { Answer a; post(m, L"/auth/v1/logout?scope=local", m.at, L"{}", a, 4000); } }
