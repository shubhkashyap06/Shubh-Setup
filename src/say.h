// Reads a plan the way people type it: "gym at 6 pm every weekday", "submit assignment friday 5pm", "500 ml water".
// Several at once: "gym at 6 pm, call mom at 8 and buy milk".
#pragma once
#include "when.h"
#include "plan.h"

struct Token { wchar_t raw[60], low[60]; bool used, comma; };       // comma: a new plan may start here
typedef std::initializer_list<const wchar_t *> Words;
inline bool tis(const Token &w, Words l) { for (const wchar_t *s : l) if (!wcscmp(w.low, s)) return true; return false; }
inline int tokens(const wchar_t *in, Token *w, int max) {
  int n = 0; bool comma = false;
  while (*in && n < max) {
    while (*in && wcschr(L" \t\r\n,;", *in)) { comma |= *in == ',' || *in == ';' || *in == '\n'; in++; }
    if (!*in) break;
    Token &t = w[n]; t = {}; t.comma = comma && n; comma = false; int k = 0;
    while (*in && !wcschr(L" \t\r\n,;", *in)) { if (k < 58) { t.raw[k] = *in; t.low[k++] = towlower(*in); } in++; }
    while (k > 1 && wcschr(L".!?", t.raw[k - 1]) && !(k > 3 && !wcscmp(t.low + k - 3, L".m."))) k--;   // "p.m." keeps its dot
    t.raw[k] = t.low[k] = 0; n++;
  }
  return n;
}
inline int named_day(const wchar_t *s, bool *many = nullptr) {        // 0 Sunday to 6, or -1
  static const wchar_t *F[] = {L"sunday", L"monday", L"tuesday", L"wednesday", L"thursday", L"friday", L"saturday"}; int n = (int)wcslen(s); if (many) *many = false;
  for (int i = 0; i < 7; i++) { int f = (int)wcslen(F[i]); if (!wcsncmp(s, F[i], f) && (n == f || (n == f + 1 && s[f] == 's'))) { if (many) *many = n > f; return i; } if (n == 3 && !wcsncmp(s, F[i], 3)) return i; }
  return !wcscmp(s, L"tues") ? 2 : !wcscmp(s, L"weds") ? 3 : !wcscmp(s, L"thur") || !wcscmp(s, L"thurs") ? 4 : -1;
}
inline int named_month(const wchar_t *s) {
  static const wchar_t *F[] = {L"january", L"february", L"march", L"april", L"may", L"june", L"july", L"august", L"september", L"october", L"november", L"december"}; int n = (int)wcslen(s);
  for (int i = 0; i < 12; i++) if (!wcscmp(s, F[i]) || (n == 3 && !wcsncmp(s, F[i], 3)) || (i == 8 && !wcscmp(s, L"sept"))) return i + 1;
  return 0;
}
inline int count_of(const wchar_t *s) { // 12, "two", "a"; 0 when it is no number
  if (iswdigit(*s)) { const wchar_t *e = s; while (iswdigit(*e)) e++; return *e || e - s > 5 ? 0 : _wtoi(s); }
  static const wchar_t *W[] = {L"one", L"two", L"three", L"four", L"five", L"six", L"seven", L"eight", L"nine", L"ten", L"eleven", L"twelve"}; for (int i = 0; i < 12; i++) if (!wcscmp(s, W[i])) return i + 1;
  return !wcscmp(s, L"a") || !wcscmp(s, L"an") ? 1 : 0;
}
inline int nth_of(const wchar_t *s) { const wchar_t *e = s; while (iswdigit(*e)) e++; return e > s && e - s < 3 && (!wcscmp(e, L"st") || !wcscmp(e, L"nd") || !wcscmp(e, L"rd") || !wcscmp(e, L"th")) ? _wtoi(s) : 0; }
inline bool day_first() { wchar_t v[4] = L"1"; GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_IDATE, v, 4); return *v != '0'; } // 5/1: the fifth of January
inline int slash_day(const wchar_t *s, int now) { // 5/1, 5/1/27
  int v[3] = {}, k = 0; const wchar_t *p = s; for (; k < 3; k++) { if (!iswdigit(*p)) return 0; while (iswdigit(*p)) v[k] = v[k] * 10 + *p++ - '0'; if (v[k] > 9999) return 0; if (*p != '/') { k++; break; } p++; }
  if (*p || k < 2) return 0;
  int d = day_first() ? v[0] : v[1], m = day_first() ? v[1] : v[0], y, a, b; day_parts(now, y, a, b); if (m > 12 && d <= 12) { int t = m; m = d; d = t; }
  if (k == 3) y = v[2] < 100 ? 2000 + v[2] : v[2];
  if (m < 1 || m > 12 || d < 1 || y < 1901 || y > 2199 || d > month_days(y, m)) return 0;
  int r = day_from(y, m, d); return k == 2 && r < now ? day_from(y + 1, m, min(d, month_days(y + 1, m))) : r;
}
struct Clock { int kind, h, m; bool zero; };                           // kind as in read_time
inline Clock clock_of(Token *w, int i, int n, int &last) {             // also "6 pm" in two words
  Clock c = {}; wchar_t u[12], t[80]; last = i; if (tis(w[i], {L"noon", L"midday"})) return {3, 12, 0, false}; if (tis(w[i], {L"midnight"})) return {3, 0, 0, false};
  c.kind = read_time(w[i].low, c.h, c.m, c.zero, u);
  if (c.kind && c.kind < 3 && i + 1 < n && tis(w[i + 1], {L"am", L"pm", L"a.m.", L"p.m.", L"a.m", L"p.m"})) { swprintf(t, 80, L"%ls%ls", w[i].low, w[i + 1].low); c.kind = read_time(t, c.h, c.m, c.zero, u); last = i + 1; }
  return c;
}
inline int later_half(const Clock &c) { return c.kind == 3 || c.zero || c.h > 12 ? c.h * 60 + c.m : c.h % 12 * 60 + c.m + 720; }

inline int read_one(Token *w, int n, const SYSTEMTIME &now, Plan *out, int max) {
  Plan p = {}; p.time = -1; int here = day_from(now.wYear, now.wMonth, now.wDay), nowm = now.wHour * 60 + now.wMinute, hint = 0, days[7], dn = 0; bool dated = false, later = false, nextWeek = false;
  auto use = [&](int a, int b) { for (; a <= b; a++) w[a].used = true; };
  // water that was drunk: "500 ml water", "drank 2 glasses of water"
  { bool water = false, only = true; double v = 0; for (int i = 0; i < n; i++) {
      wchar_t *e; double q = wcstod(w[i].low, &e); const wchar_t *u = e > w[i].low ? *e || i + 1 >= n ? e : w[i + 1].low : i + 1 < n ? w[i + 1].low : L""; if (e == w[i].low) q = count_of(w[i].low);
      double one = !wcscmp(u, L"ml") ? 1 : !wcscmp(u, L"l") || !wcscmp(u, L"litre") || !wcscmp(u, L"litres") || !wcscmp(u, L"liter") || !wcscmp(u, L"liters") ? 1000 : !wcscmp(u, L"oz") ? 29.5735 : !wcscmp(u, L"glass") || !wcscmp(u, L"glasses") ? water_glass() : !wcscmp(u, L"bottle") || !wcscmp(u, L"bottles") ? 500 : 0;
      if (q > 0 && one > 0 && !v) { v = q * one; continue; }
      if (tis(w[i], {L"water"})) water = true; else if (!tis(w[i], {L"i", L"just", L"had", L"drank", L"of", L"log", L"add", L"ml", L"l", L"oz", L"litre", L"litres", L"liter", L"liters", L"glass", L"glasses", L"bottle", L"bottles"})) only = false; }
    if (water && only && v >= 1 && v <= 10000) { p.kind = P_WATER; p.ml = v; *out = p; return 1; } }
  // how often
  for (int i = 0; i < n; i++) if (!w[i].used) {
    int a = i, j = i; bool every = tis(w[i], {L"every", L"each"}), many;
    if (every) {
      if (i + 1 >= n) break;
      j = i + 1; int k = 1; if (tis(w[j], {L"other", L"second"}) && j + 1 < n) { k = 2; j++; } else if (count_of(w[j].low) > 1 && j + 1 < n) k = count_of(w[j++].low);
      if (tis(w[j], {L"day", L"days"})) p.freq = DAILY; else if (tis(w[j], {L"month", L"months"})) p.freq = MONTHLY; else if (tis(w[j], {L"year", L"years"})) p.freq = YEARLY; else if (tis(w[j], {L"week", L"weeks"})) p.freq = WEEKLY;
      else if (tis(w[j], {L"weekday", L"weekdays"})) { p.freq = WEEKLY; p.days = 0x3e; } else if (tis(w[j], {L"weekend", L"weekends"})) { p.freq = WEEKLY; p.days = 0x41; }
      else if (tis(w[j], {L"morning"})) { p.freq = DAILY; hint = 1; } else if (tis(w[j], {L"afternoon"})) { p.freq = DAILY; hint = 2; } else if (tis(w[j], {L"evening", L"night"})) { p.freq = DAILY; hint = 3; }
      else if (named_day(w[j].low) >= 0) p.freq = WEEKLY;
      if (!p.freq) continue;
      p.every = k; if (named_day(w[j].low) < 0) { use(a, j); if (a && tis(w[a - 1], {L"on", L"of"})) w[a - 1].used = true; continue; }
    } else if (tis(w[i], {L"daily", L"everyday"})) { p.freq = DAILY; use(i, i); continue; } else if (tis(w[i], {L"weekdays", L"mon-fri"})) { p.freq = WEEKLY; p.days = 0x3e; use(i, i); if (i && tis(w[i - 1], {L"on"})) use(i - 1, i); continue; }
    else if (tis(w[i], {L"weekends"})) { p.freq = WEEKLY; p.days = 0x41; use(i, i); if (i && tis(w[i - 1], {L"on"})) use(i - 1, i); continue; } else if (tis(w[i], {L"weekly", L"monthly", L"yearly"})) { if (!p.freq && (i == n - 1 || tis(w[i + 1], {L"on", L"at"}))) { p.freq = tis(w[i], {L"weekly"}) ? WEEKLY : tis(w[i], {L"monthly"}) ? MONTHLY : YEARLY; use(i, i); } continue; } // not in "weekly review"
    else if (named_day(w[i].low, &many) < 0 || !many) continue; else p.freq = WEEKLY; // "mondays"
    int last = j; for (; j < n; j++) { int d = named_day(w[j].low); if (d >= 0) { p.days |= 1u << d; last = j; } else if (tis(w[j], {L"to", L"-"}) && j + 1 < n && named_day(w[j + 1].low) >= 0) { for (int e = named_day(w[j + 1].low), q = named_day(w[last].low); q != e; ) { q = (q + 1) % 7; p.days |= 1u << q; } last = ++j; } else if (!tis(w[j], {L"and", L"&", L"or"})) break; }
    use(a, last); if (a && tis(w[a - 1], {L"on"})) w[a - 1].used = true;
  }
  // "in 20 min", "in 3 days"
  bool exact = false; SYSTEMTIME at = now;
  for (int i = 0; i + 1 < n && !exact; i++) if (!w[i].used && tis(w[i], {L"in"})) {
    int last = i + 1, k = count_of(w[last].low); const wchar_t *u = w[last].low; if (!k && iswdigit(*u)) { k = _wtoi(u); while (iswdigit(*u)) u++; } else if (tis(w[last], {L"half"}) && i + 3 < n && tis(w[i + 3], {L"hour"})) { k = 30; u = L"min"; last = i + 3; } else if (k && i + 2 < n) u = w[last = i + 2].low;
    int m = minutes_in(u), d = !wcscmp(u, L"day") || !wcscmp(u, L"days") ? 1 : !wcscmp(u, L"week") || !wcscmp(u, L"weeks") ? 7 : 0; if (!k || k > 3000 || (!m && !d)) continue;
    if (d) { p.day = here + k * d; dated = true; } else { add_minutes(at, (long long)k * m + (now.wSecond >= 30)); p.day = day_from(at.wYear, at.wMonth, at.wDay); p.time = at.wHour * 60 + at.wMinute; dated = exact = true; }
    use(i, last); break;
  }
  // which day
  for (int i = 0; i < n; i++) if (!w[i].used && !dated) {
    int a = i, b = i, d = 0, y, m, k; day_parts(here, y, m, k);
    if (tis(w[i], {L"today"})) d = here; else if (tis(w[i], {L"tonight"})) { d = here; hint = 3; } else if (tis(w[i], {L"tomorrow", L"tmrw", L"tmr"})) { d = here + 1; if (i > 1 && tis(w[i - 1], {L"after"}) && tis(w[i - 2], {L"day"})) { d++; a = i - 2; if (a && tis(w[a - 1], {L"the"})) a--; } }
    else if (tis(w[i], {L"later", L"someday", L"sometime"}) && (i == n - 1 || !i)) { later = dated = true; use(i, i); break; }
    else if (tis(w[i], {L"week"}) && i && tis(w[i - 1], {L"next"})) { d = here + 7; a = i - 1; } else if (tis(w[i], {L"weekend"}) && i && tis(w[i - 1], {L"this", L"next"})) { d = here + (6 - weekday(here) + 7) % 7; if (tis(w[i - 1], {L"next"})) d += 7; a = i - 1; }
    else if (named_day(w[i].low) >= 0) {
      auto when = [&](int q, bool next) { return next ? here - (weekday(here) + 6) % 7 + 7 + (q + 6) % 7 : here + ((q - weekday(here) + 7) % 7 ? (q - weekday(here) + 7) % 7 : 7); };
      bool next = i && tis(w[i - 1], {L"next"}); nextWeek = next; d = when(named_day(w[i].low), next); if (d == here + 7 && !next && i && tis(w[i - 1], {L"this"})) d = here; if (i && tis(w[i - 1], {L"next", L"this", L"coming"})) a--;
      days[dn++] = d; for (int j = i + 1; j < n && dn < 7; j++) { int q = named_day(w[j].low); if (q >= 0) { days[dn++] = when(q, next); b = j; } else if (tis(w[j], {L"to", L"-"}) && j + 1 < n && named_day(w[j + 1].low) >= 0) { for (int e = named_day(w[j + 1].low), x = named_day(w[j - 1].low); x != e && dn < 7; ) { x = (x + 1) % 7; days[dn++] = when(x, next); } b = ++j; } else if (!tis(w[j], {L"and", L"&"})) break; } // "mon wed fri": one plan for each
    } else if ((d = slash_day(w[i].low, here))) {}
    else if (named_month(w[i].low)) { // 5 jan, jan 5, 5th of january
      int mo = named_month(w[i].low), v = 0, c = i + 1; auto number = [&](int j) { if (j < 0 || j >= n || w[j].used) return 0; int q = nth_of(w[j].low); return q ? q : wcslen(w[j].low) < 3 ? count_of(w[j].low) * (iswdigit(*w[j].low) != 0) : 0; };
      if ((v = number(i - 1))) a = i - 1; else if (i > 1 && tis(w[i - 1], {L"of"}) && (v = number(i - 2))) a = i - 2; else if ((v = number(i + 1))) { b = i + 1; c = i + 2; }
      if (v < 1 || v > month_days(y, mo)) continue;
      bool year = c < n && wcslen(w[c].low) == 4 && _wtoi(w[c].low) > 1999; if (year) { y = _wtoi(w[c].low); b = c; }
      d = day_from(y, mo, v); if (!year && d < here) d = day_from(y + 1, mo, v);
    } else if (p.freq == MONTHLY && nth_of(w[i].low)) { int v = nth_of(w[i].low); if (v > 31) continue; d = day_from(y, m, 1) + v - 1; if (v < k) d = day_from(m == 12 ? y + 1 : y, m % 12 + 1, 1) + v - 1; b = i; if (i + 1 < n && tis(w[i + 1], {L"of"})) b = i + 1; }
    if (!d) continue;
    p.day = d; dated = true; if (a && tis(w[a - 1], {L"the"})) a--; if (a && tis(w[a - 1], {L"on", L"by", L"for", L"from"})) a--; use(a, b);
  }
  for (int i = 0; i < n; i++) if (!w[i].used && (tis(w[i], {L"morning", L"afternoon", L"evening", L"night"}))) { // "tomorrow morning", "in the evening"
    bool after = i && (w[i - 1].used || tis(w[i - 1], {L"this"})), the = i > 1 && tis(w[i - 1], {L"the"}) && tis(w[i - 2], {L"in"}); if (!after && !the) continue;
    hint = tis(w[i], {L"morning"}) ? 1 : tis(w[i], {L"afternoon"}) ? 2 : 3; use(the ? i - 2 : tis(w[i - 1], {L"this"}) ? i - 1 : i, i); }
  // for how long
  for (int i = 0; i + 1 < n; i++) if (!w[i].used && tis(w[i], {L"for"})) {
    int k = count_of(w[i + 1].low), last = i + 1; const wchar_t *u = w[i + 1].low; if (tis(w[i + 1], {L"half"}) && i + 3 < n && tis(w[i + 3], {L"hour"})) { p.dur = 30; use(i, i + 3); break; }
    if (!k && iswdigit(*u)) { k = _wtoi(u); while (iswdigit(*u)) u++; } else if (k && i + 2 < n) u = w[last = i + 2].low;
    if (k && minutes_in(u) && k * minutes_in(u) <= 1440) { p.dur = k * minutes_in(u); use(i, last); break; }
  }
  // the hour
  if (!exact) {
    int score = 0, best = -1, bl = 0, to = -1; Clock bc = {}, be = {};
    for (int i = 0; i < n; i++) if (!w[i].used) {
      int l, l2 = 0, end = -1; Clock c = clock_of(w, i, n, l), e = {}; wchar_t *dash = wcschr(w[i].low, '-');
      if (!c.kind && dash && dash > w[i].low && iswdigit(*w[i].low) && iswdigit(dash[1])) { // 3-4pm
        Token t[2] = {w[i], w[i]}; int x; t[0].low[dash - w[i].low] = 0; wcscpy(t[1].low, dash + 1); c = clock_of(t, 0, 1, x); Token z[2] = {t[1], i + 1 < n ? w[i + 1] : Token()}; e = clock_of(z, 0, i + 1 < n ? 2 : 1, x); l = end = i + x; if (!c.kind || !e.kind) continue;
      }
      if (!c.kind) continue;
      if (end < 0 && l + 2 < n + 0 && tis(w[l + 1], {L"to", L"till", L"until", L"-"}) && !w[l + 2].used) { e = clock_of(w, l + 2, n, l2); if (e.kind) end = l2; }
      bool at = i && tis(w[i - 1], {L"at", L"@", L"by", L"from"}), next = false; for (int j : {i - 1, l + 1}) if (j >= 0 && j < n && w[j].used) next = true;
      if (c.kind == 1 && !at && !next && end < 0 && i && l != n - 1) continue; // "read 20 pages", "buy 2 pens": not an hour
      if (c.kind == 1 && !at && end < 0 && (c.h > 12 || !c.h || (i && tis(w[i - 1], {L"chapter", L"unit", L"page", L"part", L"lab", L"level", L"no", L"number", L"class", L"room", L"module", L"week", L"day", L"assignment", L"lesson", L"exercise", L"question"})))) continue;
      int s = (c.kind == 3 || e.kind == 3 ? 30 : c.kind == 2 ? 20 : 5) + (at ? 10 : 0) + (end >= 0 ? 4 : 0); if (s > score) { score = s; best = i; bl = l; bc = c; to = end; be = e; }
    }
    if (best >= 0) {
      if (to >= 0 && be.kind == 3 && bc.kind < 3 && bc.h <= 12) { int e = be.h * 60 + be.m, s = bc.h % 12 * 60 + bc.m; p.time = e >= 720 && s + 720 < e ? s + 720 : s; } // 3-4pm
      else if (bc.kind == 3 || bc.zero || bc.h > 12 || !bc.h) p.time = bc.h * 60 + bc.m;
      else { // a bare hour: what the words hint at, else what people usually mean, else whichever comes next
        int am = bc.h % 12 * 60 + bc.m, pm = am + 720; for (int i = 0; i < n && !hint; i++) if (tis(w[i], {L"wake", L"breakfast", L"standup", L"stand-up", L"sunrise"})) hint = 1; else if (tis(w[i], {L"dinner", L"supper", L"sleep", L"bed", L"movie", L"party", L"drinks", L"netflix"})) hint = 3;
        if (hint == 1) p.time = am; else if (hint) p.time = pm; else if (p.freq || (dated && p.day != here)) p.time = bc.h < 7 || bc.h == 12 ? pm : am;
        else p.time = bc.h < 7 || bc.h == 12 || (am < nowm && pm >= nowm) ? pm : am;
      }
      if (to >= 0) { int e = be.kind == 3 || be.h > 12 ? be.h * 60 + be.m : be.h % 12 * 60 + be.m; while (e <= p.time) e += be.kind == 3 ? 1440 : 720; if (e - p.time <= 1440) p.dur = e - p.time; bl = to; }
      int a = best; if (a && tis(w[a - 1], {L"at", L"@", L"by", L"from", L"on"})) a--; use(a, bl);
    }
  }
  if (p.time < 0) { p.part = hint; p.dur = 0; }
  // what is left is the plan itself
  bool habit = false; for (int i = 0; i < n; i++) if (!w[i].used && tis(w[i], {L"habit", L"habit:"})) { habit = true; w[i].used = true; }
  int b = 0, e = n; auto filler = [&](int i) { return w[i].used || tis(w[i], {L"remind", L"me", L"to", L"please", L"and", L"then", L"also", L"-", L"on", L"at", L"for"}); };
  while (b < e && filler(b)) b++;
  if (b + 2 < e && tis(w[b], {L"i"}) && tis(w[b + 1], {L"need", L"have", L"want"}) && tis(w[b + 2], {L"to"})) b += 3; else if (b + 1 < e && tis(w[b], {L"need", L"have", L"remember"}) && tis(w[b + 1], {L"to"})) b += 2;
  while (e > b && (w[e - 1].used || tis(w[e - 1], {L"at", L"on", L"by", L"for", L"from", L"to", L"every", L"and", L"the", L"of", L"in", L"next", L"this"}))) e--;
  for (int i = b; i < e; i++) if (!w[i].used && wcslen(p.title) + wcslen(w[i].raw) + 2 < 118) { if (*p.title) wcscat(p.title, w[i].comma ? L", " : L" "); wcscat(p.title, w[i].raw); }
  if (!*p.title) return 0;
  *p.title = towupper(*p.title);
  if (p.freq == WEEKLY && !p.days) p.days = 1u << weekday(p.day ? p.day : here);
  if (habit || (p.freq == DAILY && p.every < 2 && p.time < 0)) { p.kind = P_HABIT; if (p.freq != WEEKLY) p.days = 0; *out = p; return 1; } // the planner counts these as habits too
  if (later) { p.day = 0; p.freq = 0; } else if (!p.day) p.day = here + (!p.freq && p.time >= 0 && p.time < nowm); // that hour is over for today
  auto still = [&](int d) { return d == here + 7 && dn && !nextWeek && p.time > nowm ? here : d; }; p.day = still(p.day); // "tuesday 5 pm" on a Tuesday afternoon
  if (p.freq == WEEKLY) while (!(p.days >> weekday(p.day) & 1)) p.day++;
  if (dn > 1 && !p.freq) { int k = 0; for (; k < dn && k < max; k++) { out[k] = p; out[k].day = still(days[k]); } return k; }
  *out = p; return 1;
}
inline bool starts(const Token &w) { return tis(w, {L"call", L"email", L"text", L"send", L"buy", L"get", L"go", L"do", L"make", L"write", L"read", L"finish", L"start", L"clean", L"wash", L"cook", L"meet", L"visit", L"check", L"review", L"plan", L"prepare", L"submit", L"order", L"pay", L"book", L"study", L"gym", L"workout", L"run", L"walk", L"practice", L"take", L"pick", L"fix", L"update", L"watch", L"learn", L"drink", L"revise", L"solve", L"sleep"}); }
inline int read_plans(const wchar_t *in, const SYSTEMTIME &now, Plan *out, int max) {
  Token w[64]; int n = tokens(in, w, 64), got = 0, from = 0;
  for (int i = 1; i <= n && got < max; i++) {
    bool cut = i == n;
    // "call mom at 8 and buy milk" are two plans, "bread and milk" or "apples, bananas and milk" is one
    auto timed = [&](int a, int b) { int l; for (int j = a; j < b; j++) { Clock c = clock_of(w, j, b, l); if (c.kind > 1 || (c.kind == 1 && j > a && tis(w[j - 1], {L"at", L"by"})) || tis(w[j], {L"today", L"tomorrow", L"tonight"}) || named_day(w[j].low) >= 0) return true; } return false; };
    if (!cut && w[i].comma) { int e = i + 1; while (e < n && !w[e].comma) e++; bool list = named_day(w[i].low) >= 0 || (tis(w[i], {L"and"}) && i + 1 < n && named_day(w[i + 1].low) >= 0); cut = !list && (timed(from, i) || timed(i, e) || starts(w[i])); }
    if (!cut && i > from && i + 2 < n && tis(w[i], {L"and", L"then"}) && named_day(w[i + 1].low) < 0) cut = timed(from, i) || (starts(w[from]) && starts(w[i + 1]));
    if (cut) { got += read_one(w + from, i - from, now, out + got, max - got); from = i; }
  }
  return got;
}
