// Checks how typed alarms are understood. Prints only what is wrong, then a count.
#include "../src/when.h"
int bad = 0, all = 0;
static void is_(const wchar_t *in, SYSTEMTIME now, wchar_t usual, int time, wchar_t when, int date, const wchar_t *text) {
  Alarm a = {}; bool ok = read_alarm(in, now, usual, a); all++;
  if (time < 0 ? !ok : ok && a.time == time && a.when == when && a.date == date && !wcscmp(a.text, text)) return;
  bad++; printf("FAIL \"%ls\": ok=%d %02d:%02d %lc %d \"%ls\"\n", in, ok, a.time / 60, a.time % 60, a.when, a.date, a.text);
}
static void ring(const wchar_t *in, SYSTEMTIME now, int y, int mo, int d, int h, int mi) {
  Alarm a = {}; read_alarm(in, now, 'D', a); SYSTEMTIME t = next_ring(a, now); all++;
  if (t.wYear == y && t.wMonth == mo && t.wDay == d && t.wHour == h && t.wMinute == mi) return;
  bad++; printf("FAIL ring \"%ls\": %d-%d-%d %d:%02d\n", in, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute);
}
int main() {
  SYSTEMTIME n = {2026, 12, 0, 27, 15, 10, 5, 0}; // a Sunday, 3:10 pm
  is_(L"6 pm gym", n, 'D', 1080, 'D', 0, L"Gym"); is_(L"6pm gym", n, 'D', 1080, 'D', 0, L"Gym"); is_(L"gym at 6 pm", n, 'D', 1080, 'D', 0, L"Gym");
  is_(L"Gym 6:30 PM", n, 'D', 1110, 'D', 0, L"Gym"); is_(L"6.30 pm gym", n, 'D', 1110, 'D', 0, L"Gym"); is_(L"6 gym", n, 'D', 1080, 'D', 0, L"Gym");
  is_(L"gym at 6", n, 'W', 1080, 'W', 0, L"Gym"); is_(L"18:30 dinner", n, 'D', 1110, 'D', 0, L"Dinner"); is_(L"06:30 run", n, 'D', 390, 'D', 0, L"Run");
  is_(L"remind me to call mom at 9:30pm weekdays", n, 'D', 1290, 'W', 0, L"Call mom"); is_(L"every day 7 am stretch", n, 'O', 420, 'D', 0, L"Stretch");
  is_(L"9 am standup every weekday", n, 'D', 540, 'W', 0, L"Standup"); is_(L"drink 2 glasses at 5pm", n, 'D', 1020, 'D', 0, L"Drink 2 glasses");
  is_(L"in 20 min tea", n, 'D', 930, 'O', 20261227, L"Tea"); is_(L"tea in 20min", n, 'D', 930, 'O', 20261227, L"Tea"); is_(L"check oven in 2 hours", n, 'D', 1030, 'O', 20261227, L"Check oven");
  is_(L"in an hour call Ravi", n, 'D', 970, 'O', 20261227, L"Call Ravi"); is_(L"in 10 hours sleep", n, 'D', 70, 'O', 20261228, L"Sleep");
  is_(L"8 pm movie tonight", n, 'D', 1200, 'O', 20261227, L"Movie"); is_(L"tonight 9 movie", n, 'D', 1260, 'O', 20261227, L"Movie"); is_(L"2 pm lunch today", n, 'D', 840, 'O', 20261228, L"Lunch");
  is_(L"tomorrow 9 exam", n, 'D', 540, 'O', 20261228, L"Exam"); is_(L"exam tomorrow at 10:15 am", n, 'D', 615, 'O', 20261228, L"Exam"); is_(L"6 morning walk", n, 'D', 360, 'D', 0, L"Morning walk");
  is_(L"movie 9 tonight", n, 'D', 1260, 'O', 20261227, L"Movie"); is_(L"evening walk 6", n, 'D', 1080, 'D', 0, L"Evening walk"); is_(L"5 km run at 6 am", n, 'D', 360, 'D', 0, L"5 km run"); is_(L"noon lunch", n, 'D', 720, 'D', 0, L"Lunch"); is_(L"12 am sleep", n, 'D', 0, 'D', 0, L"Sleep"); is_(L"12 pm lunch", n, 'D', 720, 'D', 0, L"Lunch"); is_(L"6 pm", n, 'D', 1080, 'D', 0, L"Alarm");
  is_(L"gym, 6 p.m.", n, 'D', 1080, 'D', 0, L"Gym"); is_(L"5 pm gym", n, 'O', 1020, 'O', 20261227, L"Gym"); is_(L"3 pm nap", n, 'O', 900, 'O', 20261228, L"Nap"); is_(L"11 pm sleep", {2026, 12, 0, 31, 23, 30, 0, 0}, 'O', 1380, 'O', 20270101, L"Sleep");
  is_(L"gym", n, 'D', -1, 0, 0, 0); is_(L"", n, 'D', -1, 0, 0, 0); is_(L"drink 2 glasses", n, 'D', -1, 0, 0, 0); is_(L"13 pm gym", n, 'D', -1, 0, 0, 0); is_(L"25:00 x", n, 'D', -1, 0, 0, 0); is_(L"6:75 pm x", n, 'D', -1, 0, 0, 0); is_(L"call 9876543210", n, 'D', -1, 0, 0, 0);
  is_(L"6 pm a very long reason that goes on and on and on for ever and ever", n, 'D', 1080, 'D', 0, L"A very long reason that goes on and on");
  ring(L"6 pm gym", n, 2026, 12, 27, 18, 0); ring(L"3 pm gym", n, 2026, 12, 28, 15, 0); ring(L"6 pm gym weekdays", n, 2026, 12, 28, 18, 0);
  ring(L"6 pm gym weekdays", {2026, 12, 0, 25, 19, 0, 0, 0}, 2026, 12, 28, 18, 0); ring(L"6 pm x", {2026, 12, 0, 31, 19, 0, 0, 0}, 2027, 1, 1, 18, 0); ring(L"in 20 min tea", n, 2026, 12, 27, 15, 30);
  printf("%d of %d alarms understood\n", all - bad, all); return bad;
}
