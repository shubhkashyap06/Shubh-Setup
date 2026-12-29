#include "engine.h"
#include "remind.h"
#include "plan.h"
#include "sync.h"
#include <initguid.h>
#include <taskschd.h>
#include <powrprof.h>
#include <shellapi.h>
#define KEY ROOT L"\\Reminders"

static int number(const wchar_t *name, int none) { DWORD v, n = 4; return RegGetValueW(HKEY_CURRENT_USER, KEY, name, RRF_RT_REG_DWORD, 0, &v, &n) ? none : (int)v; }
static void number_set(const wchar_t *name, int v) { RegSetKeyValueW(HKEY_CURRENT_USER, KEY, name, REG_DWORD, &v, 4); }

// ---- Task Scheduler
struct Str { BSTR s; Str(const wchar_t *t) : s(SysAllocString(t)) {} ~Str() { SysFreeString(s); } operator BSTR() const { return s; } };
template <class T> struct Ptr { T *p = nullptr; ~Ptr() { if (p) p->Release(); } T **operator&() { return &p; } T *operator->() const { return p; } operator T *() const { return p; } };
static HRESULT root(Ptr<ITaskService> &s, Ptr<ITaskFolder> &f) {
  VARIANT v; VariantInit(&v); HRESULT h = CoCreateInstance(CLSID_TaskScheduler, 0, CLSCTX_INPROC_SERVER, IID_ITaskService, (void **)&s);
  if (SUCCEEDED(h)) h = s->Connect(v, v, v, v);
  return SUCCEEDED(h) ? s->GetFolder(Str(L"\\"), &f) : h;
}
static void task_name(int id, wchar_t *n) {
  int b = id % LATER; if (b >= ALARM) swprintf(n, 48, L"Shubh Setup alarm %d", b - ALARM + 1); else wcscpy(n, b == WATER ? L"Shubh Setup water" : b == PLANNED ? L"Shubh Setup plan" : L"Shubh Setup break");
  if (id >= LATER) wcscat(n, L" later");
}
static void drop_task(int id) { wchar_t n[48]; Ptr<ITaskService> s; Ptr<ITaskFolder> f; task_name(id, n); if (SUCCEEDED(root(s, f))) f->DeleteTask(Str(n), 0); }
static void escape(const wchar_t *in, wchar_t *out, int n) { // a user name may hold an &
  int k = 0; for (; *in && k < n - 8; in++) { const wchar_t *e = *in == '&' ? L"&amp;" : *in == '<' ? L"&lt;" : *in == '>' ? L"&gt;" : 0; if (e) { wcscpy(out + k, e); k += wcslen(e); } else out[k++] = *in; }
  out[k] = 0;
}
// at: the first time. every: repeat after that many minutes. when: O once, anything else daily (weekends are skipped when it rings).
// This is the text Windows itself writes when a task is exported.
static HRESULT put_task(int id, const SYSTEMTIME &at, int every, wchar_t when) {
  wchar_t me[MAX_PATH + 64], cmd[MAX_PATH * 2], name[48], t[40], rep[120] = L"", *x = (wchar_t *)malloc(6000 * sizeof(wchar_t));
  if (!x) return E_OUTOFMEMORY;
  if (!installed(me)) { free(x); return E_ACCESSDENIED; }
  escape(me, cmd, MAX_PATH * 2); swprintf(t, 40, L"%04d-%02d-%02dT%02d:%02d:%02d", at.wYear, at.wMonth, at.wDay, at.wHour, at.wMinute, at.wSecond);
  if (every) swprintf(rep, 120, L"<Repetition><Interval>PT%dM</Interval><StopAtDurationEnd>false</StopAtDurationEnd></Repetition>", every); // no duration: for ever
  bool daily = !every && when != 'O'; const wchar_t *kind = daily ? L"CalendarTrigger" : L"TimeTrigger";
  swprintf(x, 6000, L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">"
    L"<RegistrationInfo><Author>Shubh Kashyap</Author><Description>A reminder from Shubh Setup. Change it there with Ctrl+Alt+R.</Description></RegistrationInfo>"
    L"<Triggers><%ls>%ls<StartBoundary>%ls</StartBoundary><Enabled>true</Enabled>%ls</%ls></Triggers>"
    L"<Principals><Principal id=\"Author\"><LogonType>InteractiveToken</LogonType><RunLevel>LeastPrivilege</RunLevel></Principal></Principals>"
    L"<Settings><MultipleInstancesPolicy>Parallel</MultipleInstancesPolicy><DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries><StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>"
    L"<AllowHardTerminate>true</AllowHardTerminate><StartWhenAvailable>%ls</StartWhenAvailable><RunOnlyIfNetworkAvailable>false</RunOnlyIfNetworkAvailable><AllowStartOnDemand>true</AllowStartOnDemand>"
    L"<Enabled>true</Enabled><Hidden>false</Hidden><RunOnlyIfIdle>false</RunOnlyIfIdle><WakeToRun>false</WakeToRun><ExecutionTimeLimit>PT0S</ExecutionTimeLimit><Priority>5</Priority></Settings>"
    L"<Actions Context=\"Author\"><Exec><Command>%ls</Command><Arguments>/remind %d</Arguments></Exec></Actions></Task>",
    kind, rep, t, daily ? L"<ScheduleByDay><DaysInterval>1</DaysInterval></ScheduleByDay>" : L"", kind, every ? L"false" : L"true" /* an alarm still comes when the laptop was asleep */, cmd, id);
  Ptr<ITaskService> s; Ptr<ITaskFolder> f; Ptr<IRegisteredTask> r; HRESULT h = root(s, f); VARIANT v; VariantInit(&v); task_name(id, name);
  if (SUCCEEDED(h)) h = f->RegisterTask(Str(name), Str(x), TASK_CREATE_OR_UPDATE, v, v, TASK_LOGON_INTERACTIVE_TOKEN, v, &r);
  free(x); return h;
}

// ---- Water and breaks
static const wchar_t *what(int id) { return id == WATER ? L"Water" : L"Break"; }
int remind_every(int id) { return number(what(id), -1); }
static BOOL start_every(int id, int minutes, int first) { // first: seconds until the first one
  SYSTEMTIME t; GetLocalTime(&t); FILETIME f; SystemTimeToFileTime(&t, &f); ULARGE_INTEGER u; u.LowPart = f.dwLowDateTime; u.HighPart = f.dwHighDateTime;
  u.QuadPart += first * 10000000ULL; f.dwLowDateTime = u.LowPart; f.dwHighDateTime = u.HighPart; FileTimeToSystemTime(&f, &t); t.wSecond = 0;
  if (id == BREAK) { SystemTimeToFileTime(&t, &f); RegSetKeyValueW(HKEY_CURRENT_USER, KEY, L"BreakFrom", REG_BINARY, &f, 8); }
  return SUCCEEDED(put_task(id, t, minutes, 0));
}
BOOL remind_set(int id, int minutes) {
  if (!minutes) { drop_task(id); drop_task(id + LATER); } else if (!start_every(id, minutes, minutes * 60)) return FALSE; // not saved, not on
  number_set(what(id), minutes); return TRUE;
}
int remind_usual(void) {
  int bad = 0; if (remind_every(WATER) < 0) bad += !remind_set(WATER, 60);
  if (remind_every(BREAK) < 0) bad += !remind_set(BREAK, 50);
  return bad;
}
static bool near_break() { // a break asks for water too, so one message is enough
  FILETIME f, n; DWORD z = 8; int m = remind_every(BREAK); if (m <= 0 || RegGetValueW(HKEY_CURRENT_USER, KEY, L"BreakFrom", RRF_RT_REG_BINARY, 0, &f, &z)) return false;
  SYSTEMTIME t; GetLocalTime(&t); SystemTimeToFileTime(&t, &n);
  long long d = (long long)(((ULONGLONG)n.dwHighDateTime << 32 | n.dwLowDateTime) - ((ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime)) / 600000000;
  if (d < 0) return -d <= 12;
  d %= m; return d <= 12 || m - d <= 12;
}

// ---- Alarms: "1800|D|0|Gym"
bool remind_alarm(int i, Alarm &a) {
  wchar_t n[12], v[80]; DWORD z = sizeof v; swprintf(n, 12, L"Alarm%d", i + 1);
  if (RegGetValueW(HKEY_CURRENT_USER, KEY, n, RRF_RT_REG_SZ, 0, v, &z)) return false;
  int t = _wtoi(v); wchar_t *p = wcschr(v, '|'); if (!p || !p[1] || p[2] != '|') return false;
  a.time = t / 100 * 60 + t % 100; a.when = p[1]; a.date = _wtoi(p + 3); p = wcschr(p + 3, '|'); if (!p || a.time < 0 || a.time > 1439) return false;
  lstrcpynW(a.text, p + 1, 44); return true;
}
static BOOL alarm_start(int i, const Alarm &a) { SYSTEMTIME n; GetLocalTime(&n); return SUCCEEDED(put_task(ALARM + i, next_ring(a, n), 0, a.when)); }
int remind_add(const wchar_t *words, wchar_t usual) {
  Alarm a = {}, b; SYSTEMTIME n; GetLocalTime(&n); if (!read_alarm(words, n, usual, a)) return 1;
  int i = 0; while (i < ALARMS && remind_alarm(i, b)) i++;
  if (i == ALARMS) return 2;
  wchar_t k[12], v[80]; swprintf(k, 12, L"Alarm%d", i + 1); swprintf(v, 80, L"%d|%lc|%d|%ls", a.time / 60 * 100 + a.time % 60, a.when, a.date, a.text);
  RegSetKeyValueW(HKEY_CURRENT_USER, KEY, k, REG_SZ, v, (DWORD)(wcslen(v) + 1) * 2);
  if (alarm_start(i, a)) return 0;
  remind_remove(i); return 3;
}
void remind_remove(int i) { wchar_t k[12]; swprintf(k, 12, L"Alarm%d", i + 1); RegDeleteKeyValueW(HKEY_CURRENT_USER, KEY, k); drop_task(ALARM + i); drop_task(LATER + ALARM + i); }
BOOL remind_any(void) { Alarm a; for (int i = 0; i < ALARMS; i++) if (remind_alarm(i, a)) return TRUE; return remind_every(WATER) > 0 || remind_every(BREAK) > 0 || !RegGetValueW(HKEY_CURRENT_USER, KEY, L"PlanNext", RRF_RT_REG_SZ, 0, 0, 0); }
void remind_forget(void) {
  for (int l = 0; l <= LATER; l += LATER) { drop_task(WATER + l); drop_task(BREAK + l); drop_task(PLANNED + l); for (int i = 0; i < ALARMS; i++) drop_task(ALARM + i + l); }
  RegDeleteTreeW(HKEY_CURRENT_USER, KEY);
}
void remind_clock(int m, wchar_t *out, int n) { SYSTEMTIME t = {2026, 1, 0, 1, (WORD)(m / 60), (WORD)(m % 60), 0, 0}; if (!GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &t, 0, out, n)) swprintf(out, n, L"%d:%02d", m / 60, m % 60); }
void remind_words(const Alarm &a, wchar_t *out, int n) {
  wchar_t t[24], d[40] = L"every day"; remind_clock(a.time, t, 24);
  if (a.when == 'W') wcscpy(d, L"Monday to Friday");
  if (a.when == 'O') { SYSTEMTIME s; GetLocalTime(&s); if (day_of(s) == a.date) wcscpy(d, L"today"); else { add_minutes(s, 1440); if (day_of(s) == a.date) wcscpy(d, L"tomorrow"); else swprintf(d, 40, L"on %d/%d", a.date % 100, a.date / 100 % 100); } }
  swprintf(out, n, L"%ls, %ls at %ls", a.text, d, t);
}

// ---- Planned times. One task holds the next of them; when it has rung, or the plan changes, it moves on.
BOOL remind_plan_on(void) { return number(L"Plan", 1) != 0; }
void remind_plan_set(BOOL on) { if (on == remind_plan_on()) return; number_set(L"Plan", on); remind_plan(); plan_tell(); }
static void word(const wchar_t *name, wchar_t *v, DWORD bytes) { DWORD z = bytes; if (RegGetValueW(HKEY_CURRENT_USER, KEY, name, RRF_RT_REG_SZ, 0, v, &z)) *v = 0; }
static void word_set(const wchar_t *name, const wchar_t *v) { RegSetKeyValueW(HKEY_CURRENT_USER, KEY, name, REG_SZ, v, (DWORD)(wcslen(v) + 1) * 2); }
void remind_plan(void) { // the thread that syncs calls this too, so it reads a plan of its own
  bool mine = plan_lock(5000); Json own; const J *p = plan_read(own); wchar_t was[24], now[24] = L""; int d, m; word(L"PlanNext", was, sizeof was); SYSTEMTIME t = {};
  if (p && remind_plan_on() && plan_next(today(), minute_now(), d, m, p)) { int y, mo, k; day_parts(d, y, mo, k); t.wYear = y; t.wMonth = mo; t.wDay = k; t.wHour = m / 60; t.wMinute = m % 60; swprintf(now, 24, L"%04d%02d%02d%02d%02d", y, mo, k, t.wHour, t.wMinute); }
  if (!p || !wcscmp(was, now)) {}
  else if (*now) { if (SUCCEEDED(put_task(PLANNED, t, 0, 'O'))) word_set(L"PlanNext", now); } else { drop_task(PLANNED); RegDeleteKeyValueW(HKEY_CURRENT_USER, KEY, L"PlanNext"); }
  if (mine) plan_leave();
}
static wchar_t ringing[80]; // which one he is showing: "id@minutes"
static bool same_alarm(int time, const wchar_t *title) { Alarm a; for (int i = 0; i < ALARMS; i++) if (remind_alarm(i, a) && a.time == time && !lstrcmpiW(a.text, title)) return true; return false; } // his own alarm says it already
static const J *due(int &time, bool take) { // the first planned time of the last hour that was not shown yet
  static Occ o[60]; int t = today(), now = minute_now(), n = min(60, plan_day(t, o, 60)); wchar_t seen[1800], day[12], k[80]; day_text(t, day); word(L"PlanSeen", seen, sizeof seen); if (wcsncmp(seen, day, 10)) wcscpy(seen, day);
  for (int i = 0; i < n; i++) { if (o[i].time < 0 || o[i].time > now || o[i].time < now - 60 || o[i].done) continue;
    swprintf(k, 80, L"|%.40ls@%d|", str_at(o[i].it, L"id"), o[i].time); if (wcsstr(seen, k) || same_alarm(o[i].time, str_at(o[i].it, L"title"))) continue;
    if (take) { if (wcslen(seen) + wcslen(k) < 890) { wcscat(seen, k); word_set(L"PlanSeen", seen); } lstrcpynW(ringing, k + 1, 80); ringing[wcslen(ringing) - 1] = 0; }
    time = o[i].time; return o[i].it; }
  return nullptr;
}
bool remind_more() { int t; plan_load(); return remind_plan_on() && due(t, false); }

// ---- The moment itself
static bool has(const wchar_t *t, std::initializer_list<const wchar_t *> l) { wchar_t s[48]; lstrcpynW(s, t, 48); CharLowerW(s); for (const wchar_t *w : l) if (wcsstr(s, w)) return true; return false; }
bool remind_read(int id, Due &d) {
  memset(&d, 0, sizeof d); d.id = id; int b = id % LATER; wcscpy(d.later, L"In 10 min");
  if (b == WATER) { d.show = SHOW_WATER; wcscpy(d.title, L"Time for water"); wcscpy(d.line, L"Drink a glass, then carry on."); wcscpy(d.plea, L"Please? Just one glass."); wcscpy(d.yes, L"I drank it"); return true; }
  if (b == BREAK) { d.show = SHOW_BREAK; wcscpy(d.title, L"Take a break"); wcscpy(d.line, remind_every(WATER) > 0 ? L"Stand up, look far away, drink some water." : L"Stand up, stretch and look far away.");
    wcscpy(d.plea, L"Your eyes are tired. Just 5 minutes?"); wcscpy(d.yes, L"Start 5 min"); return true; }
  if (b == TRY) { d.show = SHOW_GYM; wcscpy(d.title, L"Gym"); wcscpy(d.line, L"This is a test. Press the button, or ignore me and see."); wcscpy(d.plea, L"You ignored me!"); wcscpy(d.yes, L"On it"); *d.later = 0; return true; }
  Alarm a;
  if (b == PLANNED) {
    plan_load(); const J *it = nullptr; int time = 0; if (id < LATER) it = due(time, true); else { word(L"PlanLater", ringing, sizeof ringing); wchar_t *p = wcschr(ringing, '@'); if (p) { time = _wtoi(p + 1); *p = 0; it = plan_item(plan(), ringing); *p = '@'; if (it && done_on(it, today())) it = nullptr; } }
    if (!it) return false;
    lstrcpynW(a.text, str_at(it, L"title"), 44); a.time = time;
  } else if (b < ALARM || b >= ALARM + ALARMS || !remind_alarm(b - ALARM, a)) return false;
  wchar_t t[24]; remind_clock(a.time, t, 24); SYSTEMTIME n; GetLocalTime(&n); int late = (n.wHour * 60 + n.wMinute - a.time + 1440) % 1440;
  wcscpy(d.title, a.text); swprintf(d.line, 120, late > 2 ? b == PLANNED ? L"You planned this for %ls." : L"You set this for %ls." : b == PLANNED ? L"It's %ls. You planned this." : L"It's %ls. Time to go.", t); swprintf(d.plea, 120, b == PLANNED ? L"Don't skip it! You planned it for %ls." : L"Don't skip it! You said %ls.", t); wcscpy(d.yes, L"On it");
  d.show = has(a.text, {L"gym", L"workout", L"exercise", L"run", L"yoga", L"training", L"sport", L"cricket", L"football"}) ? SHOW_GYM : has(a.text, {L"water", L"drink"}) ? SHOW_WATER
    : has(a.text, {L"tea", L"chai", L"coffee", L"break", L"rest", L"lunch", L"dinner", L"breakfast", L"snack", L"sleep"}) ? SHOW_BREAK : SHOW_BELL;
  return true;
}
static void forget_once(int id) { Alarm a; int i = id % LATER - ALARM; if (i >= 0 && i < ALARMS && remind_alarm(i, a) && a.when == 'O') remind_remove(i); }
void remind_done(int id, Due &d) {
  int b = id % LATER;
  if (b == WATER || (b == BREAK && remind_every(WATER) > 0)) {
    SYSTEMTIME t; GetLocalTime(&t); int day = day_of(t), n = number(L"GlassDay", 0) == day ? number(L"Glasses", 0) + 1 : 1; 
    if (b == WATER && plan_exists() && water_add(water_glass())) n = water_count(today()); // the planner counts it too
    number_set(L"GlassDay", day); number_set(L"Glasses", n);
    if (b == WATER) { wcscpy(d.thanks, L"Good!"); if (n == 1) wcscpy(d.after, L"That's your first glass today."); else swprintf(d.after, 96, L"That's %d glasses today.", n); }
  } else { wcscpy(d.thanks, L"Go get it!"); wcscpy(d.after, L"I'll be here."); }
  if (b == BREAK) { wcscpy(d.thanks, L"Welcome back!"); wcscpy(d.after, L"Ready when you are."); }
  forget_once(id);
}
void remind_later(int id, int minutes) {
  int b = id % LATER; if (b == TRY) return;
  if (b == PLANNED) word_set(L"PlanLater", ringing);
  SYSTEMTIME t; GetLocalTime(&t); add_minutes(t, minutes); put_task(LATER + b, t, 0, 'O');
}
static DWORD awake_for() { // seconds since the laptop was started or woke up
  ULONGLONG up = GetTickCount64(), wake = 0; if (!CallNtPowerInformation((POWER_INFORMATION_LEVEL)14 /* LastWakeTime */, 0, 0, &wake, sizeof wake) && wake && wake / 10000 < up) up -= wake / 10000;
  up /= 1000; return up > 0xffffffff ? 0xffffffff : (DWORD)up;
}
int remind_due(HINSTANCE h, int id) {
  int b = id % LATER; if (id >= LATER) drop_task(id);
  if (b == WATER || b == BREAK) {
    int m = remind_every(b); if (m <= 0) { drop_task(b); return 0; }
    if (id < LATER) {
      DWORD on = awake_for(); if (on < (DWORD)m * 36) { start_every(b, m, m * 60 - on); return 0; } // you only just sat down: count from there
      if (b == WATER && near_break()) return 0;
    }
    LASTINPUTINFO i = {sizeof i}; GetLastInputInfo(&i); if (GetTickCount() - i.dwTime > 5 * 60000) return 0; // you are away, so you have your break
    QUERY_USER_NOTIFICATION_STATE q; if (SUCCEEDED(SHQueryUserNotificationState(&q)) && (q == QUNS_BUSY || q == QUNS_RUNNING_D3D_FULL_SCREEN || q == QUNS_PRESENTATION_MODE)) return 0;
  } else if (b == PLANNED) { sync_quick(4000); remind_plan(); if (id < LATER && !remind_more()) return 0; // the next one first, so nothing is lost
  } else if (b != TRY) {
    Alarm a; if (!remind_alarm(b - ALARM, a)) { drop_task(b); return 0; }
    SYSTEMTIME n; GetLocalTime(&n); int late = (n.wHour * 60 + n.wMinute - a.time + 1440) % 1440;
    SYSTEMTIME r = n; add_minutes(r, -late); FILETIME f; SystemTimeToFileTime(&r, &f); FileTimeToSystemTime(&f, &r);
    if (id < LATER && a.when == 'W' && (r.wDayOfWeek == 0 || r.wDayOfWeek == 6)) return 0;
    if (id < LATER && late > 60 && late < 1439) { forget_once(id); return 0; } // the laptop was off, and it is long past
  }
  return live(h, 0, id);
}
