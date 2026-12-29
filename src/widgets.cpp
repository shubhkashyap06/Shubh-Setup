// The widgets: glass tiles with today's plan, water, habits and more. They read and change the same file as the
// planner. A key shows them on top of everything; a click elsewhere puts them on the desktop, behind your windows.
// They are only drawn when something on them changes.
#include "draw.h"
#include "engine.h"
#include "plan.h"
#include "remind.h"
#include "say.h"
#include "widgets.h"
#include "gogo_art.h"
#include <windowsx.h>

static const float U = 158, G = 16, TOP = 66, SIDE = 24, R = 27, AIR = 22; // one square, the room between two, the edges of the screen, a corner, and the room for a shadow
enum { A_TICK = 1, A_HABIT, A_DRINK, A_UNDRINK, A_FOCUS, A_LENGTH, A_MOOD, A_OPEN, A_MONTH, A_DAY, A_TYPE, A_SEND, A_BACK, A_CHOOSE, A_HIDE };
struct Hit { RectF r; int act, arg, day; wchar_t id[40]; };
struct Pane { Ink &k; Canvas &c; float W, H; bool light; Hue ink, sub, faint, fill; Hit hits[44]; int n, hot; bool real; }; // real: on the desktop, not a small picture
typedef void (*Draw)(Pane &);
static void d_clock(Pane &), d_day(Pane &), d_add(Pane &), d_today(Pane &), d_next(Pane &), d_water(Pane &), d_focus(Pane &), d_habits(Pane &), d_gogo(Pane &), d_mood(Pane &), d_week(Pane &), d_month(Pane &), d_goals(Pane &), d_workout(Pane &), d_year(Pane &), d_coming(Pane &), d_later(Pane &), d_time(Pane &);
static const struct Kind { const wchar_t *name; int w, h, col, row; bool on; Draw draw; } K[WG_COUNT] = { // col: its place in a row of eight squares that ends at the right edge
  {L"Clock", 1, 1, 4, 0, true, d_clock}, {L"Day", 1, 1, 5, 0, true, d_day}, {L"New plan", 2, 1, 6, 0, true, d_add}, {L"Today", 2, 2, 4, 1, true, d_today}, {L"Next up", 2, 1, 6, 1, true, d_next}, {L"Water", 1, 1, 6, 2, true, d_water}, {L"Focus", 1, 1, 7, 2, true, d_focus},
  {L"Habits", 2, 1, 4, 3, true, d_habits}, {L"Dog widget", 1, 1, 6, 3, true, d_gogo}, {L"Mood", 1, 1, 7, 3, true, d_mood}, {L"Week", 4, 1, 0, 0, false, d_week}, {L"Month", 2, 2, 0, 1, false, d_month}, {L"Goals", 2, 1, 2, 1, false, d_goals}, {L"Workout", 2, 1, 2, 2, false, d_workout},
  {L"Year", 2, 1, 0, 3, false, d_year}, {L"Coming up", 2, 1, 2, 3, false, d_coming}, {L"Later", 2, 1, 2, 4, false, d_later}, {L"Focus week", 2, 1, 4, 4, false, d_time}};
static float side(int n) { return n * U + (n - 1) * G; }
const wchar_t *widget_name(int i) { static wchar_t n[NAME_ROOM]; if (i != WG_GOGO) return K[i].name; name_get(n); return n; }

// ---- Where they are: "1|right|top", counted in units from the top right corner of the desktop
#define KEY ROOT L"\\Widgets"
static bool saved(int i, bool &on, int &x, int &y) {
  wchar_t v[40], n[8]; DWORD z = sizeof v; swprintf(n, 8, L"%d", i); on = K[i].on; x = y = -1; if (RegGetValueW(HKEY_CURRENT_USER, KEY, n, RRF_RT_REG_SZ, 0, v, &z)) return false;
  on = *v == '1'; wchar_t *p = wcschr(v, '|'); if (!p) return true;
  x = _wtoi(p + 1); p = wcschr(p + 1, '|'); y = p ? _wtoi(p + 1) : -1; if (y < 0) x = -1;
  return true;
}
static void save(int i, bool on, int x, int y) { wchar_t v[40], n[8]; swprintf(n, 8, L"%d", i); if (x < 0) swprintf(v, 40, L"%d", on); else swprintf(v, 40, L"%d|%d|%d", on, x, y); RegSetKeyValueW(HKEY_CURRENT_USER, KEY, n, REG_SZ, v, (DWORD)(wcslen(v) + 1) * 2); }
bool widget_on(int i) { bool on; int x, y; saved(i, on, x, y); return on; }
void widget_set(int i, bool on) { bool was; int x, y; saved(i, was, x, y); save(i, on, x, y); }
void widgets_home() { for (int i = 0; i < WG_COUNT; i++) save(i, widget_on(i), -1, -1); }

// ---- Drawing
enum { RED, ORANGE, YELLOW, GREEN, TEAL, BLUE, INDIGO, PURPLE, PINK };
static Hue hue(Pane &p, int i) {
  static const Hue D[] = {0xffff5d55, 0xffff9d2b, 0xffffd02e, 0xff33d463, 0xff45d3cd, 0xff40a6ff, 0xff8280ff, 0xffc870ff, 0xffff5f8d}, L[] = {0xfff0342b, 0xfff07c00, 0xffc98a00, 0xff17a645, 0xff0b9793, 0xff0a74f0, 0xff5653dd, 0xff9b34d8, 0xffee2a60}; return p.light ? L[i] : D[i]; }
static const Hue WHITE = 0xffffffff;
static void tone(Pane &p, bool light) { p.light = light; p.ink = light ? 0xff15151a : 0xffffffff; p.sub = light ? 0xa835353f : 0xa8ebebf5; p.faint = light ? 0x5a35353f : 0x5aebebf5; p.fill = light ? 0x1c30303c : 0x26e6e6f4; }
static bool hit(Pane &p, float x, float y, float w, float h, int act, int arg = 0, const wchar_t *id = L"", int day = 0) { // returns whether the pointer is on it
  if (p.n >= 44) return false;
  Hit &k = p.hits[p.n]; k.r = RectF(x, y, w, h); k.act = act; k.arg = arg; k.day = day; lstrcpynW(k.id, id, 40); return p.n++ == p.hot;
}
static void head(Pane &p, const wchar_t *i, int h, const wchar_t *t, const wchar_t *meta = L"") { icon(p.k, i, 17, hue(p, h), 24.5f, 24.5f); say(p.k, t, SEMI, 14, hue(p, h), 37, 29.5f, p.W - 50); if (*meta) say(p.k, meta, TEXT, 13, p.sub, 100, 29.3f, p.W - 116, RIGHT); }
static void tick(Pane &p, float cx, float cy, bool on, bool hot, int h = BLUE) {
  if (on) { disc(p.k, cx, cy, 10, hue(p, h)); icon(p.k, IB_CHECK, 12, WHITE, cx, cy + .3f); return; }
  if (hot) disc(p.k, cx, cy, 10, al(hue(p, h), .25f));
  ring(p.k, cx, cy, 9.1f, 1.7f, 1, hot ? hue(p, h) : p.faint, hot ? hue(p, h) : p.faint);
}
static bool button(Pane &p, float x, float y, float w, float h, const wchar_t *t, Hue c, bool strong, int act, int arg = 0, const wchar_t *id = L"", int day = 0) { // a soft pill in its own colour; solid under the pointer
  bool o = hit(p, x, y, w, h, act, arg, id, day); box(p.k, x, y, w, h, h / 2, o || strong ? c : al(c, p.light ? .15f : .24f)); say(p.k, t, SEMI, 13.5f, o || strong ? WHITE : c, x, y + h / 2 + 4.8f, w, MIDDLE); return o;
}
static void bar(Pane &p, float x, float y, float w, float h, double part, Hue a, Hue b) { box(p.k, x, y, w, h, h / 2, p.fill); if (part <= 0) return; float l = max(h, (float)(w * min(1., part))); bar_of(p.k, x, y, l, h, a, b); }
static void dog(Pane &p, float mid, float foot, float size, int frame, float scarf, bool rim) { int cell = max(1, (int)(size * p.k.s / 36)); gogo_paint(p.c.bits, p.c.w, p.c.h, (int)(mid * p.k.s + p.k.x) - 18 * cell, (int)(foot * p.k.s + p.k.y) - 34 * cell, cell, frame, false, scarf, rim); } // whole pixels, so he stays sharp
static void clock_words(int m, wchar_t *o) { remind_clock(m, o, 24); }
static void empty(Pane &p, const wchar_t *i, int h, const wchar_t *t, const wchar_t *more, int view = 0) { icon(p.k, i, 30, al(hue(p, h), .9f), 40, 92); say(p.k, t, SEMI, 16, p.ink, 68, 89, p.W - 84); say(p.k, more, TEXT, 13, p.sub, 68, 109, p.W - 82); hit(p, 10, 40, p.W - 20, p.H - 50, A_OPEN, view); }

static void d_clock(Pane &p) {
  Ink &k = p.k; int m = minute_now(); const Hue black = 0xff17171c; disc(k, 79, 79, 66, p.light ? 0xffffffff : 0xfff7f7fa); static const wchar_t *N[] = {L"12", L"3", L"6", L"9"};
  for (int i = 0; i < 60; i++) { float a = i * 6 * .0174533f, s = sinf(a), c = -cosf(a), in = i % 5 ? 60.2f : 57.5f; line(k, 79 + s * in, 79 + c * in, 79 + s * 62, 79 + c * 62, i % 5 ? 1 : 2.1f, i % 5 ? 0x5017171c : black); }
  for (int i = 0; i < 4; i++) { float a = i * 1.5707963f; say(k, N[i], SEMI, 17, black, 79 + sinf(a) * 45 - 20, 79 - cosf(a) * 45 + 6, 40, MIDDLE); }
  auto hand = [&](float turn, float l, float t) { float s = sinf(turn * 6.2831853f), c = -cosf(turn * 6.2831853f); line(k, 79, 79, 79 + s * 13, 79 + c * 13, 2.6f, black); line(k, 79 + s * 14, 79 + c * 14, 79 + s * l, 79 + c * l, t, black); };
  hand(m / 720.f, 34, 6.6f); hand(m % 60 / 60.f, 53, 5.6f); disc(k, 79, 79, 4.4f, black); disc(k, 79, 79, 2.3f, 0xffff8a1f);
}
static void d_day(Pane &p) {
  static Occ o[60]; int t = today(), y, m, d, n = min(60, plan_day(t, o, 60)), left = 0, now = minute_now(), next = -1; wchar_t s[120], c[40]; day_parts(t, y, m, d); for (int i = 0; i < n; i++) if (!o[i].done) { left++; if (next < 0 && o[i].time >= now) next = i; }
  day_words(t, L"dddd", s, 40); say(p.k, s, SEMI, 15.5f, hue(p, RED), 16, 32, 128); swprintf(s, 20, L"%d", d); say(p.k, s, BIG, 62, p.ink, 13, 90);
  if (left) swprintf(s, 40, L"%d left today", left); else wcscpy(s, n ? L"All done" : L"Nothing planned"); say(p.k, s, SEMI, 14, p.ink, 16, 119, 130);
  if (next >= 0) { clock_words(o[next].time, c); swprintf(s, 120, L"%ls  %ls", c, str_at(o[next].it, L"title")); } else day_words(t, L"MMMM yyyy", s, 60); say(p.k, s, TEXT, 13, p.sub, 16, 138, 128); hit(p, 6, 6, p.W - 12, p.H - 12, A_OPEN, 1);
}
// The box you can type in
static struct { wchar_t t[160]; int at; bool typing, all, blink; wchar_t said[200]; ULONGLONG until; int added, kind[6]; wchar_t id[6][24]; } typed; // added: how many plans "Undo" takes back
static void d_add(Pane &p) {
  Ink &k = p.k; Hue c = hue(p, BLUE); head(p, IC_NOTE_PENCIL, BLUE, L"New plan"); bool on = typed.typing && p.real; float w = p.W - 28, room = w - 62; bool over = hit(p, 14, 42, w - 42, 44, A_TYPE); box(k, 14, 42, w, 44, 14, over && !on ? al(p.fill, 1.4f) : p.fill); if (on) frame(k, 14, 42, w, 44, 14, 2, c);
  const wchar_t *s = p.real ? typed.t : L""; if (!*s) say(k, L"gym at 6 pm every weekday", TEXT, 16, p.faint, 28, 70, room);
  if (*s || on) { // the end of a long sentence stays in view
    wchar_t h[160]; lstrcpynW(h, s, typed.at + 1); float at = *h ? wide(k, h, TEXT, 16) : 0, off = max(0.f, at - room + 3); k.g->SetClip(RectF(27, 42, room + 2, 44));
    if (typed.all && *s) { k.g->Flush(FlushIntentionSync); box(k, 27, 51, min(room + 2, wide(k, s, TEXT, 16) + 2), 26, 4, al(c, .35f)); }
    say(k, s, TEXT, 16, p.ink, 28 - off, 70); k.g->ResetClip(); if (on && typed.blink) line(k, 28.5f - off + at, 54, 28.5f - off + at, 74, 1.8f, c);
  }
  bool send = hit(p, p.W - 52, 49, 30, 30, A_SEND); disc(k, p.W - 37, 64, 15, *s || send ? c : p.fill); icon(k, IB_ARROW_UP, 15, *s || send ? WHITE : p.sub, p.W - 37, 64);
  wchar_t t[220] = L"Type it the way you would say it"; bool say_ = p.real && *typed.said && GetTickCount64() < typed.until;
  if (say_) lstrcpynW(t, typed.said, 200); else if (*s) { Plan q[6]; SYSTEMTIME now; GetLocalTime(&now); int n = read_plans(s, now, q, 6); if (!n) wcscpy(t, L"Go on..."); else { plan_words(q[0], t, 180); if (n > 1) swprintf(t + wcslen(t), 30, L", and %d more", n - 1); } }
  say(k, t, say_ || *s ? SEMI : TEXT, 13.5f, say_ || *s ? c : p.sub, 18, 107.5f, w - 6);
  if (say_ && typed.added) button(p, 14, 119, 68, 27, L"Undo", c, false, A_BACK); else button(p, 14, 119, 114, 27, L"Open planner", c, false, A_OPEN, -1);
}
static void rows(Pane &p, Occ *o, int n, int all, float y, float step, bool late, int h = BLUE) { // late: the first ones are from earlier days
  int t = today(), now = minute_now(), next = -1; for (int i = 0; i < n && next < 0; i++) if (o[i].day == t && !o[i].done && o[i].time >= now) next = i;
  for (int i = 0; i < n; i++, y += step) {
    const J *it = o[i].it; bool old = late && o[i].day < t; bool a = hit(p, 8, y, 38, step, A_TICK, 0, str_at(it, L"id"), o[i].day), w = hit(p, 46, y, p.W - 56, step, A_OPEN); float mid = y + step / 2; wchar_t c[40] = L"";
    if (w) box(p.k, 42, y + 1, p.W - 50, step - 2, 9, al(p.fill, .7f));
    tick(p, 27, mid, o[i].done, a, h); if (old) day_words(o[i].day, L"d MMM", c, 40); else if (o[i].time >= 0) clock_words(o[i].time, c);
    float cw = *c ? wide(p.k, c, i == next ? SEMI : TEXT, 13) + 10 : 0; say(p.k, str_at(it, L"title"), TEXT, 15.5f, o[i].done ? p.faint : p.ink, 47, mid + 5.4f, p.W - 65 - cw);
    if (*c) say(p.k, c, i == next ? SEMI : TEXT, 13, old ? hue(p, ORANGE) : i == next ? hue(p, h) : o[i].done ? p.faint : p.sub, p.W - 18 - cw, mid + 4.8f, cw, RIGHT);
    if (i < n - 1 || all > n) box(p.k, 47, y + step - .35f, p.W - 65, .7f, .3f, al(p.fill, .9f));
  }
  if (all > n) { wchar_t m[30]; swprintf(m, 30, L"%d more", all - n); hit(p, 10, y, p.W - 20, step, A_OPEN); say(p.k, m, SEMI, 13.5f, p.sub, 47, y + step / 2 + 4.8f); }
}
static void d_today(Pane &p) {
  static Occ o[60], q[8]; int t = today(), n = min(60, plan_day(t, o, 60)), done = 0, l = plan_late(q, 8), room = 8; wchar_t m[40]; for (int i = 0; i < n; i++) done += o[i].done; say(p.k, L"Today", BIG, 25, p.ink, 18, 41);
  if (!n && !l) { dog(p, p.W / 2, 196, 104, A_SIT, 355, !p.light); say(p.k, L"A free day", SEMI, 18, p.ink, 16, 230, p.W - 32, MIDDLE); say(p.k, L"Type a plan, or open the planner", TEXT, 14, p.sub, 16, 252, p.W - 32, MIDDLE); hit(p, 10, 50, p.W - 20, p.H - 60, A_OPEN); return; }
  float part = n ? (float)done / n : 0; Hue c = hue(p, BLUE); ring(p.k, p.W - 32, 32, 11.5f, 5, 1, al(c, .24f), al(c, .24f)); ring(p.k, p.W - 32, 32, 11.5f, 5, part, c, c); if (n) { swprintf(m, 40, done == n ? L"All done" : L"%d of %d", done, n); say(p.k, m, TEXT, 13.5f, p.sub, 120, 37, p.W - 172, RIGHT); }
  static Occ r[68]; int k = 0, late = min(l, n > 5 ? 2 : 3); for (int i = 0; i < late; i++) r[k++] = q[i];
  if (k + n > room) { for (int s = 0; s < 2; s++) for (int i = 0; i < n; i++) if (o[i].done == (s == 1)) r[k++] = o[i]; } else for (int i = 0; i < n; i++) r[k++] = o[i]; // what is done goes last when there is no room for everything
  int all = l + n; if (all > room) room = 7; rows(p, r, min(k, room), all, 58, 33, true);
}
static void d_next(Pane &p) {
  static Occ o[60]; int t = today(), now = minute_now(), n = min(60, plan_day(t, o, 60)), at_ = -1; bool running = false; wchar_t c[40], m[120]; Hue h = hue(p, ORANGE); for (int i = 0; i < n && at_ < 0; i++) if (o[i].time >= 0 && !o[i].done) { int d = (int)num_at(o[i].it, L"dur", 0); if (o[i].time >= now - 1) at_ = i; else if (o[i].time + d > now) { at_ = i; running = true; } }
  if (at_ < 0) {
    head(p, IC_CLOCK_COUNTDOWN, ORANGE, L"Next up"); int d, mi; wcscpy(m, L"Plans with a time show here"); if (plan_next(t + 1, -1, d, mi)) { n = min(60, plan_day(d, o, 60)); for (int i = 0; i < n; i++) if (o[i].time == mi && !o[i].done) { wchar_t w[40]; clock_words(mi, c); if (d == t + 1) wcscpy(w, L"Tomorrow"); else day_words(d, L"ddd d MMM", w, 40); swprintf(m, 120, L"%ls %ls  %ls", w, c, str_at(o[i].it, L"title")); break; } }
    empty(p, IC_MOON_STARS, INDIGO, n ? L"Nothing more today" : L"Your day is open", m); return;
  }
  const J *it = o[at_].it; int left = max(0, o[at_].time - now), dur = (int)num_at(it, L"dur", 0); float part = running ? min(1.f, (float)(now - o[at_].time) / max(1, dur)) : left <= 0 ? 1 : left < 180 ? 1 - left / 180.f : .02f;
  ring(p.k, 68, 79, 43, 11, 1, al(h, .22f), al(h, .22f)); ring(p.k, 68, 79, 43, 11, part, 0xffff6a3d, 0xffffc23a);
  if (running || !left) { say(p.k, L"Now", BIG, 23, p.ink, 28, 87, 80, MIDDLE); } else { if (left < 100) { swprintf(c, 40, L"%d", left); wcscpy(m, L"min"); } else { swprintf(c, 40, L"%d h", left / 60); swprintf(m, 40, left % 60 ? L"%d min" : L" ", left % 60); } say(p.k, c, BIG, left < 100 ? 33 : 25, p.ink, 28, 85, 80, MIDDLE); say(p.k, m, TEXT, 12, p.sub, 28, 102, 80, MIDDLE); }
  bool over = hit(p, 126, 14, p.W - 136, 82, A_OPEN); say(p.k, L"Next up", SEMI, 14, h, 132, 35); say(p.k, str_at(it, L"title"), BIG, 20.5f, over ? h : p.ink, 132, 63, p.W - 148);
  if (running) { clock_words((o[at_].time + dur) % 1440, c); swprintf(m, 60, L"until %ls", c); } else { clock_words(o[at_].time, c); swprintf(m, 60, L"at %ls", c); } say(p.k, m, TEXT, 14.5f, p.sub, 132, 86, p.W - 148); button(p, 132, 106, 78, 32, L"Done", h, false, A_TICK, 0, str_at(it, L"id"), t);
}
// A picture that fills the whole tile
static void paper(Pane &p, Hue top, Hue bottom) { box(p.k, 0, 0, p.W, p.H, R, top, bottom); }
static void rim(Pane &p) { frame(p.k, 0, 0, p.W, p.H, R, 1, 0x30ffffff); }
static float level = -1, aim = 0;                                         // the water, while it is being poured
static void d_water(Pane &p) {
  double have = water_on(today()), want = water_target(), part = want > 0 ? min(1., have / want) : 0; if (p.real && level < 0) level = aim = (float)part; float v = p.real ? level : (float)part, y = p.H - (v > 0 ? 12 + v * (p.H - 34) : 0); wchar_t t[40], u[40]; Ink &k = p.k; bool oz = water_oz();
  if (v > 0) { wave(k, p.W, p.H, R, y - 1, 3.2f, .040f, 1.2f, 0x7048b8ff, 0x703a8dff); wave(k, p.W, p.H, R, y + 3, 3.6f, .034f, 4.1f, 0xff35b4ff, 0xff1668f2); }
  if (oz) { swprintf(t, 40, L"%.0f", have / 29.5735); swprintf(u, 40, L"of %.0f oz", want / 29.5735); } else { swprintf(t, 40, have >= 1000 ? L"%.4g" : L"%.0f", have >= 1000 ? floor(have / 10 + .5) / 100 : have); swprintf(u, 40, have >= 1000 ? L"of %.3g L" : L"ml of %.3g L", want / 1000); }
  float big = wcslen(t) > 3 ? 34 : 40; for (int i = 0; i < 2 && wide(k, u, TEXT, 14) > 124 - wide(k, t, BIG, big); i++) if (big > 34) big = 34; else { wcscpy(u, oz ? L"oz" : have >= 1000 ? L"L" : L"ml"); break; } // it has to fit beside the number
  for (int part_ = 0; part_ < 2; part_++) { // the words are white where the water covers them
    if (part_ && v <= 0) break;
    if (v > 0) k.g->SetClip(part_ ? RectF(0, y + 3, p.W, p.H) : RectF(0, 0, p.W, y + 3));
    Hue a = part_ ? WHITE : p.ink, b = part_ ? 0xd0ffffff : p.sub, c = part_ ? WHITE : hue(p, BLUE);
    icon(k, IC_DROP, 17, c, 24.5f, 24.5f); say(k, L"Water", SEMI, 14, c, 37, 29.5f); float w = say(k, t, BIG, big, a, 15, 78); say(k, u, TEXT, 14, b, 19 + w, 78, 124 - w); k.g->ResetClip(); }
  bool a = hit(p, 105, 105, 40, 40, A_DRINK), b = have > 0 && hit(p, 14, 110, 34, 34, A_UNDRINK); disc(k, 125, 125, a ? 20 : 19, v > .16f ? WHITE : hue(p, BLUE)); icon(k, IB_PLUS, 18, v > .16f ? 0xff1a6ff0 : WHITE, 125, 125);
  if (have > 0) { disc(k, 31, 127, 14, b ? 0x80ffffff : v > .12f ? 0x48ffffff : p.fill); icon(k, IB_MINUS, 13, v > .12f ? WHITE : p.ink, 31, 127); }
}
static int focusPick = -1;
static void lengths(int *v) { static const int D[] = {25, 50, 90}; const J *l = at(at(plan(), L"profile"), L"lengths"); const J *x = l ? l->first : nullptr; for (int i = 0; i < 3; i++, x = x ? x->next : nullptr) v[i] = x && x->n >= 1 && x->n <= 600 ? (int)x->n : D[i]; }
static void d_focus(Pane &p) {
  int l = p.real ? focus_left() : 0, v[3]; lengths(v); int pick = focusPick < 0 ? 0 : focusPick; Hue c = hue(p, INDIGO); bool h = hit(p, 22, 10, 114, 110, A_FOCUS); wchar_t t[20]; ring(p.k, 79, 66, 45, 11, 1, al(c, .24f), al(c, .24f));
  if (l) { ring(p.k, 79, 66, 45, 11, min(1.f, (float)l / max(1, focus_length())), 0xff6f6cff, 0xffc86bff); swprintf(t, 20, l >= 3600 ? L"%d:%02d:%02d" : L"%d:%02d", l >= 3600 ? l / 3600 : l / 60, l >= 3600 ? l / 60 % 60 : l % 60, l % 60); say(p.k, t, BIG, l >= 3600 ? 17 : 23, p.ink, 34, 72, 90, MIDDLE); icon(p.k, IC_STOP, h ? 16 : 13, h ? c : p.sub, 79, 88); say(p.k, L"Focus", SEMI, 13, c, 16, 142, p.W - 32, MIDDLE); return; }
  ring(p.k, 79, 66, 45, 11, 1, 0xff6f6cff, 0xffc86bff); swprintf(t, 20, L"%d", v[pick]); say(p.k, t, BIG, 32, p.ink, 39, 72, 80, MIDDLE); icon(p.k, IC_PLAY, h ? 17 : 14, c, 80, 90);
  for (int i = 0; i < 3; i++) { float x = 17 + i * 42; bool o = hit(p, x, 125, 40, 24, A_LENGTH, i); if (i == pick || o) box(p.k, x, 126, 40, 22, 11, i == pick ? p.fill : al(p.fill, .6f)); swprintf(t, 20, L"%d", v[i]); say(p.k, t, i == pick ? SEMI : TEXT, 13, i == pick ? p.ink : p.sub, x, 141.6f, 40, MIDDLE); }
}
static void d_habits(Pane &p) {
  int t = today(), due = 0, done = 0, n = 0; const J *l = at(plan(), L"habits"), *show[4]; wchar_t m[40] = L"", k[11]; day_text(t, k); Hue c = hue(p, GREEN); if (l) for (const J *h = l->first; h; h = h->next) if (habit_due(h, t)) { due++; done += on_at(at(h, L"log"), k); if (n < 4) show[n++] = h; }
  if (l) for (const J *h = l->first; h && n < 4; h = h->next) if (!habit_due(h, t)) show[n++] = h; // today's first
  if (due) swprintf(m, 40, done == due ? L"All done" : L"%d of %d", done, due);
  head(p, IC_LIGHTNING, GREEN, L"Habits", m); float cw = (p.W - 20) / 4;
  for (int i = 0; i < 4; i++) { float x = 10 + cw * i, cx = x + cw / 2, cy = 70;
    if (i >= n) { if (i > n) break; bool o = hit(p, x, 42, cw, 108, A_OPEN, 3); ring(p.k, cx, cy, 22, 6, 1, o ? al(c, .3f) : p.fill, o ? al(c, .3f) : p.fill); icon(p.k, IB_PLUS, 15, o ? c : p.sub, cx, cy); say(p.k, L"Add", TEXT, 12, p.sub, x + 2, 115, cw - 4, MIDDLE); break; }
    const J *h = show[i]; const wchar_t *name = str_at(h, L"name"); bool on = on_at(at(h, L"log"), k), o = hit(p, x, 42, cw, 108, A_HABIT, 0, str_at(h, L"id"), t); int got = 0, all = 0; for (int d = t - 6; d <= t; d++) { wchar_t z[11]; day_text(d, z); bool y = on_at(at(h, L"log"), z); got += y; all += y || habit_due(h, d); }
    ring(p.k, cx, cy, 22, 6, 1, al(c, .22f), al(c, .22f)); ring(p.k, cx, cy, 22, 6, all ? (float)got / all : 0, c, c); if (on) { disc(p.k, cx, cy, 14, c); icon(p.k, IB_CHECK, 16, WHITE, cx, cy + .4f); } else { if (o) disc(p.k, cx, cy, 14, al(c, .3f)); wchar_t f[3] = {(wchar_t)(INT_PTR)CharUpperW((LPWSTR)(INT_PTR)*name), 0}; say(p.k, f, SEMI, 17, p.ink, cx - 15, cy + 6, 30, MIDDLE); }
    wchar_t one[60]; lstrcpynW(one, name, 60); const wchar_t *two = nullptr; if (wide(p.k, one, SEMI, 12) > cw - 5) for (int j = (int)wcslen(one) - 1; j > 0; j--) if (one[j] == ' ') { one[j] = 0; if (wide(p.k, one, SEMI, 12) <= cw - 5) { two = name + j + 1; break; } one[j] = ' '; } // a long name takes two lines
    say(p.k, one, SEMI, 12, p.ink, x + 2, 115, cw - 4, MIDDLE); if (two) say(p.k, two, SEMI, 12, p.ink, x + 2, 129, cw - 4, MIDDLE); float y = two ? 145 : 132; int s = habit_streak(h, t); if (s > 1) { swprintf(m, 24, L"%d", s); float w = wide(p.k, m, SEMI, 12) + 13; icon(p.k, IC_FIRE, 12.5f, hue(p, ORANGE), cx - w / 2 + 5, y - 4.4f); say(p.k, m, SEMI, 12, p.sub, cx - w / 2 + 13, y); } }
}
static void d_gogo(Pane &p) {
  int d, a, s = score(d, a), m = minute_now(), f; Ink &k = p.k; bool night = m >= 1260 || m < 300, dusk = m >= 1020 && !night, dawn = m >= 300 && m < 480; wchar_t t[40]; f = s >= 60 ? A_HAPPY : m >= 1200 && s >= 0 && s < 25 && !night ? A_CRY : night ? A_NAP : A_SIT;
  if (night) paper(p, 0xff0f1538, 0xff39418f); else if (dusk) paper(p, 0xff5a4ad0, 0xffff9468); else if (dawn) paper(p, 0xff7f8cf5, 0xffffc49a); else paper(p, 0xff2f93f7, 0xffa9e2ff);
  if (night) { static const float S[][3] = {{98, 24, 1}, {118, 44, 1.4f}, {82, 58, .9f}, {140, 64, 1}, {26, 74, 1.1f}, {58, 88, .8f}, {128, 16, .8f}}; for (auto &q : S) disc(k, q[0], q[1], q[2], 0xd0ffffff); } else disc(k, dawn || dusk ? 30 : 128, dawn || dusk ? 112 : 34, dawn || dusk ? 20 : 15, dawn || dusk ? 0xffffe0a8 : 0xfffff0b0);
  hill(k, p.W, p.H, R, 34, 268, 144, night ? 0xff1d2a5c : dusk ? 0xff5d3b9a : 0xff4fbf73); hill(k, p.W, p.H, R, 126, 292, 160, night ? 0xff16214a : dusk ? 0xff4a2f85 : 0xff37a862); dog(p, 96, 147, 90, f, 355, true);
  if (s < 0) wcscpy(t, L"Hi!"); else if (!a) wcscpy(t, L"Drink up"); else if (d == a) wcscpy(t, L"All done"); else swprintf(t, 40, L"%d of %d", d, a); say(k, t, BIG, 19, WHITE, 15, 32, 128); say(k, s < 0 ? L"What's the plan?" : !a || d == a ? L"Good human" : L"done today", TEXT, 12.5f, 0xe0ffffff, 15.5f, 49, 128); rim(p); hit(p, 6, 6, p.W - 12, p.H - 12, A_OPEN);
}
static const Hue FACE[] = {0x60a0a0b0, 0xffff6f61, 0xffffa24d, 0xffffd34d, 0xff9adf5c, 0xff3dd6a3};
static void look_face(Ink &k, float x, float y, float r, int mood, bool lit) {
  disc(k, x, y, r, lit ? FACE[mood] : al(FACE[mood], .45f)); Hue d = mood ? 0xd8352208 : 0xb0ffffff; float e = r * .34f; disc(k, x - e, y - r * .2f, r * .115f, d); disc(k, x + e, y - r * .2f, r * .115f, d); float t = r * .13f;
  if (mood == 3 || !mood) line(k, x - e * .95f, y + r * .34f, x + e * .95f, y + r * .34f, t, d); else if (mood > 3) smile(k, x, mood == 4 ? y - r * .02f : y - r * .08f, mood == 4 ? r * .46f : r * .56f, t, mood == 4 ? .85f : 1.05f, true, d); else smile(k, x, mood == 1 ? y + r * .86f : y + r * .92f, r * .5f, t, mood == 1 ? .95f : .7f, false, d);
}
static void d_mood(Pane &p) {
  static const wchar_t *W[] = {L"Mood", L"Rough", L"Low", L"Okay", L"Good", L"Great"}; int m = mood_on(today()), over = 0; for (int i = 1; i <= 5; i++) if (hit(p, 79 + (i - 3) * 27.f - 13.5f, 116, 27, 32, A_MOOD, i)) over = i;
  int s = over ? over : m; head(p, IC_SMILEY, YELLOW, W[s]); look_face(p.k, 79, 74, 31, s, true); for (int i = 1; i <= 5; i++) { float x = 79 + (i - 3) * 27.f; look_face(p.k, x, 132, i == over ? 12 : 10.5f, i, !m || i == s); if (i == m) ring(p.k, x, 132, 13.4f, 1.6f, 1, p.ink, p.ink); }
}
static int shade_of(const Occ &o) { return on_at(o.it, L"cal") ? RED : at(o.it, L"repeat") && at(o.it, L"repeat")->t == J::OBJ ? INDIGO : o.time >= 0 ? BLUE : TEAL; }
static void d_week(Pane &p) {
  static Occ o[40]; int t = today(), a = t - (weekday(t) - week_start(plan()) + 7) % 7; float w = (p.W - 20) / 7;
  for (int i = 0; i < 7; i++) { int d = a + i, n = min(40, plan_day(d, o, 40)), y, mo, k; float x = 10 + i * w; wchar_t s[20], c[8]; day_words(d, L"ddd", s, 20); day_parts(d, y, mo, k); swprintf(c, 8, L"%d", k); bool h = hit(p, x, 8, w, p.H - 16, A_OPEN, 1), now = d == t; if (now || h) box(p.k, x + 1, 8, w - 2, p.H - 16, 17, now ? al(p.fill, .85f) : al(p.fill, .5f));
    say(p.k, s, now ? SEMI : TEXT, 13, now ? hue(p, RED) : p.sub, x + 11, 30); if (now) disc(p.k, x + w - 23, 25.4f, 12.5f, hue(p, RED)); say(p.k, c, SEMI, now ? 14.5f : 16, now ? WHITE : d < t ? p.sub : p.ink, x + w - 38, now ? 30.6f : 31, 30, MIDDLE);
    int m = n > 4 ? 3 : n; for (int j = 0; j < m; j++) { float q = 44 + j * 25.5f; Hue b = o[j].done ? p.sub : hue(p, shade_of(o[j])); box(p.k, x + 6, q, w - 12, 23, 6.5f, al(b, o[j].done ? .16f : p.light ? .17f : .27f)); box(p.k, x + 9, q + 4.5f, 3, 14, 1.5f, b); say(p.k, str_at(o[j].it, L"title"), SEMI, 11.5f, o[j].done ? p.sub : p.ink, x + 16, q + 15.6f, w - 26); }
    if (n > m) { swprintf(s, 20, L"%d more", n - m); say(p.k, s, SEMI, 11.5f, p.sub, x + 11, 136); } }
}
static int monthAt = 0, daySel = 0;                                       // months away from this one, and the day that was clicked
static void d_month(Pane &p) {
  static Occ o[60]; int t = today(), y, m, d; day_parts(t, y, m, d); int k = y * 12 + m - 1 + (p.real ? monthAt : 0); y = k / 12; m = k % 12 + 1; int first = day_from(y, m, 1), len = month_days(y, m), start = week_start(plan()); wchar_t s[80]; day_words(first, L"MMMM", s, 80); float w = say(p.k, s, BIG, 23, p.ink, 18, 40); day_words(first, L"yyyy", s, 20); say(p.k, s, TEXT, 23, p.faint, 24 + w, 40);
  for (int i = 0; i < 2; i++) { float x = p.W - 66 + i * 34; bool h = hit(p, x - 15, 17, 30, 30, A_MONTH, i ? 1 : -1); disc(p.k, x, 32, 14, h ? al(p.fill, 1.8f) : p.fill); icon(p.k, i ? IB_CARET_RIGHT : IB_CARET_LEFT, 14, p.ink, x + (i ? .8f : -.8f), 32); }
  float cw = (p.W - 24) / 7; for (int i = 0; i < 7; i++) { day_words(day_from(2026, 11, 1) + (i + start) % 7, L"ddd", s, 80); s[2] = 0; say(p.k, s, SEMI, 11.5f, p.sub, 12 + i * cw, 67, cw, MIDDLE); }
  int off = (weekday(first) - start + 7) % 7, sel = p.real && daySel >= first && daySel < first + len ? daySel : t >= first && t < first + len ? t : first; float ch = off + len > 35 ? 34 : 40, y0 = 76;
  for (int i = 0; i < len; i++) { int e = first + i, c = (off + i) % 7, r = (off + i) / 7, n = plan_day(e, o, 60); float mid = 12 + c * cw + cw / 2, q = y0 + r * ch + 14; bool h = hit(p, mid - cw / 2, q - 16, cw, ch, A_DAY, 0, L"", e); if (e == t) disc(p.k, mid, q, 14.5f, hue(p, RED)); else if (e == sel || h) disc(p.k, mid, q, 14.5f, e == sel ? p.fill : al(p.fill, .6f));
    swprintf(s, 80, L"%d", i + 1); say(p.k, s, e == t ? SEMI : TEXT, 15, e == t ? WHITE : e < t ? p.sub : p.ink, mid - 20, q + 5.4f, 40, MIDDLE); int dots = min(3, n); for (int j = 0; j < dots; j++) disc(p.k, mid - (dots - 1) * 2.7f + j * 5.4f, q + 19, 1.8f, hue(p, shade_of(o[j]))); }
  box(p.k, 18, 286, p.W - 36, .8f, .4f, p.fill); int n = min(60, plan_day(sel, o, 60)); wchar_t f[240]; day_words(sel, L"ddd d", s, 80); w = say(p.k, s, SEMI, 13.5f, sel == t ? hue(p, RED) : p.ink, 18, 311); *f = 0; if (!n) wcscpy(f, L"Nothing planned"); for (int i = 0; i < n && wcslen(f) < 150; i++) { if (i) wcscat(f, L", "); wcsncat(f, str_at(o[i].it, L"title"), 40); } say(p.k, f, TEXT, 13.5f, p.sub, 28 + w, 311, p.W - 46 - w);
}
static void d_goals(Pane &p) {
  static const Hue C[][2] = {{0xffa06bff, 0xffff6fb5}, {0xffff6f8f, 0xffffa94d}, {0xff3d9bff, 0xff45d9c8}}; const J *l = at(plan(), L"goals"); wchar_t w[90]; int n = 0; head(p, IC_TARGET, PURPLE, L"Goals");
  if (l) for (const J *g = l->first; g && n < 3; g = g->next, n++) { float y = 42 + n * 37.5f; double f = goal_part(g, w, 90); float ww = *w ? wide(p.k, w, TEXT, 12.5f) + 10 : 0; hit(p, 10, y, p.W - 20, 35, A_OPEN, 2); say(p.k, str_at(g, L"title"), SEMI, 14, p.ink, 16, y + 14, p.W - 32 - ww); if (*w) say(p.k, w, TEXT, 12.5f, p.sub, p.W - 16 - ww, y + 14, ww, RIGHT); bar(p, 16, y + 21, p.W - 32, 7, max(0., f), C[n][0], C[n][1]); }
  if (!n) empty(p, IC_TROPHY, PURPLE, L"What do you want from 2027?", L"Add a goal in the planner", 2);
}
static void d_workout(Pane &p) {
  int t = today(), a = t - (weekday(t) - week_start(plan()) + 7) % 7, done = 0, all = 0; bool rest; wchar_t m[60] = L"", n[90]; Hue c = hue(p, GREEN);
  for (int i = 0; i < 7; i++) { bool r, o = workout_over(workout_done(a + i), a + i), w = workout_plan(a + i, r) != nullptr; done += o; all += w || o; } hit(p, 10, 10, p.W - 20, p.H - 20, A_OPEN, 4);
  const J *w = workout_plan(t, rest), *s = workout_done(t); if (s && (!at(s, L"sets") || !at(s, L"sets")->first) && !w) s = nullptr; int want = sets_in(at(s ? s : w, L"items")), got = 0; if (s && at(s, L"sets")) for (const J *x = at(s, L"sets")->first; x; x = x->next) got++;
  bool over = s && workout_over(s, t); float part = over ? 1 : want ? (float)got / want : 0; ring(p.k, 68, 79, 43, 11, 1, al(c, .22f), al(c, .22f)); ring(p.k, 68, 79, 43, 11, part, 0xff23c55e, 0xffb6e640); icon(p.k, s || w ? IC_BARBELL : IC_MOON_STARS, 27, c, 68, s || w ? 71 : 79); if (s || w) { swprintf(n, 40, L"%d/%d", got, max(want, got)); say(p.k, n, SEMI, 13.5f, p.ink, 28, 99, 80, MIDDLE); }
  say(p.k, L"Workout", SEMI, 14, c, 132, 35); say(p.k, s || w ? str_at(s ? s : w, L"name") : rest ? L"Rest day" : L"No workout", BIG, 20.5f, p.ink, 132, 62, p.W - 148); if (all) swprintf(m, 60, L"%d of %d this week", done, all); else wcscpy(m, L"Choose your week"); say(p.k, over ? L"Well trained!" : m, TEXT, 14, p.sub, 132, 83, p.W - 148);
  for (int i = 0; i < 7; i++) { int d = a + i; bool r, o = workout_over(workout_done(d), d), q = workout_plan(d, r) != nullptr; float x = 143 + i * 26.6f; wchar_t k[20]; day_words(d, L"ddd", k, 20); k[1] = 0; if (o) disc(p.k, x, 119, 11, c); else if (q) disc(p.k, x, 119, 11, p.fill); if (d == t) ring(p.k, x, 119, 11.6f, 1.6f, 1, c, c); say(p.k, k, SEMI, 11.5f, o ? WHITE : d == t ? c : q ? p.ink : p.faint, x - 11, 123.2f, 22, MIDDLE); }
}
static void d_year(Pane &p) {
  int t = today(), y, m, d; day_parts(t, y, m, d); y = max(y, 2027); static bool f[366]; finished_days(y, f); int first = day_from(y, 1, 1), len = day_from(y + 1, 1, 1) - first, good = 0; wchar_t s[40], h[40]; for (int i = 0; i < len && first + i <= t; i++) good += f[i];
  if (t < first) { swprintf(h, 40, L"%d", first - t); swprintf(s, 40, first - t == 1 ? L"day until" : L"days until"); } else { swprintf(h, 40, L"%d", first + len - t); wcscpy(s, first + len - t == 1 ? L"day left in" : L"days left in"); }
  say(p.k, h, BIG, wcslen(h) > 2 ? 40 : 52, p.ink, 14, 62, 104); say(p.k, s, TEXT, 13.5f, p.sub, 17, 84); swprintf(h, 40, L"%d", y); say(p.k, h, SEMI, 13.5f, hue(p, RED), 17, 102); if (good) { swprintf(s, 40, L"%d good", good); disc(p.k, 21, 131.5f, 4, hue(p, GREEN)); say(p.k, s, TEXT, 12.5f, p.sub, 30, 136); }
  float dx = 6.35f, dy = 11; int i = 0; for (int mo = 1; mo <= 12; mo++) for (int k = 0; k < month_days(y, mo); k++, i++) { int e = first + i; disc(p.k, 122 + k * dx, 18.5f + (mo - 1) * dy, e == t ? 3.1f : 2.1f, e == t ? hue(p, RED) : e < t && f[i] ? hue(p, GREEN) : e < t ? p.sub : al(p.faint, .62f)); } hit(p, 6, 6, p.W - 12, p.H - 12, A_OPEN, 2);
}
static void d_coming(Pane &p) {
  const J *l = at(plan(), L"items"); int t = today(), n = 0; Occ o[3]; if (l) for (const J *it = l->first; it; it = it->next) { int d = day_at(it, L"date"); const J *r = at(it, L"repeat"); if (d <= t || on_at(it, L"done") || (r && r->t == J::OBJ)) continue; int i = min(n, 3); while (i > 0 && o[i - 1].day > d) { if (i < 3) o[i] = o[i - 1]; i--; } if (i < 3) { o[i] = {it, d, time_on(it, d), false, 0, 0}; n = min(3, n + 1); } }
  for (int i = 0; i < n; i++) { float y = 12 + i * 45.5f; wchar_t a[40], b[40]; int k = o[i].day - t; if (hit(p, 10, y, p.W - 20, 44, A_OPEN, 1)) box(p.k, 8, y, p.W - 16, 43, 13, al(p.fill, .6f)); if (k == 1) wcscpy(b, L"Tomorrow"); else swprintf(b, 40, L"In %d days", k); if (o[i].time >= 0) { clock_words(o[i].time, a); swprintf(b + wcslen(b), 20, L", %ls", a); }
    box(p.k, 14, y + 3, 37, 37, 10, p.light ? 0xf0ffffff : 0xfff6f6fa); day_words(o[i].day, L"MMM", a, 40); CharUpperW(a); say(p.k, a, SEMI, 9, 0xfff0342b, 14, y + 14.5f, 37, MIDDLE); day_words(o[i].day, L"d", a, 40); say(p.k, a, SEMI, 18, 0xff17171c, 14, y + 32.5f, 37, MIDDLE); say(p.k, str_at(o[i].it, L"title"), SEMI, 14.5f, p.ink, 63, y + 19, p.W - 80); say(p.k, b, TEXT, 13, p.sub, 63, y + 36, p.W - 80); }
  if (!n) { head(p, IC_CALENDAR_DOTS, RED, L"Coming up"); empty(p, IC_CALENDAR_BLANK, RED, L"Nothing ahead", L"Exams, trips and deadlines show here"); }
}
static void d_later(Pane &p) {
  const J *l = at(plan(), L"items"); Occ o[3]; int n = 0, all = 0; if (l) for (const J *it = l->first; it; it = it->next) if (!day_at(it, L"date") && !on_at(it, L"done")) { if (n < 3) o[n++] = {it, 0, -1, false, 0, 0}; all++; } wchar_t m[30] = L""; if (all) swprintf(m, 30, L"%d", all); head(p, IC_TRAY, TEAL, L"Later", m); rows(p, o, n, n, 41, 36, false, TEAL);
  if (!n) empty(p, IC_TRAY, TEAL, L"Nothing waiting", L"Try: buy a mouse later");
}
static void d_time(Pane &p) {
  int t = today(), v[7], top = 1, all = 0; wchar_t s[40]; Hue c = hue(p, INDIGO); for (int i = 0; i < 7; i++) { v[i] = focus_on(t - 6 + i); top = max(top, v[i]); all += v[i]; } head(p, IC_CHART_BAR, INDIGO, L"Focus week"); hit(p, 6, 6, p.W - 12, p.H - 12, A_OPEN, 5);
  if (all >= 60) swprintf(s, 40, L"%d h", all / 60); else swprintf(s, 40, L"%d min", all); float w = say(p.k, s, BIG, 34, p.ink, 15, 82, 120); (void)w; if (all >= 60 && all % 60) { swprintf(s, 40, L"and %d min", all % 60); say(p.k, s, TEXT, 14, p.sub, 17, 103); } swprintf(s, 40, L"Today %d min", v[6]); say(p.k, s, SEMI, 13, c, 17, 139);
  for (int i = 0; i < 7; i++) { float h = v[i] ? max(12.f, 82.f * v[i] / top) : 5, x = 146 + i * 25.2f; box(p.k, x, 125 - h, 17, h, 6, i == 6 ? 0xff7f7cff : al(c, v[i] ? .5f : .25f), i == 6 ? 0xffb06bff : 0); day_words(t - 6 + i, L"ddd", s, 20); s[1] = 0; say(p.k, s, i == 6 ? SEMI : TEXT, 11.5f, i == 6 ? c : p.sub, x - 4, 142, 25, MIDDLE); }
}
void widget_preview(HDC dc, const RECT &r, int i, COLORREF back, float strength) {
  float w = side(K[i].w), h = side(K[i].h), s = min((r.right - r.left) / w, (r.bottom - r.top) / h); Canvas c((int)(w * s), (int)(h * s)); if (!c.bits) return;
  for (int k = 0; k < c.w * c.h; k++) c.bits[k] = 0xff000000 | GetRValue(back) << 16 | GetGValue(back) << 8 | GetBValue(back);
  { Brush_ b(c, s, 0, 0); Ink k = {c.bits, c.w, c.h, s, 0, 0, &b.g}; box(k, 0, 0, w, h, R, 0xff3a3a40, 0xff303035); Pane p = {k, c, w, h}; tone(p, false); p.n = 0; p.hot = -1; p.real = false; K[i].draw(p); if (strength < 1) for (int q = 0; q < c.w * c.h; q++) { DWORD v = 0xff000000 | GetRValue(back) << 16 | GetGValue(back) << 8 | GetBValue(back); c.bits[q] = mix(v, c.bits[q], strength); } }
  BitBlt(dc, (r.left + r.right - c.w) / 2, (r.top + r.bottom - c.h) / 2, c.w, c.h, c.dc, 0, 0, SRCCOPY);
}

// ---- The tiles on the desktop
enum { OFF, FRONT, BACK };
static struct Tile { HWND w; int x, y, hot, n; Hit hits[44]; bool track; Canvas *pic; } T[WG_COUNT + 1];  // the last one is the small bar with buttons
static Look tint;                                                       // one look for all of them, from the whole wallpaper
static float zs = 1;                                                     // pixels for one unit. On a small screen everything shrinks a little, so it fits
static int tp(float v) { return (int)floorf(v * zs + .5f); }
static int where = OFF, lastDay = 0, grabbed = -1; static bool raised = false, moved = false; static POINT from, start; static DWORD opened = 0; static float show_ = 1; static HWND came; // came: the window that was in front before
static const int BAR = WG_COUNT; static const float BW = 404, BH = 52;
static RECT area() { RECT r; SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0); return r; }
static void measure() { RECT a = area(); float w = (a.right - a.left) / sc, h = (a.bottom - a.top) / sc; bool five = widget_on(WG_LATER) || widget_on(WG_TIME); zs = sc * max(.6f, min(1.f, min((w - SIDE * 2) / side(8), five ? (h - TOP - 12) / side(5) : (h - TOP - BH - 26) / side(4)))); } // a fifth row may go under the buttons
static float tw(int i) { return i == BAR ? BW : side(K[i].w); } static float th(int i) { return i == BAR ? BH : side(K[i].h); }
static void d_bar(Pane &p) {
  static const wchar_t *N[] = {L"Planner", L"Choose widgets", L"Hide"}, *I[] = {IC_CALENDAR_CHECK, IC_SQUARES_FOUR, IC_EYE_SLASH}; static const int A[] = {A_OPEN, A_CHOOSE, A_HIDE}; float x = 6; static const float w[] = {116, 170, 102};
  for (int i = 0; i < 3; i++) { bool h = hit(p, x, 6, w[i], 40, A[i], i ? 0 : -1); if (h) box(p.k, x, 6, w[i], 40, 20, p.fill); icon(p.k, I[i], 18, p.ink, x + 24, 26); say(p.k, N[i], SEMI, 14.5f, p.ink, x + 39, 31.2f); x += w[i] + 2; }
}
static int paneOf = -1; static Canvas *pane; // the glass of the tile that was drawn last, for typing, pouring and the seconds of focus time
static void pane_free() { delete pane; pane = nullptr; paneOf = -1; }
static void make_pane(Canvas &c, int i) {
  Tile &t = T[i]; int w = tp(tw(i)), h = tp(th(i)), air = tp(AIR); float r = i == BAR ? BH / 2 : R;
  Shot s; wall_cut(s, t.x, t.y, w, h); double m = 0; look(s, 0, 0, w, h, &m); double q = tint.light ? (214 - m) / max(1., 253 - m) : (m - 46) / max(1., m - 25); // enough tint to read the words on any part of the picture
  Ink k = {c.bits, c.w, c.h, zs, (float)air, (float)air, nullptr}; shade(k, 0, 5, tw(i), th(i), r, AIR - 6, tint.light ? 0x38101828 : 0x5c000008); glass(c, air, air, w, h, r * zs, s, -air, -air, tint, (float)max(.52, min(.88, q))); free(s.p);
}
static void draw(int i) {
  Tile &t = T[i]; if (!t.w) return;
  int air = tp(AIR); Canvas *made = new Canvas(tp(tw(i)) + air * 2, tp(th(i)) + air * 2), &c = *made; if (!c.bits) { delete made; return; }
  if (paneOf != i || !pane || pane->w != c.w || pane->h != c.h) { make_pane(c, i); pane_free(); if (where != OFF && show_ >= 1 && (pane = new Canvas(c.w, c.h))->bits) { memcpy(pane->bits, c.bits, c.w * c.h * 4); paneOf = i; } } else memcpy(c.bits, pane->bits, c.w * c.h * 4);
  { Brush_ b(c, zs, (float)air, (float)air); Ink k = {c.bits, c.w, c.h, zs, (float)air, (float)air, &b.g}; Pane p = {k, c, tw(i), th(i)}; tone(p, tint.light); p.n = 0; p.hot = t.hot; p.real = true; if (i == BAR) d_bar(p); else K[i].draw(p); t.n = p.n; memcpy(t.hits, p.hits, sizeof(Hit) * p.n); }
  push(t.w, t.x - air, t.y - air + tp(12 * (1 - show_)), c, (BYTE)(255 * show_)); delete t.pic; t.pic = nullptr; if (show_ < 1) t.pic = made; else delete made; // kept while they fade in
}
static void draw_all() { for (int i = 0; i <= BAR; i++) draw(i); }
static void run(const wchar_t *arg) { wchar_t me[MAX_PATH]; if (GetModuleFileNameW(0, me, MAX_PATH)) ShellExecuteW(0, 0, me, arg, 0, SW_SHOWNORMAL); }
static void order() { // on top of everything, or behind every window
  for (int i = 0; i <= BAR; i++) if (T[i].w) { bool top = where == FRONT || raised; SetWindowPos(T[i].w, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); if (!top) SetWindowPos(T[i].w, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
}
static void stop_typing() { if (!typed.typing) return; typed.typing = typed.all = false; if (T[WG_ADD].w) { KillTimer(T[WG_ADD].w, 2); draw(WG_ADD); } }
static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
static void drop(int i) { if (paneOf == i) pane_free(); delete T[i].pic; T[i].pic = nullptr; if (T[i].w) { HWND w = T[i].w; T[i].w = 0; DestroyWindow(w); } }
static void go_back(bool give) { if (where != FRONT) return; where = BACK; drop(BAR); stop_typing(); order(); if (give && came && IsWindow(came)) SetForegroundWindow(came); }
static void type() { HWND w = T[WG_ADD].w; if (!w) return; typed.typing = typed.blink = true; typed.all = false; typed.at = (int)wcslen(typed.t); SetForegroundWindow(w); SetFocus(w); SetTimer(w, 2, 530, 0); draw(WG_ADD); }

static bool taken(int me, int x, int y, int w, int h) { for (int i = 0; i < WG_COUNT; i++) if (i != me && T[i].w && x < T[i].x + tp(tw(i)) && x + w > T[i].x && y < T[i].y + tp(th(i)) && y + h > T[i].y) return true; return false; }
static void settle(int i) { if (paneOf == i) pane_free(); // where it was left, else its own place, else the first free one
  RECT a = area(); bool on; int rx, ry, w = tp(tw(i)), h = tp(th(i)); saved(i, on, rx, ry); Tile &t = T[i];
  auto fit = [&](int x, int y) { t.x = max((int)a.left, min(x, (int)a.right - w)); t.y = max((int)a.top, min(y, (int)a.bottom - h)); };
  if (rx >= 0) { fit(a.right - tp((float)rx) - w, a.top + tp((float)ry)); return; }
  auto spot = [&](int c, int r, int &x, int &y) { x = a.right - tp(SIDE + side(8) - c * (U + G)); y = a.top + tp(TOP + r * (U + G)); return x >= a.left + tp(8) && y + h <= a.bottom - tp(4) && x + w <= a.right; };
  int x, y; if (spot(K[i].col, K[i].row, x, y) && !taken(i, x, y, w, h)) { fit(x, y); return; }
  for (int c = 8 - K[i].w; c >= -12; c--) for (int r = 0; r < 8; r++) if (spot(c, r, x, y) && !taken(i, x, y, w, h)) { fit(x, y); return; }
  static int more = 0; fit(a.left + tp(SIDE + more++ % 4 * (side(2) + G)), a.bottom - h - tp(6)); // a full desktop: along the bottom, over the edge of others
}
static void add(int i) {
  WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = inst; c.lpszClassName = L"ShubhSetupTile"; c.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&c); Tile &t = T[i];
  if (i == BAR) { RECT a = area(); t.x = (a.left + a.right - tp(BW)) / 2; t.y = a.bottom - tp(BH + 14); } else settle(i);
  t.hot = -1; t.n = 0; t.track = false; t.w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | (i == WG_ADD ? 0 : WS_EX_NOACTIVATE), c.lpszClassName, i == BAR ? L"Widgets" : K[i].name, WS_POPUP, t.x, t.y, 10, 10, 0, 0, inst, 0); if (t.w) { draw(i); ShowWindow(t.w, SW_SHOWNOACTIVATE); }
}
bool widgets_open() { return where != OFF; }
static HWND first() { for (int i = 0; i <= BAR; i++) if (T[i].w) return T[i].w; return 0; }
void widgets_close() { for (int i = 0; i <= BAR; i++) drop(i); where = OFF; raised = typed.typing = false; grabbed = -1; level = -1; typed.added = 0; *typed.t = *typed.said = 0; typed.at = 0; wall_free(); }
static void pulse(HWND, UINT, UINT_PTR, DWORD) { // only while they are on top: a click elsewhere or Esc sends them to the desktop
  if (where != FRONT) return;
  if (show_ < 1) { show_ = min(1.f, (GetTickCount() - opened) / 190.f); float e = 1 - (1 - show_) * (1 - show_); for (int i = 0; i <= BAR; i++) if (T[i].w && T[i].pic) { push(T[i].w, T[i].x - tp(AIR), T[i].y - tp(AIR) + tp(12 * (1 - e)), *T[i].pic, (BYTE)(255 * e)); if (show_ >= 1) { delete T[i].pic; T[i].pic = nullptr; } } if (show_ >= 1) SetTimer(liveHost, 21, 60, pulse); return; }
  auto ours = [](HWND w) { wchar_t c[32] = L""; if (w) GetClassNameW(w, c, 32); return !wcsncmp(c, L"ShubhSetup", 10) || !wcscmp(c, L"#32768"); }; // our windows, and an open menu
  POINT p; GetCursorPos(&p); HWND f = GetForegroundWindow(); bool esc = GetAsyncKeyState(VK_ESCAPE) & 0x8000 && !typed.typing, click = GetAsyncKeyState(VK_LBUTTON) & 0x8001; // 1: a tap shorter than this timer
  if (esc || (click && grabbed < 0 && !ours(WindowFromPoint(p))) || (f && f != came && !ours(f) && GetTickCount() - opened > 700)) { KillTimer(liveHost, 21); go_back(esc); }
}
void widgets_toggle() {
  if (where == FRONT) { KillTimer(liveHost, 21); HWND w = came; widgets_close(); if (w && IsWindow(w)) SetForegroundWindow(w); return; }
  came = GetForegroundWindow(); opened = GetTickCount(); GetAsyncKeyState(VK_LBUTTON); if (where == BACK) { where = FRONT; raised = false; add(BAR); order(); type(); SetTimer(liveHost, 21, 60, pulse); return; }
  plan_load(); focus_read(); wall_load(); tint = wall_look(); measure(); lastDay = today(); monthAt = daySel = 0; where = FRONT; show_ = 0; for (int i = 0; i <= BAR; i++) if (i == BAR || widget_on(i)) add(i);
  order(); type(); SetTimer(liveHost, 21, 15, pulse);
}
void widgets_choice() {
  if (where == OFF) return;
  float was = zs; measure(); if (zs != was) for (int i = 0; i < WG_COUNT; i++) drop(i); // another size: all of them anew
  for (int i = 0; i < WG_COUNT; i++) { bool on = widget_on(i); if (on && !T[i].w) add(i); else if (!on && T[i].w) drop(i); } order(); if (!first()) widgets_close(); }
void widgets_front(HWND f) {
  if (where == OFF) return;
  wchar_t c[64] = L""; if (f) GetClassNameW(f, c, 64); bool desk = !wcscmp(c, L"Progman") || !wcscmp(c, L"WorkerW"), ours = !wcsncmp(c, L"ShubhSetupTile", 14); if (where == FRONT) { if (!ours && f && GetTickCount() - opened > 700) go_back(false); if (where == FRONT) return; }
  bool under = false; if (desk) for (HWND q = GetWindow(f, GW_HWNDNEXT), me = first(); q && me && !under; q = GetWindow(q, GW_HWNDNEXT)) under = q == me; // "Show desktop" lifts the desktop above them
  if (under != raised && (under || !desk)) { raised = under; order(); }
}
static void pour(HWND w, UINT, UINT_PTR id, DWORD) { level += (aim > level ? 1 : -1) * min(fabsf(aim - level), .022f); if (fabsf(aim - level) < .001f) { level = aim; KillTimer(w, id); } draw(WG_WATER); }
void widgets_plan() {
  if (where == OFF) return;
  float was = level; double want = water_target(); aim = (float)(want > 0 ? min(1., water_on(today()) / want) : 0); if (T[WG_WATER].w && was >= 0 && fabsf(aim - was) > .001f) SetTimer(T[WG_WATER].w, 3, 16, pour); else level = aim;
  for (int i = 0; i < WG_COUNT; i++) if (i != WG_CLOCK) draw(i);
}
void widgets_second() { if (where != OFF) draw(WG_FOCUS); }
void widgets_minute() {
  if (where == OFF) return;
  if (plan_load()) { focus_read(); widgets_plan(); draw(WG_CLOCK); return; }
  if (today() != lastDay) { lastDay = today(); level = -1; draw_all(); return; }
  draw(WG_CLOCK); draw(WG_DAY); draw(WG_NEXT); draw(WG_TODAY); if (minute_now() % 60 == 0) draw(WG_GOGO); if (*typed.said && GetTickCount64() > typed.until) { *typed.said = 0; draw(WG_ADD); }
  if (!typed.typing && !focus_left()) pane_free();
}
static void send() {
  if (!*typed.t) { typed.typing = true; return; }
  Plan k[6]; SYSTEMTIME t; GetLocalTime(&t); int n = read_plans(typed.t, t, k, 6); if (!n) { wcscpy(typed.said, L"I did not get that. Try: gym at 6 pm"); typed.until = GetTickCount64() + 5000; typed.added = 0; draw(WG_ADD); return; }
  bool ok = true; typed.added = 0; for (int i = 0; i < n && ok; i++) if ((ok = plan_add(k[i], typed.id[i]))) { typed.kind[i] = k[i].kind; typed.added++; }
  if (ok) { wchar_t w[180]; plan_words(k[0], w, 180); if (n > 1) swprintf(typed.said, 200, L"Added %d plans", n); else swprintf(typed.said, 200, L"Added: %ls", w); *typed.t = 0; typed.at = 0; } else wcscpy(typed.said, L"The plan file could not be saved.");
  typed.until = GetTickCount64() + 9000; typed.all = false; draw(WG_ADD);
}
static void act(int i, const Hit &h) {
  switch (h.act) {
  case A_TICK: plan_tick(h.id, h.day ? h.day : today()); break; case A_HABIT: habit_tick(h.id, h.day); break; case A_DRINK: water_add(water_glass()); break; case A_UNDRINK: water_undo(); break; case A_MOOD: mood_set(h.arg); break;
  case A_FOCUS: { int v[3]; lengths(v); if (focus_left()) focus_stop(true); else focus_start(v[focusPick < 0 ? 0 : focusPick]); focus_changed(); break; } case A_LENGTH: focusPick = h.arg; draw(i); break;
  case A_MONTH: monthAt += h.arg; daySel = 0; draw(i); break; case A_DAY: daySel = h.day; draw(i); break;
  case A_OPEN: { wchar_t a[20]; swprintf(a, 20, L"/planner %d", h.arg); run(a); go_back(false); break; } case A_CHOOSE: run(L"/choose"); go_back(false); break; case A_HIDE: widgets_close(); closed(); break;
  case A_TYPE: type(); break; case A_SEND: send(); break;
  case A_BACK: for (int k = 0; k < typed.added; k++) plan_remove(typed.kind[k], typed.id[k]); typed.added = 0; wcscpy(typed.said, L"Taken back"); typed.until = GetTickCount64() + 3000; draw(i); }
}
static void put_in(const wchar_t *s) { if (typed.all) { *typed.t = 0; typed.at = 0; typed.all = false; } for (; *s; s++) { int n = (int)wcslen(typed.t); wchar_t c = *s == '\n' || *s == '\t' ? ' ' : *s; if (c < 32 || n > 156) continue; memmove(typed.t + typed.at + 1, typed.t + typed.at, (n - typed.at + 1) * sizeof(wchar_t)); typed.t[typed.at++] = c; } }
static void cut(int a, int b) { if (typed.all) { *typed.t = 0; typed.at = 0; typed.all = false; return; } if (a < 0 || a >= b) return; memmove(typed.t + a, typed.t + b, (wcslen(typed.t + b) + 1) * sizeof(wchar_t)); typed.at = a; }
static void menu(int i) {
  HMENU m = CreatePopupMenu(); AppendMenuW(m, 0, 1, L"Open planner"); AppendMenuW(m, 0, 2, L"Choose widgets"); AppendMenuW(m, 0, 3, L"Put all back in place"); AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, 4, L"Remove this widget"); AppendMenuW(m, 0, 5, L"Hide all widgets\tCtrl+Alt+W");
  POINT p; GetCursorPos(&p); SetForegroundWindow(T[i].w); int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, T[i].w, 0); DestroyMenu(m);
  if (r == 1) run(L"/planner"); else if (r == 2) run(L"/choose"); else if (r == 3) { widgets_home(); for (int k = 0; k < WG_COUNT; k++) if (T[k].w) T[k].x = T[k].y = -30000; for (int k = 0; k < WG_COUNT; k++) if (T[k].w) { settle(k); draw(k); } } else if (r == 4) { widget_set(i, false); widgets_choice(); closed(); } else if (r == 5) { widgets_close(); closed(); }
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  int i = 0; while (i <= BAR && T[i].w != w) i++; if (i > BAR) return DefWindowProcW(w, m, a, b);
  Tile &t = T[i]; auto over = [&](LPARAM l) { float x = GET_X_LPARAM(l) / zs - AIR, y = GET_Y_LPARAM(l) / zs - AIR; for (int k = 0; k < t.n; k++) if (t.hits[k].r.Contains(x, y)) return k; return -1; };
  switch (m) {
  case WM_MOUSEACTIVATE: { POINT p; GetCursorPos(&p); int k = i == WG_ADD ? over(MAKELPARAM(p.x - t.x + tp(AIR), p.y - t.y + tp(AIR))) : -1; if (k < 0 || t.hits[k].act != A_TYPE) return MA_NOACTIVATE; HWND f = GetForegroundWindow(); if (where == BACK && f != w) came = f; return MA_ACTIVATE; } // only the text box takes the keyboard
  case WM_WINDOWPOSCHANGING: if (where == BACK && !raised) { WINDOWPOS *p = (WINDOWPOS *)b; p->hwndInsertAfter = HWND_BOTTOM; p->flags &= ~SWP_NOZORDER; } return 0;
  case WM_SETCURSOR: { POINT p; GetCursorPos(&p); int k = over(MAKELPARAM(p.x - t.x + tp(AIR), p.y - t.y + tp(AIR))); SetCursor(LoadCursor(0, k < 0 ? IDC_ARROW : t.hits[k].act == A_TYPE ? IDC_IBEAM : IDC_HAND)); return TRUE; }
  case WM_MOUSEMOVE: {
    if (!t.track) { TRACKMOUSEEVENT e = {sizeof e, TME_LEAVE, w, 0}; t.track = TrackMouseEvent(&e); }
    if (grabbed == i) { POINT p; GetCursorPos(&p); if (!moved && abs(p.x - from.x) + abs(p.y - from.y) < tp(6)) return 0; if (!moved) { moved = true; t.hot = -1; } RECT r = area(); t.x = max((int)r.left, min((int)(start.x + p.x - from.x), (int)r.right - tp(tw(i)))); t.y = max((int)r.top, min((int)(start.y + p.y - from.y), (int)r.bottom - tp(th(i)))); if (paneOf == i) pane_free(); draw(i); return 0; }
    int k = over(b); if (k != t.hot) { t.hot = k; draw(i); } return 0; }
  case WM_MOUSELEAVE: t.track = false; if (t.hot >= 0) { t.hot = -1; draw(i); } return 0;
  case WM_LBUTTONDOWN: if (i != WG_ADD) stop_typing(); if (i == BAR) return 0; GetCursorPos(&from); start = {t.x, t.y}; grabbed = i; moved = false; SetCapture(w); return 0;
  case WM_LBUTTONUP: {
    bool was = grabbed == i && moved; grabbed = -1; ReleaseCapture();
    if (was) { RECT r = area(); const float q = G; float rx = floorf((r.right - t.x - tp(tw(i))) / zs / q + .5f) * q, ry = floorf((t.y - r.top) / zs / q + .5f) * q; t.x = r.right - tp(rx) - tp(tw(i)); t.y = r.top + tp(ry); save(i, true, (int)rx, (int)ry); if (paneOf == i) pane_free(); draw(i); return 0; }
    int k = over(b); if (k >= 0) { Hit h = t.hits[k]; act(i, h); } else if (i == WG_ADD) stop_typing(); return 0; }
  case WM_CAPTURECHANGED: if (grabbed == i && (HWND)b != w) grabbed = -1; return 0;
  case WM_RBUTTONUP: if (i != BAR) menu(i); return 0;
  case WM_KILLFOCUS: if (i == WG_ADD) stop_typing(); return 0;
  case WM_TIMER: if (a == 2) { typed.blink = !typed.blink; draw(i); } return 0;
  case WM_CHAR: {
    if (i != WG_ADD || !typed.typing) return 0;
    wchar_t c[2] = {(wchar_t)a, 0}; int n = (int)wcslen(typed.t); if (a == 13) { send(); return 0; } 
    if (a == 27) { if (*typed.t) { *typed.t = 0; typed.at = 0; draw(i); } else if (where == FRONT) { KillTimer(liveHost, 21); go_back(true); } else { stop_typing(); if (came && IsWindow(came)) SetForegroundWindow(came); } return 0; } // Esc empties the box, then leaves it
   
    if (a == 1) typed.all = n > 0; else if (a == 8) cut(typed.at - 1, typed.at); else if (a == 127) { int k = typed.at; while (k && typed.t[k - 1] == ' ') k--; while (k && typed.t[k - 1] != ' ') k--; cut(k, typed.at); }
    else if (a == 22) { if (OpenClipboard(w)) { HANDLE h = GetClipboardData(CF_UNICODETEXT); const wchar_t *s = h ? (const wchar_t *)GlobalLock(h) : nullptr; if (s) { put_in(s); GlobalUnlock(h); } CloseClipboard(); } } else if (a >= 32) put_in(c); else return 0;
    *typed.said = 0; typed.blink = true; draw(i); return 0; }
  case WM_KEYDOWN: {
    if (i != WG_ADD || !typed.typing) return 0;
    int n = (int)wcslen(typed.t), k = typed.at; bool word = GetKeyState(VK_CONTROL) < 0; if (a == VK_LEFT && k) { do k--; while (word && k && typed.t[k - 1] != ' '); } else if (a == VK_RIGHT && k < n) { do k++; while (word && k < n && typed.t[k - 1] != ' '); } else if (a == VK_HOME) k = 0; else if (a == VK_END) k = n; else if (a == VK_DELETE) { if (k < n || typed.all) { cut(k, k + 1); draw(i); } return 0; } else return 0;
    typed.all = false; typed.at = k; typed.blink = true; draw(i); return 0; }
  case WM_SETTINGCHANGE: if (a != SPI_SETDESKWALLPAPER && a != SPI_SETWORKAREA) return 0; // fall through
  case WM_DISPLAYCHANGE: if (w == first()) SetTimer(w, 4, 1500, [](HWND h, UINT, UINT_PTR id, DWORD) { KillTimer(h, id); if (where == OFF) return; pane_free(); wall_load(); tint = wall_look(); measure(); for (int k = 0; k < WG_COUNT; k++) if (T[k].w) settle(k); draw_all(); }); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
