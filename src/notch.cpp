// The notch: black, and grown out of the upper edge of the screen. It shows the time, or what is going on: a song, focus time,
// something copied, another volume. Point at it and it opens. Over a maximised window it is only a thin line, so tabs stay free.
#include "notch.h"
#include "draw.h"
#include "engine.h"
#include "gogo_art.h"
#include "media.h"
#include "plan.h"
#include "remind.h"
#include <dwmapi.h>
#include <initializer_list>

enum { T_CLOCK = 1, T_MOVE, T_OPEN, T_CLOSE, T_LIVE, T_LOOK, T_NEWS, T_SCREEN, T_SPEAKER };
enum { M_SONG = WM_APP + 1, M_VOLUME };
enum Tab { HOME, MUSIC, COPIED };
enum Act { NONE, GO, BEFORE, PLAY, AFTER, FOCUS, GLASS, PLANS, COPY, CLEAR, VOLUME, MUTE };
enum News { QUIET, N_VOLUME, N_COPY, N_POWER, N_FOCUS, N_SONG };
static const float W1 = 468, H1 = 200, SIDE = 16, FOOT = 18;  // the open size, and the room around it for its shadow
static const Hue INK = 0xffffffff, SUB = 0xb3ffffff, FILL = 0x24ffffff, LINE = 0x47ffffff, GREEN = 0xff34d467, RED = 0xffff5d55, BLUE = 0xff4db1ff, VIOLET = 0xff8d8bff;

static struct Spring { float x, v, to; bool step(float t) { for (; t > 0; t -= .004f) { v += (300 * (to - x) - 27 * v) * .004f; x += v * .004f; } if (fabsf(to - x) < .2f && fabsf(v) < 4) { x = to; v = 0; return false; } return true; } } w_, h_;
static bool open_, track, moving, thin, inMenu; static DWORD moved; static float mx = -9999, my; static int tab, news; static ULONGLONG drankAt, copiedAt; static int copiedRow = -1;
static Song song; static int vol = -1; static bool mute, mains;
struct Spot { float x, y, w, h; int act, arg; }; static Spot spots[24]; static int spotN; static int hotAct, hotArg;

static DWORD option(const wchar_t *n, DWORD usual) { DWORD v = usual, s = 4; RegGetValueW(HKEY_CURRENT_USER, ROOT, n, RRF_RT_REG_DWORD, 0, &v, &s); return v; }
static void choose(const wchar_t *n, DWORD v) { RegSetKeyValueW(HKEY_CURRENT_USER, ROOT, n, REG_DWORD, &v, 4); }
bool notch_wanted() { return !option(L"IslandGlass", 0); }

// ---- What was copied. Only text, only in memory, and only while the notch is open.
enum { KEEP = 4, LONGEST = 32768 };
static wchar_t *copies[KEEP]; static bool own;
static void forget(int i) { if (copies[i]) { SecureZeroMemory(copies[i], wcslen(copies[i]) * 2); free(copies[i]); copies[i] = nullptr; } }
static bool secret() { // password managers mark what nobody should keep
  static UINT a = RegisterClipboardFormatW(L"ExcludeClipboardContentFromMonitorProcessing"), b = RegisterClipboardFormatW(L"CanIncludeInClipboardHistory"), c = RegisterClipboardFormatW(L"Clipboard Viewer Ignore");
  if (IsClipboardFormatAvailable(a) || IsClipboardFormatAvailable(c)) return true;
  bool no = false; if (IsClipboardFormatAvailable(b)) { no = true; if (HANDLE h = GetClipboardData(b)) if (const DWORD *v = (const DWORD *)GlobalLock(h)) { no = GlobalSize(h) >= 4 && !*v; GlobalUnlock(h); } }
  return no;
}
static bool took() {
  if (own) { own = false; return false; }
  bool got = false; for (int n = 0; n < 5 && !(got = OpenClipboard(islandW)); n++) Sleep(10); if (!got) return false;
  got = false; if (!secret()) if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) if (const wchar_t *s = (const wchar_t *)GlobalLock(h)) {
    size_t n = wcsnlen(s, GlobalSize(h) / 2), k = 0; while (k < n && iswspace(s[k])) k++;
    if (k < n && n < LONGEST) if (wchar_t *c = (wchar_t *)malloc((n + 1) * 2)) { memcpy(c, s, n * 2); c[n] = 0; int i = 0; while (i < KEEP - 1 && copies[i] && wcscmp(copies[i], c)) i++; forget(i); for (; i; i--) copies[i] = copies[i - 1]; copies[0] = c; got = true; }
    GlobalUnlock(h); }
  CloseClipboard(); return got;
}
static bool give(int i) {
  if (!copies[i] || !OpenClipboard(islandW)) return false;
  size_t n = (wcslen(copies[i]) + 1) * 2; HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, n); bool ok = false; if (g) { memcpy(GlobalLock(g), copies[i], n); GlobalUnlock(g); EmptyClipboard(); ok = own = SetClipboardData(CF_UNICODETEXT, g) != 0; if (!ok) GlobalFree(g); }
  CloseClipboard(); return ok;
}

// ---- Its shape. u counts from the middle, v from the upper edge. Below 0 is inside.
static float edge(float u, float v, float w, float h, float r, float ear) {
  u = fabsf(u); float x = u - w / 2 + r, y = v - h + r, d = x > 0 && y > 0 ? sqrtf(x * x + y * y) - r : max(u - w / 2, v - h);
  if (ear > 0 && u > w / 2 - 1 && u < w / 2 + ear && v < ear) { float a = w / 2 + ear - u, b = ear - v; d = min(d, ear - sqrtf(a * a + b * b)); } // where it flows into the edge of the screen
  return d;
}
static void cut(Canvas &c, float w, float h, float r, float ear, float shadow) {
  const float mid = c.w / 2.f;
  for (int j = 0; j < c.h; j++) for (int i = 0; i < c.w; i++) {
    float u = (i + .5f - mid) / sc, v = (j + .5f) / sc; if (fabsf(u) < w / 2 - r && v < h - r) continue;
    float d = edge(u, v, w, h, r, ear), a = max(0.f, min(1.f, .5f - d * sc)); DWORD &p = c.bits[j * c.w + i];
    if (a >= 1 && d < -1.6f / sc) continue;
    float rim = max(0.f, 1 - fabsf(d * sc + 1)) * .13f, q = max(0.f, min(1.f, 1 - edge(u, v, w, h, r, 0) / SIDE)), s = shadow * q * q; DWORD o = 0; // a faint line, so that it can also be seen on black
    for (int k = 0; k < 24; k += 8) { float z = (p >> k & 255); z += (255 - z) * rim; o |= (DWORD)(z * a + .5f) << k; }
    p = o | (DWORD)(255 * (a + (1 - a) * s) + .5f) << 24;
  }
}
static void cover(Ink &k, float x, float y, float size, float r, float a) {
  int n = px(size), l = (int)(x * k.s + k.x + .5f), t = (int)(y * k.s + k.y + .5f), m = song.side; if (!song.cover || !m || n < 1) return;
  for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
    int X = l + i, Y = t + j; if (X < 0 || Y < 0 || X >= k.w || Y >= k.h) continue;
    float qx = fabsf(i + .5f - n / 2.f) - n / 2.f + r * k.s, qy = fabsf(j + .5f - n / 2.f) - n / 2.f + r * k.s, d = qx > 0 && qy > 0 ? sqrtf(qx * qx + qy * qy) - r * k.s : -1, z = max(0.f, min(1.f, .5f - d)) * a; if (z <= 0) continue;
    int x0 = i * m / n, x1 = max(x0 + 1, (i + 1) * m / n), y0 = j * m / n, y1 = max(y0 + 1, (j + 1) * m / n), c[3] = {}, all = (x1 - x0) * (y1 - y0);
    for (int f = y0; f < y1; f++) for (int e = x0; e < x1; e++) for (int b = 0; b < 3; b++) c[b] += song.cover[f * m + e] >> 8 * b & 255;
    DWORD &p = k.b[Y * k.w + X], o = p & 0xff000000; for (int b = 0; b < 3; b++) o |= (DWORD)((float)c[b] / all * z + (p >> 8 * b & 255) * (1 - z) + .5f) << 8 * b;
    p = o; }
}

// ---- What is in it
static bool spot(float x, float y, float w, float h, int act, int arg = 0) {
  if (spotN < 24) spots[spotN++] = {x, y, w, h, act, arg};
  return open_ && mx >= x && mx < x + w && my >= y && my < y + h;
}
static void span(int s, wchar_t *o) { if (s >= 3600) swprintf(o, 16, L"%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else swprintf(o, 16, L"%d:%02d", s / 60, s % 60); }
static void bars(Ink &k, float x, float mid, float tall, Hue c) {
  DWORD t = GetTickCount(); for (int i = 0; i < 4; i++) { float h = song.playing ? tall * (.35f + .65f * fabsf(sinf(t * .0042f * (1 + i * .23f) + i * 1.7f))) : tall * .25f; box(k, x + i * 4.6f, mid - h / 2, 2.8f, h, 1.4f, c); }
}
static const wchar_t *speaker() { return mute || !vol ? IC_SPEAKER_X : IC_SPEAKER_HIGH; }
static const wchar_t *battery(wchar_t *t, Hue &c) { // empty text: there is none
  SYSTEM_POWER_STATUS p = {}; GetSystemPowerStatus(&p); *t = 0; if (p.BatteryLifePercent <= 100 && !(p.BatteryFlag & 128)) swprintf(t, 24, L"%d%%", p.BatteryLifePercent);
  c = p.ACLineStatus == 1 ? GREEN : p.BatteryLifePercent <= 20 ? RED : INK; return p.ACLineStatus == 1 ? IC_BATTERY_CHARGING : IC_BATTERY_HIGH;
}
static void clock(wchar_t *t) { SYSTEMTIME n; GetLocalTime(&n); GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &n, 0, t, 40); }
static float rest_width() { return focus_left() || (song.any && song.playing) ? 236 : 184; }

static void small_(Ink &k, float w, float a) {
  const float l = -w / 2 + 15, r = w / 2 - 15, mid = 16, base = 21; wchar_t t[200], b[24]; Hue c;
  auto right = [&](const wchar_t *s, Face f, float size, Hue h) { return say(k, s, f, size, al(h, a), r - 120, base, 120, RIGHT); };
  if (news == N_VOLUME) {
    swprintf(t, 40, L"%d", vol); right(t, SEMI, 13.5f, SUB); icon(k, speaker(), 17, al(INK, a), l + 8, mid); float x = l + 28, full = w - 30 - 28 - 34;
    box(k, x, mid - 3, full, 6, 3, al(LINE, a)); if (vol > 0 && !mute) box(k, x, mid - 3, max(6.f, full * vol / 100), 6, 3, al(INK, a)); return; }
  if (news == N_COPY || news == N_FOCUS) { bool f = news == N_FOCUS; icon(k, f ? IC_TROPHY : IC_COPY, 16, al(f ? 0xffffc23a : BLUE, a), l + 8, mid); say(k, f ? L"Focus done" : L"Copied", SEMI, 14, al(INK, a), l + 25, base); icon(k, IB_CHECK, 14, al(GREEN, a), r - 7, mid); return; }
  if (news == N_POWER) { const wchar_t *i = battery(b, c); icon(k, i, 19, al(c, a), l + 9, mid); say(k, mains ? L"Charging" : L"On battery", SEMI, 14, al(INK, a), l + 27, base); right(b, SEMI, 14, c); return; }
  if (news == N_SONG) {
    float x = l; if (song.cover) { cover(k, l - 4, 5, 22, 6, a); x += 26; } else { icon(k, IC_MUSIC_NOTES, 16, al(VIOLET, a), l + 8, mid); x += 24; }
    swprintf(t, 200, *song.artist ? L"%ls  \u2013  %ls" : L"%ls", song.title, song.artist); say(k, t, SEMI, 13.5f, al(INK, a), x, base, r - 26 - x); bars(k, r - 17, mid, 14, al(song.tone ? song.tone : VIOLET, a)); return; }
  if (int f = focus_left()) { span(f, t); icon(k, IC_TIMER, 17, al(VIOLET, a), l + 8, mid); say(k, t, SEMI, 14, al(VIOLET, a), l + 23, base); clock(t); right(t, SEMI, 14, INK); return; }
  clock(t);
  if (song.any && song.playing) { if (song.cover) cover(k, l - 4, 5, 22, 6, a); else icon(k, IC_MUSIC_NOTES, 16, al(VIOLET, a), l + 7, mid); say(k, t, SEMI, 14, al(INK, a), -60, base, 120, MIDDLE); bars(k, r - 17, mid, 14, al(song.tone ? song.tone : VIOLET, a)); return; }
  const wchar_t *i = battery(b, c); if (!*b) { say(k, t, SEMI, 14, al(INK, a), -60, base, 120, MIDDLE); return; }
  say(k, t, SEMI, 14, al(INK, a), l, base); float n = right(b, SEMI, 13.5f, SUB); icon(k, i, 17, al(c, a), r - n - 13, mid);
}
static float pill(Ink &k, float x, float y, const wchar_t *i, const wchar_t *s, int act, float a, Hue top = FILL, Hue bottom = 0) {
  float w = wide(k, s, SEMI, 14) + 46; bool o = spot(x, y, w, 36, act); if (bottom) { if (o) top = mix(top, INK, .14f), bottom = mix(bottom, INK, .14f); } else if (o) top = LINE;
  box(k, x, y, w, 36, 18, al(top, a), bottom ? al(bottom, a) : 0); icon(k, i, 17, al(INK, a), x + 21, y + 18); say(k, s, SEMI, 14, al(INK, a), x + 34, y + 23); return w;
}
static void home(Ink &k, float l, float r, float a) {
  wchar_t t[120], c[40]; SYSTEMTIME n; GetLocalTime(&n); clock(t); say(k, t, BIG, 38, al(INK, a), l - 1, 82); GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &n, L"dddd, d MMMM", t, 80, 0); say(k, t, TEXT, 14, al(SUB, a), l, 104);
  static Occ o[60]; int day = today(), now = minute_now(), m = min(60, plan_day(day, o, 60)), at = -1; for (int i = 0; i < m && at < 0; i++) if (o[i].time >= now && !o[i].done) at = i; // the next plan of today
  float y = 112; if (spot(l - 8, y, 300, 28, PLANS)) box(k, l - 8, y, 300, 28, 10, al(FILL, a));
  icon(k, at < 0 ? IC_MOON_STARS : IC_CLOCK_COUNTDOWN, 16, al(at < 0 ? VIOLET : 0xffffa94a, a), l + 7, y + 14);
  if (at < 0) say(k, L"Nothing more planned today", TEXT, 14, al(SUB, a), l + 22, y + 19, 262);
  else { remind_clock(o[at].time, c, 40); float x = l + 22 + say(k, c, TEXT, 14, al(SUB, a), l + 22, y + 19) + 8; say(k, str_at(o[at].it, L"title"), SEMI, 14, al(INK, a), x, y + 19, l + 288 - x); }
  float x = l; int f = focus_left(); if (f) { span(f, c); swprintf(t, 60, L"Stop  %ls", c); } else wcscpy(t, L"Focus 25 min"); x += pill(k, x, 150, f ? IC_STOP : IC_TIMER, t, FOCUS, a, 0xff7573ff, 0xff9b63f5) + 8;
  int g = water_count(day); swprintf(t, 60, g ? L"Water  %d" : L"Drink water", g); x += pill(k, x, 150, IC_DROP, t, GLASS, a) + 8; pill(k, x, 150, IC_CALENDAR_CHECK, L"Planner", PLANS, a);
  if (a > .6f) { DWORD z = GetTickCount(); int p = GetTickCount64() - drankAt < 2200 ? HAPPY : f ? SIT : n.wHour >= 23 || n.wHour < 6 ? NAP : z % 4200 < 160 ? BLINK : SIT, cell = max(1, (int)(76 * k.s / ART_W)); // he sits on the buttons' line
    gogo_paint(k.b, k.w, k.h, (int)((r - 42) * k.s + k.x) - ART_W / 2 * cell, (int)(140 * k.s) - ART_H * cell, cell, gogo_frame(p, z), false, 355, true); }
}
static void music(Ink &k, float l, float r, float a) {
  Hue tone = song.tone ? song.tone : VIOLET; float x = l + 98; wchar_t t[16];
  if (song.any && song.cover) cover(k, l, 48, 82, 14, a); else { box(k, l, 48, 82, 82, 14, al(FILL, a)); icon(k, IC_MUSIC_NOTES, 34, al(SUB, a), l + 41, 89); }
  say(k, song.any ? song.title : L"Nothing is playing", SEMI, 17, al(INK, a), x, 68, r - x); say(k, song.any ? song.artist : L"Start a song and it shows here", TEXT, 14, al(SUB, a), x, 89, r - x);
  if (song.any && song.length) { int at = media_at(song); box(k, x, 104, r - x, 4, 2, al(LINE, a)); box(k, x, 104, max(4.f, (r - x) * at / song.length), 4, 2, al(tone, a)); span(at, t); say(k, t, TEXT, 12, al(SUB, a), x, 125); span(song.length, t); say(k, t, TEXT, 12, al(SUB, a), r - 60, 125, 60, RIGHT); }
  static const wchar_t *I[] = {IC_SKIP_BACK, IC_PLAY, IC_SKIP_FORWARD}; for (int i = 0; i < 3; i++) { float b = l + i * 54; bool o = spot(b, 150, 46, 36, BEFORE + i); box(k, b, 150, 46, 36, 18, al(o ? LINE : FILL, a)); icon(k, i == 1 && song.playing ? IC_PAUSE : I[i], 18, al(INK, a), b + 23, 168); }
  if (vol >= 0) { float b = l + 178; bool o = spot(b, 150, 34, 36, MUTE); icon(k, speaker(), 18, al(o ? INK : SUB, a), b + 17, 168); b += 40; spot(b - 4, 154, r - b + 8, 28, VOLUME); box(k, b, 165, r - b, 6, 3, al(LINE, a)); if (vol > 0 && !mute) box(k, b, 165, max(6.f, (r - b) * vol / 100), 6, 3, al(INK, a)); }
}
static void copied(Ink &k, float l, float r, float a) {
  if (!copies[0]) { icon(k, IC_CLIPBOARD_TEXT, 30, al(SUB, a), 0, 82); say(k, L"Text you copy shows here", SEMI, 15, al(INK, a), l, 120, r - l, MIDDLE); say(k, L"The last four, until you close the notch. Nothing is saved.", TEXT, 13, al(SUB, a), l, 142, r - l, MIDDLE); return; }
  for (int i = 0; i < KEEP && copies[i]; i++) {
    float y = 46 + i * 36; bool o = spot(l - 6, y, r - l + 12, 33, COPY, i), done = copiedRow == i && GetTickCount64() - copiedAt < 1600; box(k, l - 6, y, r - l + 12, 33, 11, al(o ? LINE : FILL, a));
    wchar_t s[90]; int n = 0; const wchar_t *p = copies[i]; while (iswspace(*p)) p++; for (; *p && n < 89; p++) if (!iswspace(*p)) s[n++] = *p; else if (s[n - 1] != ' ') s[n++] = ' ';
    s[n] = 0; say(k, s, TEXT, 13.5f, al(INK, a), l + 6, y + 21.5f, r - l - 40); if (o || done) icon(k, done ? IB_CHECK : IC_COPY, 15, al(done ? GREEN : INK, a), r - 10, y + 16.5f); }
}
static void large(Ink &k, float a) {
  const float l = -W1 / 2 + 24, r = W1 / 2 - 24; static const wchar_t *I[] = {IC_SQUARES_FOUR, IC_MUSIC_NOTES, IC_CLIPBOARD_TEXT}; wchar_t t[40]; Hue c;
  for (int i = 0; i < 3; i++) { float x = l - 6 + i * 42; bool o = spot(x, 9, 38, 28, GO, i); if (i == tab || o) box(k, x, 9, 38, 28, 14, al(i == tab ? LINE : FILL, a)); icon(k, I[i], 17, al(i == tab ? INK : SUB, a), x + 19, 23); }
  if (tab == COPIED && copies[0]) { bool o = spot(r - 48, 9, 54, 28, CLEAR); say(k, L"Clear", SEMI, 13.5f, al(o ? INK : SUB, a), r - 60, 28, 60, RIGHT); }
  else {
    const wchar_t *i = battery(t, c); float x = r; if (*t) { x -= say(k, t, SEMI, 13.5f, al(INK, a), r - 60, 28, 60, RIGHT) + 14; icon(k, i, 18, al(c, a), x, 23); x -= 20; }
    MEMORYSTATUSEX m = {}; m.dwLength = sizeof m; GlobalMemoryStatusEx(&m); swprintf(t, 24, L"%lu%%", m.dwMemoryLoad); x -= say(k, t, SEMI, 13.5f, al(SUB, a), x - 60, 28, 60, RIGHT) + 14; icon(k, IC_MEMORY, 17, al(SUB, a), x, 23); }
  if (tab == HOME) home(k, l, r, a); else if (tab == MUSIC) music(k, l, r, a); else copied(k, l, r, a);
}
static POINT at() { // the middle of the upper edge, or just below a taskbar that is up there
  MONITORINFO m = {}; m.cbSize = sizeof m; POINT o = {0, 0}; GetMonitorInfoW(MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY), &m); return {(m.rcMonitor.left + m.rcMonitor.right) / 2, m.rcWork.top};
}
void notch_draw() {
  if (!islandW || hidden) return;
  float w = max(20.f, w_.x), h = max(3.f, h_.x), e = max(0.f, min(1.f, (h - 60) / (H1 - 60))), s = max(0.f, min(1.f, (h - 20) / 12)) * max(0.f, 1 - (h - 32) / 40);
  Canvas c(px(w + 2 * SIDE), max(1, px(h + (h > 40 ? FOOT : 1)))); if (!c.bits) return;
  for (int i = 0; i < c.w * c.h; i++) c.bits[i] = 0xff000000;
  {
    Brush_ b(c, sc, c.w / 2.f, 0); Ink k = {c.bits, c.w, c.h, sc, c.w / 2.f, 0, &b.g}; spotN = 0;
    if (s > .02f) small_(k, w, s);
    if (e > .35f) large(k, min(1.f, (e - .35f) / .5f));
    if (h < 12) if (int f = focus_left()) box(k, -w / 2, 0, w * (1 - (float)f / max(1, focus_length())), h, 0, 0xff7573ff, 0xff9b63f5); // the line fills up during focus time
  }
  cut(c, w, h, h < 12 ? h / 2 : min(12 + 16 * e, h / 2), h < 12 ? 0 : 7 + 6 * e, .4f * e);
  POINT p = at(); push(islandW, p.x - c.w / 2, p.y, c);
}

// ---- What it does
static void aim() { // the size it should have now, and the way there
  float w = rest_width(), h = 32; if (open_) { w = W1; h = H1; } else if (news) w = news == N_SONG ? 330 : news == N_VOLUME ? 250 : 196; else if (thin) { w = 120; h = 5; }
  BOOL still = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &still, 0);
  w_.to = w; h_.to = h; if (!still) { w_.x = w; h_.x = h; w_.v = h_.v = 0; } // Windows' own switch for less movement
  if ((w_.x != w || h_.x != h) && !moving) { moving = true; moved = GetTickCount(); SetTimer(islandW, T_MOVE, 10, 0); }
  if (open_ || (song.playing && (news || !thin))) SetTimer(islandW, T_LIVE, open_ ? 160 : 200, 0); else KillTimer(islandW, T_LIVE);
}
static void say_news(int n, int ms) { if (open_ || hidden) { notch_draw(); return; } news = n; SetTimer(islandW, T_NEWS, ms, 0); aim(); notch_draw(); }
static void open_it() { KillTimer(islandW, T_OPEN); if (open_ || inMenu) return; open_ = true; SetWindowPos(islandW, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); news = QUIET; KillTimer(islandW, T_NEWS); tab = song.playing ? MUSIC : HOME; bool m; vol = volume(m); mute = m; aim(); notch_draw(); }
static void close_it() { open_ = false; mx = -9999; aim(); notch_draw(); }
static bool covered() { HWND f = GetForegroundWindow(); return f && IsZoomed(f) && !IsIconic(f) && MonitorFromWindow(f, MONITOR_DEFAULTTONEAREST) == MonitorFromWindow(islandW, MONITOR_DEFAULTTOPRIMARY); }
static void look_around() { if (inMenu) return; bool t = option(L"NotchSlim", 1) && covered(); if (t != thin) { thin = t; aim(); notch_draw(); } }
static void next() { SYSTEMTIME t; GetLocalTime(&t); SetTimer(islandW, T_CLOCK, (60 - t.wSecond) * 1000 + 50, 0); }
void notch_flash() { say_news(N_FOCUS, 6000); }
static void press(int act, int arg) {
  wchar_t me[MAX_PATH];
  switch (act) {
  case GO: tab = arg; break;
  case BEFORE: case PLAY: case AFTER: media_do(act - PLAY); break;
  case FOCUS: focus_toggle(); break;
  case GLASS: if (water_add(water_glass())) drankAt = GetTickCount64(); break;
  case PLANS: if (GetModuleFileNameW(0, me, MAX_PATH)) ShellExecuteW(0, 0, me, L"/planner 0", 0, SW_SHOWNORMAL); close_it(); break;
  case COPY: if (give(arg)) { copiedRow = arg; copiedAt = GetTickCount64(); } break;
  case CLEAR: for (int i = 0; i < KEEP; i++) forget(i); break;
  case MUTE: volume_mute(); vol = volume(mute); break;
  case VOLUME: for (int i = 0; i < spotN; i++) if (spots[i].act == VOLUME) { vol = max(0, min(100, (int)((mx - spots[i].x - 4) / (spots[i].w - 8) * 100 + .5f))); mute = false; volume_set(vol); } break;
  }
  notch_draw();
}
static Spot *under() { for (int i = spotN - 1; i >= 0; i--) { Spot &s = spots[i]; if (mx >= s.x && mx < s.x + s.w && my >= s.y && my < s.y + s.h) return &s; } return nullptr; }
static void where(HWND w, LPARAM b) { RECT r; GetClientRect(w, &r); mx = ((short)LOWORD(b) - r.right / 2.f) / sc; my = (short)HIWORD(b) / sc; }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
  case WM_MOUSEMOVE: {
    if (!track) { TRACKMOUSEEVENT e = {sizeof e, TME_LEAVE, w, 0}; track = TrackMouseEvent(&e) != 0; }
    where(w, b); KillTimer(w, T_CLOSE); if (!open_) { SetTimer(w, T_OPEN, 140, 0); return 0; } // passing by does not open it
    if (GetCapture() == w) { press(VOLUME, 0); return 0; }
    Spot *s = under(); int c = s ? s->act : NONE, d = s ? s->arg : 0; if (c != hotAct || d != hotArg) { hotAct = c; hotArg = d; notch_draw(); } return 0; }
  case WM_MOUSELEAVE: track = false; KillTimer(w, T_OPEN); if (open_ && !inMenu) SetTimer(w, T_CLOSE, 320, 0); return 0;
  case WM_LBUTTONDOWN: if (open_) { where(w, b); Spot *s = under(); if (s && s->act == VOLUME) { SetCapture(w); press(VOLUME, 0); } } return 0;
  case WM_LBUTTONUP: { if (GetCapture() == w) { ReleaseCapture(); return 0; } if (!open_) { open_it(); return 0; } where(w, b); if (Spot *s = under()) press(s->act, s->arg); return 0; }
  case WM_RBUTTONUP: island_menu(w); return 0;
  case WM_MOUSEWHEEL: { static ULONGLONG last; bool q; int v = volume(q); if (v >= 0) { if (GetTickCount64() - last < 900) v = vol; last = GetTickCount64(); // while turning it goes on from what it shows
     vol = max(0, min(100, v + (short)HIWORD(a) * 2 / WHEEL_DELTA)); mute = false; volume_set(vol); say_news(N_VOLUME, 1400); } return 0; }
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_CLIPBOARDUPDATE: if (took()) say_news(N_COPY, 1500); return 0;
  case M_SONG: { bool o = media_take(song); if (o && song.playing) say_news(N_SONG, 3500); else { aim(); notch_draw(); } return 0; }
  case M_VOLUME: if ((int)a != vol || (b != 0) != mute) { vol = (int)a; mute = b != 0; say_news(N_VOLUME, 1400); } return 0;
  case WM_TIMER:
    switch (a) {
    case T_MOVE: { DWORD t = GetTickCount(), d = min<DWORD>(t - moved, 40); if (!d) return 0; moved = t; bool x = w_.step(d / 1000.f), y = h_.step(d / 1000.f); if (!x && !y) { moving = false; KillTimer(w, T_MOVE); } notch_draw(); return 0; }
    case T_OPEN: open_it(); return 0;
    case T_CLOSE: { KillTimer(w, T_CLOSE); POINT p; RECT r; GetCursorPos(&p); GetWindowRect(w, &r); if (!PtInRect(&r, p) && GetCapture() != w) close_it(); return 0; }
    case T_LIVE: notch_draw(); return 0;
    case T_LOOK: look_around(); return 0;
    case T_NEWS: KillTimer(w, T_NEWS); news = QUIET; aim(); notch_draw(); return 0;
    case T_SCREEN: KillTimer(w, T_SCREEN); notch_draw(); return 0;
    case T_SPEAKER: KillTimer(w, T_SPEAKER); volume_again(); vol = volume(mute); return 0;
    case T_CLOCK: volume_again(); vol = volume(mute); aim(); notch_draw(); next(); return 0; }
    break;
  case WM_DEVICECHANGE: SetTimer(w, T_SPEAKER, 1200, 0); break;
  case WM_SETTINGCHANGE: case WM_DISPLAYCHANGE: SetTimer(w, T_SCREEN, 800, 0); break;
  case WM_TIMECHANGE: notch_draw(); next(); return 0;
  case WM_POWERBROADCAST: { SYSTEM_POWER_STATUS p = {}; GetSystemPowerStatus(&p); bool on = p.ACLineStatus == 1; if (on != mains) { mains = on; if (!(p.BatteryFlag & 128)) say_news(N_POWER, 2500); } else notch_draw(); next(); return TRUE; }
  }
  return DefWindowProcW(w, m, a, b);
}
void notch_open() {
  open_ = track = moving = thin = inMenu = own = false; news = QUIET; tab = HOME; mx = -9999; copiedRow = -1; hotAct = NONE; SYSTEM_POWER_STATUS p = {}; GetSystemPowerStatus(&p); mains = p.ACLineStatus == 1;
  islandW = layer(L"ShubhSetupNotch", proc, L"Notch"); if (!islandW) return;
  thin = option(L"NotchSlim", 1) && covered(); w_ = {80, 0, 0}; h_ = {3, 0, 0};  // it grows out of the edge
  aim(); notch_draw(); if (!hidden) ShowWindow(islandW, SW_SHOWNOACTIVATE); SetTimer(islandW, T_LOOK, 1000, 0); next();
  AddClipboardFormatListener(islandW); media_start(islandW, M_SONG, M_VOLUME, px(82)); vol = volume(mute); // last, because a sound driver may take its time
}
void notch_close() {
  RemoveClipboardFormatListener(islandW); media_stop(); HWND w = islandW; islandW = 0; DestroyWindow(w);
  for (int i = 0; i < KEEP; i++) forget(i); free(song.cover); song = Song();
}
static void CALLBACK menu(HWND w, UINT, UINT_PTR id, DWORD) {
  KillTimer(w, id); if (inMenu) return;
  bool notch = notch_wanted(); HMENU m = CreatePopupMenu(); POINT p; RECT box; GetCursorPos(&p); GetWindowRect(w, &box); p.y = box.bottom; // below it, so that neither covers the other
  AppendMenuW(m, notch ? MF_CHECKED : 0, 1, L"Black notch"); AppendMenuW(m, notch ? 0 : MF_CHECKED, 2, L"Glass pill"); AppendMenuW(m, MF_SEPARATOR, 0, 0);
  if (notch) AppendMenuW(m, option(L"NotchSlim", 1) ? MF_CHECKED : 0, 3, L"Only a line over maximised windows"); AppendMenuW(m, 0, 4, L"Close");
  inMenu = true; int c = 0;
  auto you = [] { bool o = false; for (int k : {VK_LBUTTON, VK_RBUTTON, VK_ESCAPE}) o |= (GetAsyncKeyState(k) & 0x8001) != 0; return o; };
  for (int n = 0; n < 4 && !c; n++) { you(); c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_CENTERALIGN, p.x, p.y, 0, w, 0); if (you() || GetForegroundWindow() == w) break; SetForegroundWindow(w); Sleep(30); } // not you, but another window that came to the front shut it: once more
  DestroyMenu(m); inMenu = false;
  if (c == 3) choose(L"NotchSlim", !option(L"NotchSlim", 1));
  if (c == 4) { island_toggle(); closed(); }
  if ((c == 1 && !notch) || (c == 2 && notch)) { island_toggle(); choose(L"IslandGlass", c == 2); DwmFlush(); DwmFlush(); Sleep(60); island_toggle(); return; } // the glass must not see what was there before
  if (islandW == w && notch) { look_around(); if (open_) SetTimer(w, T_CLOSE, 600, 0); }
}
void island_menu(HWND w) { SetForegroundWindow(w); SetTimer(w, 90, 40, menu); } // a moment later: coming to the front would close the menu again
