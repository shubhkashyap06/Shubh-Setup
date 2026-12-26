// Reads an alarm the way people say it: "6 pm gym", "call home at 9:30pm weekdays", "in 20 min tea".
#pragma once
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>
#include <initializer_list>
struct Alarm { int time; wchar_t when; int date; wchar_t text[44]; }; // minutes after midnight; D every day, W Monday to Friday, O once on date (yyyymmdd)

inline void add_minutes(SYSTEMTIME &t, long long m) {
  FILETIME f; SystemTimeToFileTime(&t, &f); ULARGE_INTEGER u; u.LowPart = f.dwLowDateTime; u.HighPart = f.dwHighDateTime;
  u.QuadPart += m * 600000000LL; f.dwLowDateTime = u.LowPart; f.dwHighDateTime = u.HighPart; FileTimeToSystemTime(&f, &t);
}
inline int day_of(const SYSTEMTIME &t) { return t.wYear * 10000 + t.wMonth * 100 + t.wDay; }

struct Word { wchar_t raw[44], low[44]; bool used; };
inline bool is(const Word &w, std::initializer_list<const wchar_t *> l) { for (const wchar_t *s : l) if (!wcscmp(w.low, s)) return true; return false; }
// 1 a bare hour, 2 with minutes, 3 with am or pm, 0 not a time. unit: what is left behind the digits.
inline int read_time(const wchar_t *s, int &h, int &m, bool &zero, wchar_t *unit) {
  int d = 0; h = m = 0; zero = *s == '0'; while (iswdigit(*s) && d < 3) { h = h * 10 + *s++ - '0'; d++; }
  if (!d || d > 2) return 0;
  int kind = 1; if ((*s == ':' || *s == '.') && iswdigit(s[1]) && iswdigit(s[2])) { m = (s[1] - '0') * 10 + s[2] - '0'; s += 3; kind = 2; }
  lstrcpynW(unit, s, 12);
  if (!*s) return h < 24 && m < 60 ? kind : 0;
  if ((*s == 'a' || *s == 'p') && (!wcscmp(s + 1, L"m") || !wcscmp(s + 1, L".m") || !wcscmp(s + 1, L".m."))) { if (h < 1 || h > 12 || m > 59) return 0; h = h % 12 + (*s == 'p' ? 12 : 0); return 3; }
  return 0;
}
inline int minutes_in(const wchar_t *u) { // how long one of these is
  for (const wchar_t *s : {L"m", L"min", L"mins", L"minute", L"minutes"}) if (!wcscmp(u, s)) return 1;
  for (const wchar_t *s : {L"h", L"hr", L"hrs", L"hour", L"hours"}) if (!wcscmp(u, s)) return 60;
  return 0;
}
// usual: the repeat chosen in the window, used when the words do not say.
inline bool read_alarm(const wchar_t *in, const SYSTEMTIME &now, wchar_t usual, Alarm &a) {
  Word w[24]; int n = 0;
  while (*in && n < 24) {
    while (*in == ' ' || *in == ',' || *in == '\t') in++;
    if (!*in) break;
    int k = 0; while (*in && *in != ' ' && *in != ',' && *in != '\t') { if (k < 43) { w[n].raw[k] = *in; w[n].low[k++] = towlower(*in); } in++; }
    w[n].raw[k] = w[n].low[k] = 0; w[n++].used = false;
  }
  int nowm = now.wHour * 60 + now.wMinute, add = 0, hint = 0; bool found = false, tomorrow = false; a.when = usual; a.date = 0;
  // "in 20 min", "in 2 hours", "in an hour"
  for (int i = 0; i + 1 < n && !found; i++) if (is(w[i], {L"in"})) {
    int v = 0, last = i + 1, digits = _wtoi(w[i + 1].low); bool one = is(w[i + 1], {L"a", L"an"}); if (one) digits = 1;
    const wchar_t *p = w[i + 1].low; while (iswdigit(*p)) p++;
    if (digits > 0 && *p && !one) v = minutes_in(p); else if (digits > 0 && i + 2 < n) { v = minutes_in(w[i + 2].low); last = i + 2; }
    if (!v || digits * v > 24 * 60) continue;
    add = digits * v; for (int j = i; j <= last; j++) w[j].used = true;
    found = true;
  }
  int score = 0, best = -1, bh = 0, bm = 0, bk = 0; bool bz = false, split = false;
  if (!found) for (int i = 0; i < n; i++) { // the word that looks most like a time
    int h, m; bool z, sp = false; wchar_t u[12], t[48]; int k = read_time(w[i].low, h, m, z, u);
    if (k && k < 3 && i + 1 < n && is(w[i + 1], {L"am", L"pm", L"a.m.", L"p.m.", L"a.m", L"p.m"})) { swprintf(t, 48, L"%ls%ls", w[i].low, w[i + 1].low); int k2 = read_time(t, h, m, z, u); k = k2; sp = true; } // 13 pm is no time
    if (is(w[i], {L"noon"})) { k = 3; h = 12; m = 0; } else if (is(w[i], {L"midnight"})) { k = 3; h = m = 0; }
    if (!k) continue;
    bool at = i && is(w[i - 1], {L"at", L"@", L"by"}), beside = false;
    for (int j : {i - 1, i + 1}) if (j >= 0 && j < n && is(w[j], {L"today", L"tonight", L"tomorrow", L"tmrw", L"tmr", L"daily", L"everyday", L"day", L"weekdays", L"weekday", L"morning", L"evening", L"night", L"once"})) beside = true;
    if (k == 1 && !at && !beside && i && i != n - 1) continue; // "drink 2 glasses" is not two o'clock
    int s = (k == 3 ? 30 : k == 2 ? 20 : 5) + (at ? 10 : 0); if (s > score) { score = s; best = i; bh = h; bm = m; bk = k; bz = z; split = sp; }
  }
  if (!found && best < 0) return false;
  if (!found) { w[best].used = true; if (split) w[best + 1].used = true; if (best && is(w[best - 1], {L"at", L"@", L"by", L"on"})) w[best - 1].used = true; }
  for (int i = 0; i < n; i++) if (!w[i].used) { // how often
    if (is(w[i], {L"daily", L"everyday"})) { a.when = 'D'; w[i].used = true; }
    else if (is(w[i], {L"weekdays", L"weekday", L"mon-fri"})) { a.when = 'W'; w[i].used = true; if (i && is(w[i - 1], {L"every", L"on"})) w[i - 1].used = true; }
    else if (is(w[i], {L"every"}) && i + 1 < n && is(w[i + 1], {L"day"})) { a.when = 'D'; w[i].used = w[i + 1].used = true; }
    else if (is(w[i], {L"once", L"today", L"tonight"})) { a.when = 'O'; w[i].used = true; if (is(w[i], {L"tonight"})) hint = 12; }
    else if (is(w[i], {L"tomorrow", L"tmrw", L"tmr"})) { a.when = 'O'; w[i].used = tomorrow = true; }
    else if (is(w[i], {L"morning"})) hint = -1; else if (is(w[i], {L"evening", L"night"})) hint = 12;
  }
  SYSTEMTIME d = now;
  if (found) { add_minutes(d, add); if (now.wSecond >= 30) add_minutes(d, 1); a.time = d.wHour * 60 + d.wMinute; a.when = 'O'; a.date = day_of(d); }
  else {
    if (bk < 3 && bh >= 1 && bh <= 12 && !bz) { // "6 gym": the hint, or whichever six o'clock comes next
      int am = bh % 12 * 60 + bm, pm = am + 720; if (hint == 12) a.time = pm; else if (hint == -1) a.time = am;
      else if (tomorrow) a.time = bh < 7 || bh == 12 ? pm : am; else a.time = (am - nowm + 1439) % 1440 < (pm - nowm + 1439) % 1440 ? am : pm;
    } else a.time = bh * 60 + bm;
    if (a.when == 'O') { if (tomorrow || a.time <= nowm) add_minutes(d, 1440); a.date = day_of(d); }
  }
  int b = 0, e = n; // what is left is the reason
  while (b < e && (w[b].used || is(w[b], {L"remind", L"me", L"to", L"set", L"alarm", L"at", L"on", L"for"}))) b++;
  while (e > b && (w[e - 1].used || is(w[e - 1], {L"at", L"on", L"by", L"for", L"to", L"every"}))) e--;
  *a.text = 0;
  for (int i = b; i < e; i++) if (!w[i].used && wcslen(a.text) + wcslen(w[i].raw) + 2 < 40) { if (*a.text) wcscat(a.text, L" "); wcscat(a.text, w[i].raw); }
  if (!*a.text) wcscpy(a.text, L"Alarm");
  *a.text = towupper(*a.text); return true;
}
// The next moment it should ring.
inline SYSTEMTIME next_ring(const Alarm &a, const SYSTEMTIME &now) {
  SYSTEMTIME t = now; t.wSecond = t.wMilliseconds = 0;
  if (a.when == 'O') { t.wYear = a.date / 10000; t.wMonth = a.date / 100 % 100; t.wDay = a.date % 100; }
  else if (a.time <= now.wHour * 60 + now.wMinute) add_minutes(t, 1440);
  if (a.when == 'W') while (true) { FILETIME f; SystemTimeToFileTime(&t, &f); FileTimeToSystemTime(&f, &t); if (t.wDayOfWeek >= 1 && t.wDayOfWeek <= 5) break; add_minutes(t, 1440); }
  t.wHour = a.time / 60; t.wMinute = a.time % 60; return t;
}
