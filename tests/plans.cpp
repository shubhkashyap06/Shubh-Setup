// Checks how typed plans are understood, and what the plan file means. Prints only what is wrong, then a count.
#include "../src/plan.h"
#include "../src/remind.h"
#include "../src/say.h"
#include <math.h>
#include <stdio.h>
extern "C" void remind_plan(void) {}
void remind_clock(int m, wchar_t *o, int n) { swprintf(o, n, L"%d:%02d", m / 60, m % 60); }
static int bad = 0, all = 0; static bool show = false;
static void put(const Plan &p, wchar_t *o) { // kind, title, day, then only what is there
  static const wchar_t *K[] = {L"", L"habit ", L"water "}, *F[] = {L"", L" daily", L" weekly", L" monthly", L" yearly"}; wchar_t d[11] = L"later"; if (p.day) day_text(p.day, d);
  if (p.kind == P_WATER) { swprintf(o, 200, L"water %.0f ml", p.ml); return; }
  o += swprintf(o, 200, L"%ls%ls, %ls", K[p.kind], p.title, p.kind == P_HABIT ? L"-" : d);
  if (p.time >= 0) o += swprintf(o, 20, L" %02d:%02d", p.time / 60, p.time % 60);
  if (p.dur > 0) o += swprintf(o, 20, L" %d min", p.dur);
  if (p.part) o += swprintf(o, 20, L" part %d", p.part);
  o += swprintf(o, 20, L"%ls", F[p.freq]); if (p.every > 1) o += swprintf(o, 20, L" every %d", p.every);
  if (p.freq == WEEKLY) { *o++ = ' '; for (int i = 0; i < 7; i++) if (p.days >> i & 1) *o++ = '0' + i; *o = 0; }
}
static void say(const wchar_t *in, const wchar_t *want) {
  SYSTEMTIME now = {2027, 1, 2, 5, 10, 0, 0, 0}; Plan p[6]; wchar_t o[1400] = L""; int n = read_plans(in, now, p, 6); // a Tuesday, 10 am
  for (int i = 0; i < n; i++) { if (i) wcscat(o, L"; "); put(p[i], o + wcslen(o)); }
  all++; if (show) printf("  say(L\"%ls\", L\"%ls\");\n", in, o); else if (wcscmp(o, want)) { bad++; printf("FAIL \"%ls\": \"%ls\"\n", in, o); }
}
static void is_(const char *what, double got, double want) { all++; if (fabs(got - want) < 1e-6) return; bad++; printf("FAIL %s: %g, not %g\n", what, got, want); }
static void file() {
  wchar_t path[MAX_PATH + 40]; plan_path(path); DeleteFileW(path); int t = today(); wchar_t d[11];
  is_("no file, no plan", plan_load() || plan_exists(), 0); is_("a sentence makes the file", plan_say(L"gym at 6 pm every weekday and read 10 pages every day"), 0); is_("it is there", plan_exists(), 1); is_("words without a meaning", plan_say(L""), 1);
  Occ o[9]; int days = 0; for (int i = 0; i < 7; i++) days += plan_day(t + 7 + i, o, 9); is_("five days a week", days, 5); is_("one habit", at(at(plan(), L"habits")->first, L"name") != nullptr, 1);
  const wchar_t *h = str_at(at(plan(), L"habits")->first, L"id"); habit_tick(h, t); is_("a streak of one", habit_streak(at(plan(), L"habits")->first, t), 1); h = str_at(at(plan(), L"habits")->first, L"id"); habit_tick(h, t - 1); is_("and of two", habit_streak(at(plan(), L"habits")->first, t), 2);
  water_add(250); water_add(250); is_("two glasses", water_on(t), 500); water_undo(); is_("one back", water_on(t), 250); mood_set(4); is_("mood", mood_on(t), 4); mood_set(4); is_("the same face again takes it back", mood_on(t), 0);
  plan_say(L"buy a mouse later"); const J *it = at(plan(), L"items")->last; is_("for later has no day", day_at(it, L"date"), 0); plan_tick(str_at(it, L"id"), t); is_("done", on_at(at(plan(), L"items")->last, L"done"), 1);
  Plan p = {}; wcscpy(p.title, L"Tea"); p.day = t; p.time = -1; wchar_t id[24]; int was = plan_day(t, o, 9); plan_add(p, id); water_add(250); is_("one more", plan_day(t, o, 9), was + 1); plan_remove(P_ITEM, id); is_("taken back", plan_day(t, o, 9), was); is_("and only that", water_on(t), 500);
  water_add(300, id); plan_remove(P_WATER, id); is_("water taken back", water_on(t), 500); water_undo(); water_undo(); is_("no water left", water_on(t), 0);
  day_text(t + 1, d); is_("the day after a leap February", day_from(2028, 3, 1) - day_from(2028, 2, 28), 2); is_("5 January 2027 is a Tuesday", weekday(day_from(2027, 1, 5)), 2);
  focus_start(25); is_("focus time runs", focus_left() > 1490, 1); is_("and is in the file", at(at(plan(), L"focus"), L"active")->t == J::OBJ, 1); focus_stop(true); is_("and stops", focus_left(), 0);
  // what this app does not know has to stay
  Json knew; bool mixed; wchar_t *text = Json::text(planDoc.root); knew.read(text); free(text); // what the page got last
  plan_take(L"{\"app\":\"ambitious-planner\",\"v\":1,\"data\":{\"profile\":{\"name\":\"\u00c5sa\",\"new\":[1.50,\"\\u20b9\"]},\"items\":[],\"strange\":{\"a\":null}}}", knew, mixed); water_add(100); is_("unknown parts stay", at(at(plan(), L"strange"), L"a") != nullptr && !wcscmp(str_at(at(plan(), L"profile"), L"name"), L"\u00c5sa") && !wcscmp(at(at(plan(), L"profile"), L"new")->first->s, L"1.50"), 1);
  HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD n; WriteFile(f, "{\"app\": oops", 12, &n, 0); CloseHandle(f); plan_load(); plan_say(L"call home at 8 pm"); is_("a broken file is put aside", plan_exists() && at(plan(), L"items")->first != nullptr, 1);
  wchar_t aside[MAX_PATH + 60]; swprintf(aside, MAX_PATH + 60, L"%.*ls (unreadable).json", (int)wcslen(path) - 5, path); is_("and not lost", GetFileAttributesW(aside) != INVALID_FILE_ATTRIBUTES, 1); DeleteFileW(aside); DeleteFileW(path);
}
int main(int argc, char **) {
  show = argc > 1;
  say(L"gym at 6 pm every weekday", L"Gym, 2027-01-05 18:00 weekly 12345");
  say(L"gym mon wed fri 7am", L"Gym, 2027-01-11 07:00; Gym, 2027-01-06 07:00; Gym, 2027-01-08 07:00");
  say(L"team call mondays and thursdays at 11 am", L"Team call, 2027-01-07 11:00 weekly 14");
  say(L"standup every monday at 9:30 am", L"Standup, 2027-01-11 09:30 weekly 1");
  say(L"pay rent on the 1st of every month", L"Pay rent, 2027-02-01 monthly");
  say(L"workout every other day at 7 am", L"Workout, 2027-01-05 07:00 daily every 2");
  say(L"yoga every saturday and sunday at 7 am", L"Yoga, 2027-01-09 07:00 weekly 06");
  say(L"study dsa from 8 to 10 pm every day", L"Study dsa, 2027-01-05 20:00 120 min daily");
  say(L"every sunday call home at 7pm", L"Call home, 2027-01-10 19:00 weekly 0");
  say(L"clean room on weekends at 10 am", L"Clean room, 2027-01-09 10:00 weekly 06");
  say(L"read 20 pages every day", L"habit Read 20 pages, - daily");
  say(L"meditate daily", L"habit Meditate, - daily");
  say(L"leetcode every weekday", L"Leetcode, 2027-01-05 weekly 12345");
  say(L"call mom", L"Call mom, 2027-01-05");
  say(L"call mom at 9 am tomorrow", L"Call mom, 2027-01-06 09:00");
  say(L"call bank at noon", L"Call bank, 2027-01-05 12:00");
  say(L"class at 8", L"Class, 2027-01-05 20:00");
  say(L"sleep at 11", L"Sleep, 2027-01-05 23:00");
  say(L"wake up at 6", L"Wake up, 2027-01-06 06:00");
  say(L"lunch at 1", L"Lunch, 2027-01-05 13:00");
  say(L"movie tonight 9", L"Movie, 2027-01-05 21:00");
  say(L"exam tomorrow morning", L"Exam, 2027-01-06 part 1");
  say(L"finish the report tonight", L"Finish the report, 2027-01-05 part 3");
  say(L"submit assignment friday 5pm", L"Submit assignment, 2027-01-08 17:00");
  say(L"submit assignment next friday", L"Submit assignment, 2027-01-15");
  say(L"lunch with sam tuesday", L"Lunch with sam, 2027-01-12");
  say(L"dentist 5 jan 4pm", L"Dentist, 2027-01-05 16:00");
  say(L"dentist jan 15 at 4 pm", L"Dentist, 2027-01-15 16:00");
  say(L"interview on 12 january at 10:30 am", L"Interview, 2027-01-12 10:30");
  say(L"birthday party 7 january 7pm", L"Birthday party, 2027-01-07 19:00");
  say(L"flight 15 jan 6:45 am", L"Flight, 2027-01-15 06:45");
  say(L"trip in 3 days", L"Trip, 2027-01-08");
  say(L"in 20 min tea", L"Tea, 2027-01-05 10:20");
  say(L"meeting 3-4pm tomorrow", L"Meeting, 2027-01-06 15:00 60 min");
  say(L"project review from 4 to 5:30 pm", L"Project review, 2027-01-05 16:00 90 min");
  say(L"call at 2:30 pm for 30 min", L"Call, 2027-01-05 14:30 30 min");
  say(L"buy milk later", L"Buy milk, later");
  say(L"read chapter 5", L"Read chapter 5, 2027-01-05");
  say(L"buy 2 pens", L"Buy 2 pens, 2027-01-05");
  say(L"drank 2 glasses of water", L"water 500 ml");
  say(L"500 ml water", L"water 500 ml");
  say(L"gym at 6 pm, call mom at 8 and buy milk", L"Gym, 2027-01-05 18:00; Call mom, 2027-01-05 20:00; Buy milk, 2027-01-05");
  say(L"buy bread and milk at 6", L"Buy bread and milk, 2027-01-05 18:00");
  say(L"meet sam and ana at 5 pm", L"Meet sam and ana, 2027-01-05 17:00");
  say(L"remind me to call papa at 8 pm", L"Call papa, 2027-01-05 20:00");
  say(L"i need to finish the report tomorrow", L"Finish the report, 2027-01-06");
  say(L"please buy eggs", L"Buy eggs, 2027-01-05");
  say(L"take medicine at 9 pm daily", L"Take medicine, 2027-01-05 21:00 daily");
  say(L"assignment 3 due friday", L"Assignment 3 due, 2027-01-08");
  say(L"weekly review this saturday at 5 pm", L"Weekly review, 2027-01-09 17:00");
  say(L"submit form by monday", L"Submit form, 2027-01-11");
  if (!show) { file(); printf("%d of %d checks of the plan passed\n", all - bad, all); } return bad;
}
