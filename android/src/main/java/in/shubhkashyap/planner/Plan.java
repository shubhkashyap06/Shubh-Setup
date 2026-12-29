package in.shubhkashyap.planner;

import java.time.Instant;
import java.time.LocalDate;
import java.time.LocalTime;
import java.time.ZoneId;
import java.time.format.DateTimeFormatter;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Iterator;
import java.util.List;
import java.util.Locale;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** What the plan means: what is on a day, what is done, what comes next. The same rules as in the planner page (planner/js)
 *  and in Shubh Setup on the laptop (src/plan.cpp). Days are counted from 1 January 1970, times are minutes since midnight. */
final class Plan {
    static final double OZ = 29.5735;
    final JSONObject data;
    final long now;
    final int today, minute;

    Plan(JSONObject data, long now) {
        this.data = data; this.now = now;
        ZoneId z = ZoneId.systemDefault(); today = (int) Instant.ofEpochMilli(now).atZone(z).toLocalDate().toEpochDay(); LocalTime t = Instant.ofEpochMilli(now).atZone(z).toLocalTime(); minute = t.getHour() * 60 + t.getMinute();
    }

    // ---- small helpers for JSON
    static JSONObject obj(JSONObject o, String k) { return o == null ? null : o.optJSONObject(k); }
    static JSONArray arr(JSONObject o, String k) { return o == null ? null : o.optJSONArray(k); }
    static String str(JSONObject o, String k) { return o == null || o.isNull(k) ? "" : o.optString(k, ""); }
    static double num(JSONObject o, String k, double none) { return o == null || o.isNull(k) ? none : o.optDouble(k, none); }
    static boolean on(JSONObject o, String k) { if (o == null || o.isNull(k)) return false; Object v = o.opt(k); return v instanceof Boolean ? (Boolean) v : v instanceof Number ? ((Number) v).doubleValue() != 0 : v instanceof String ? !((String) v).isEmpty() : v != null; }
    static List<JSONObject> list(JSONArray a) { List<JSONObject> l = new ArrayList<>(); if (a != null) for (int i = 0; i < a.length(); i++) { JSONObject o = a.optJSONObject(i); if (o != null) l.add(o); } return l; }
    static List<JSONObject> list(JSONObject o, String k) { return list(arr(o, k)); }
    static JSONObject byId(JSONArray a, String id) { for (JSONObject o : list(a)) if (id.equals(str(o, "id"))) return o; return null; }

    // ---- days
    static LocalDate date(int day) { return LocalDate.ofEpochDay(day); }
    static String key(int day) { return date(day).toString(); }
    static int read(String s) { if (s.length() != 10) return 0; try { return (int) LocalDate.parse(s).toEpochDay(); } catch (RuntimeException e) { return 0; } }
    static int day(JSONObject o, String k) { return read(str(o, k)); }
    static int weekday(int day) { return date(day).getDayOfWeek().getValue() % 7; }           // 0 is Sunday
    static int first(int y, int m) { return (int) LocalDate.of(y, m, 1).toEpochDay(); }
    static String words(int day, String how) { return date(day).format(DateTimeFormatter.ofPattern(how, Locale.getDefault())); }
    int weekStart() { return (int) num(obj(data, "profile"), "weekStart", 1); }
    int startOfWeek(int day) { return day - (weekday(day) - weekStart() + 7) % 7; }
    boolean clock24() { return num(obj(data, "profile"), "clock", 12) == 24; }
    String clock(int m) { return clock24() ? String.format(Locale.ROOT, "%d:%02d", m / 60, m % 60) : String.format(Locale.ROOT, "%d:%02d %s", (m / 60 + 11) % 12 + 1, m % 60, m < 720 ? "AM" : "PM"); }

    // ---- what is on a day
    static final class Occ { JSONObject it; int day, time; boolean done; double order; String id() { return str(it, "id"); } String title() { return str(it, "title"); } int dur() { return (int) num(it, "dur", 0); } }
    static boolean repeats(JSONObject it) { return obj(it, "repeat") != null; }
    static boolean occurs(JSONObject it, int day) {
        int from = day(it, "date"); if (from == 0) return false;
        JSONObject r = obj(it, "repeat"); if (r == null) { int e = day(it, "end"); return e != 0 ? day >= from && day <= e : day == from; }
        int until = day(r, "until"); if (day < from || (until != 0 && day > until)) return false;
        JSONArray skip = arr(it, "skip"); if (skip != null) { String t = key(day); for (int i = 0; i < skip.length(); i++) if (t.equals(skip.optString(i))) return false; }
        int every = Math.max(1, (int) num(r, "every", 1)); LocalDate d = date(day), f = date(from); String freq = str(r, "freq");
        if (freq.equals("day")) return (day - from) % every == 0;
        if (freq.equals("week")) {
            JSONArray l = arr(r, "days"); boolean in = false; if (l != null && l.length() > 0) { for (int i = 0; i < l.length(); i++) in |= l.optInt(i, -1) == weekday(day); } else in = weekday(day) == weekday(from);
            return in && (monday(day) - monday(from)) / 7 % every == 0;
        }
        int last = d.lengthOfMonth(), k = d.getDayOfMonth();
        if (freq.equals("month")) {
            if (((d.getYear() - f.getYear()) * 12 + d.getMonthValue() - f.getMonthValue()) % every != 0) return false;
            int nth = (int) num(r, "nth", 0); if (nth != 0) return weekday(day) == (int) num(r, "wd", -1) && (nth < 0 ? k + 7 > last : (k + 6) / 7 == nth);
            if (str(r, "dom").equals("last")) return k == last;
            int dom = (int) num(r, "dom", 0); return k == Math.min(dom != 0 ? dom : f.getDayOfMonth(), last);
        }
        return freq.equals("year") && (d.getYear() - f.getYear()) % every == 0 && d.getMonthValue() == f.getMonthValue() && k == Math.min(f.getDayOfMonth(), last);
    }
    private static int monday(int day) { return day - (weekday(day) + 6) % 7; }
    static int timeOn(JSONObject it, int day) { return day(it, "end") != 0 && day != day(it, "date") ? -1 : (int) num(it, "time", -1); }
    static boolean doneOn(JSONObject it, int day) { return repeats(it) ? on(obj(it, "doneOn"), key(day)) : on(it, "done"); }
    private static double order(JSONObject it, int day) {
        int t = timeOn(it, day); if (t >= 0) return t;
        if (day(it, "end") != 0 && day != day(it, "date")) return -1;
        switch (str(it, "part")) { case "morning": return 539.5; case "afternoon": return 839.5; case "evening": return 1139.5; default: return 5000; }
    }
    private static Occ occ(JSONObject it, int day) { Occ o = new Occ(); o.it = it; o.day = day; o.time = timeOn(it, day); o.done = doneOn(it, day); o.order = order(it, day); return o; }
    List<Occ> on(int day) { List<Occ> l = new ArrayList<>(); for (JSONObject it : list(data, "items")) if (occurs(it, day)) l.add(occ(it, day)); Collections.sort(l, (a, b) -> Double.compare(a.order, b.order)); return l; }
    /** not done, from earlier days */
    List<Occ> late() {
        List<Occ> l = new ArrayList<>();
        for (JSONObject it : list(data, "items")) { int d = day(it, "date"), e = day(it, "end"); if (d == 0 || (e != 0 ? e : d) >= today || on(it, "done") || on(it, "cal") || repeats(it)) continue; Occ o = occ(it, d); o.done = false; l.add(o); }
        Collections.sort(l, (a, b) -> a.day != b.day ? a.day - b.day : Double.compare(a.order, b.order)); return l;
    }
    List<Occ> later() { List<Occ> l = new ArrayList<>(); for (JSONObject it : list(data, "items")) if (day(it, "date") == 0 && !on(it, "done")) { Occ o = occ(it, 0); o.time = -1; l.add(o); } return l; }
    /** single plans on days to come, the nearest first */
    List<Occ> coming() { List<Occ> l = new ArrayList<>(); for (JSONObject it : list(data, "items")) { int d = day(it, "date"); if (d > today && !on(it, "done") && !repeats(it)) l.add(occ(it, d)); } Collections.sort(l, (a, b) -> a.day != b.day ? a.day - b.day : Double.compare(a.order, b.order)); return l; }
    /** the next moment after this one at which something that is not done has a time: { day, minute }, or null */
    int[] next(int day, int minute) {
        List<JSONObject> all = list(data, "items");
        for (int k = day; k < day + 40; k++) { int best = 9999; for (JSONObject it : all) { int t = timeOn(it, k); if (t >= 0 && t < best && (k > day || t > minute) && occurs(it, k) && !doneOn(it, k)) best = t; } if (best < 9999) return new int[]{k, best}; }
        return null;
    }

    // ---- habits, water, goals, workouts, mood
    static boolean due(JSONObject h, int day) { JSONArray l = arr(h, "days"); if (l == null || l.length() == 0 || l.length() == 7) return true; for (int i = 0; i < l.length(); i++) if (l.optInt(i, -1) == weekday(day)) return true; return false; }
    static boolean kept(JSONObject h, int day) { return on(obj(h, "log"), key(day)); }
    static int streak(JSONObject h, int day) { int made = day(h, "created"), d = day, n = 0; if (!kept(h, d)) d--; for (int i = 0; i < 4000; i++, d--) { boolean on = kept(h, d); if (made != 0 && d < made && !on) break; if (on) { n++; continue; } if (due(h, d)) break; } return n; }
    boolean oz() { return str(obj(data, "profile"), "unit").equals("oz"); }
    double target() { return num(obj(data, "profile"), "target", 2000); }
    double glass() { JSONObject g = obj(obj(data, "profile"), "glass"); return oz() ? num(g, "oz", 8) * OZ : num(g, "ml", 250); }
    double water(int day) { double n = 0; for (JSONObject e : list(obj(data, "water"), key(day))) n += num(e, "ml", 0); return n; }
    int year() { return Math.max(2027, date(today).getYear()); }
    private static String amount(double n) { String s = String.format(Locale.ROOT, "%.2f", n); return s.contains(".") ? s.replaceAll("0+$", "").replaceAll("\\.$", "") : s; }
    static final class Part { double part = -1; String words = ""; }
    Part goal(JSONObject g) {
        Part p = new Part(); JSONObject t = obj(g, "target"); int linked = -1, all = 0, done = 0;
        if (!str(g, "habitId").isEmpty()) { JSONObject h = byId(arr(data, "habits"), str(g, "habitId")); if (h != null) { linked = 0; JSONObject log = obj(h, "log"); if (log != null) for (Iterator<String> i = log.keys(); i.hasNext(); ) { String k = i.next(); if (on(log, k) && k.startsWith(year() + "-")) linked++; } } }
        if (t != null && num(t, "n", 0) > 0) {
            double have = linked >= 0 ? linked : num(t, "have", 0); String a = amount(have), b = amount(num(t, "n", 0)), u = str(t, "unit");
            p.words = !u.isEmpty() && "$€£¥₹".contains(u.substring(0, 1)) ? u.charAt(0) + a + " of " + u.charAt(0) + b : a + " of " + b + (u.isEmpty() ? "" : " " + u); p.part = Math.min(1, have / num(t, "n", 1)); return p;
        }
        if (linked >= 0) { p.words = linked + (linked == 1 ? " time" : " times"); return p; }
        for (JSONObject s : list(g, "steps")) { all++; if (on(s, "done")) done++; }
        if (all > 0) { p.words = done + " of " + all + (all == 1 ? " step" : " steps"); p.part = (double) done / all; }
        return p;
    }
    /** the days of a year on which something got finished */
    boolean[] good(int year) {
        int first = first(year, 1), n = date(first).lengthOfYear(); boolean[] o = new boolean[n];
        for (JSONObject it : list(data, "items")) if (repeats(it)) keys(obj(it, "doneOn"), o, first); else if (on(it, "done")) mark(o, first, day(it, "doneAt") != 0 ? day(it, "doneAt") : day(it, "date"));
        for (JSONObject h : list(data, "habits")) keys(obj(h, "log"), o, first);
        for (JSONObject g : list(data, "goals")) { keys(obj(g, "marks"), o, first); for (JSONObject s : list(g, "steps")) if (on(s, "done")) mark(o, first, day(s, "doneAt")); }
        for (JSONObject f : list(obj(data, "focus"), "sessions")) mark(o, first, day(f, "date"));
        for (JSONObject w : list(obj(data, "workout"), "sessions")) if (!list(w, "sets").isEmpty()) mark(o, first, day(w, "date"));
        return o;
    }
    private static void mark(boolean[] o, int first, int d) { if (d >= first && d < first + o.length) o[d - first] = true; }
    private static void keys(JSONObject m, boolean[] o, int first) { if (m != null) for (Iterator<String> i = m.keys(); i.hasNext(); ) { String k = i.next(); if (on(m, k)) mark(o, first, read(k)); } }
    static int sets(JSONObject o) { int n = 0; for (JSONObject x : list(o, "items")) n += (int) num(x, "sets", 0); return n; }
    /** "rest", the id of a plan, or "" */
    String workoutChoice(int day) { JSONObject w = obj(data, "workout"), d = obj(w, "dates"); String t = key(day); return d != null && d.has(t) ? str(d, t) : str(obj(w, "week"), String.valueOf(weekday(day))); }
    JSONObject workoutPlan(int day) { String v = workoutChoice(day); return v.isEmpty() || v.equals("rest") ? null : byId(arr(obj(data, "workout"), "plans"), v); }
    JSONObject workoutDone(int day) { JSONObject o = null; for (JSONObject s : list(obj(data, "workout"), "sessions")) if (day(s, "date") == day) o = s; return o; }
    boolean workoutOver(JSONObject s, int day) { return s != null && !list(s, "sets").isEmpty() && (on(s, "done") || day < today); }
    int mood(int day) { return (int) num(obj(obj(data, "journal"), key(day)), "mood", 0); }
    /** today in percent: plans, habits and water. -1 when there is nothing. out: done, all */
    int score(int[] out) {
        int all = 0, done = 0; for (Occ o : on(today)) { all++; if (o.done) done++; } for (JSONObject h : list(data, "habits")) if (due(h, today)) { all++; if (kept(h, today)) done++; }
        out[0] = done; out[1] = all; double w = water(today); return all == 0 && w <= 0 ? -1 : (int) Math.round((done + Math.min(1, w / Math.max(1, target()))) * 100 / (all + 1));
    }

    // ---- focus time
    JSONObject active() { return obj(obj(data, "focus"), "active"); }
    /** when the running timer ends, or 0 */
    long focusEnd() { JSONObject a = active(); return a == null || num(a, "pausedAt", 0) > 0 ? 0 : (long) (num(a, "start", 0) + num(a, "paused", 0) + num(a, "length", 0)); }
    int focusOn(int day) { int n = 0; for (JSONObject s : list(obj(data, "focus"), "sessions")) if (day(s, "date") == day) n += (int) num(s, "minutes", 0); return n; }
    int[] lengths() { int[] v = {25, 50, 90}; JSONArray l = arr(obj(data, "profile"), "lengths"); for (int i = 0; i < 3; i++) if (l != null && l.optInt(i) >= 1 && l.optInt(i) <= 600) v[i] = l.optInt(i); return v; }

    // ---- changing it. Always inside Store.change
    private static JSONObject need(JSONObject o, String k) throws JSONException { JSONObject v = o.optJSONObject(k); if (v == null) o.put(k, v = new JSONObject()); return v; }
    private static JSONArray needList(JSONObject o, String k) throws JSONException { JSONArray v = o.optJSONArray(k); if (v == null) o.put(k, v = new JSONArray()); return v; }
    private static void flip(JSONObject o, String map, int day) throws JSONException { JSONObject m = need(o, map); String t = key(day); if (on(m, t)) m.remove(t); else m.put(t, 1); }
    static String newId() { StringBuilder s = new StringBuilder(Long.toString(System.currentTimeMillis(), 36)); for (int i = 0; i < 6; i++) s.append("0123456789abcdefghijklmnopqrstuvwxyz".charAt((int) (Math.random() * 36))); return s.toString(); }
    void tick(String id, int day) throws JSONException { JSONObject it = byId(arr(data, "items"), id); if (it == null) return; if (repeats(it)) { flip(it, "doneOn", day); return; } boolean on = !on(it, "done"); it.put("done", on); it.put("doneAt", on ? key(today) : JSONObject.NULL); }
    void tickHabit(String id, int day) throws JSONException { JSONObject h = byId(arr(data, "habits"), id); if (h != null) flip(h, "log", day); }
    void drink(double ml) throws JSONException { needList(need(data, "water"), key(today)).put(new JSONObject().put("id", newId()).put("ml", ml)); }
    void undrink() throws JSONException { JSONObject w = obj(data, "water"); JSONArray l = arr(w, key(today)); if (l == null || l.length() == 0) return; l.remove(l.length() - 1); if (l.length() == 0) w.remove(key(today)); }
    void setMood(int mood) throws JSONException { JSONObject j = need(data, "journal"), e = need(j, key(today)); boolean off = (int) num(e, "mood", 0) == mood; if (off && str(e, "text").isEmpty()) { j.remove(key(today)); return; } if (!e.has("text")) e.put("text", ""); e.put("mood", off ? JSONObject.NULL : mood); }
    void startFocus(int minutes) throws JSONException { need(data, "focus").put("active", new JSONObject().put("start", now).put("length", minutes * 60000L).put("pausedAt", JSONObject.NULL).put("paused", 0).put("itemId", JSONObject.NULL).put("label", "")); }
    /** saves the minutes so far. The session is named after its start, so that two devices that see the same timer end save it once */
    void stopFocus() throws JSONException {
        JSONObject a = active(), f = need(data, "focus"); if (a == null) return;
        double start = num(a, "start", 0), length = num(a, "length", 0), end = start + num(a, "paused", 0) + length, at = num(a, "pausedAt", 0) > 0 ? num(a, "pausedAt", 0) : Math.min(now, end); int m = (int) Math.round(Math.min(length, at - start - num(a, "paused", 0)) / 60000);
        String id = "f" + Long.toString((long) start, 36); JSONArray l = needList(f, "sessions");
        if (m >= 1 && byId(l, id) == null) l.put(new JSONObject().put("id", id).put("date", key((int) Instant.ofEpochMilli((long) at).atZone(ZoneId.systemDefault()).toLocalDate().toEpochDay())).put("minutes", m).put("label", str(a, "label")).put("at", (long) at));
        f.put("active", JSONObject.NULL);
    }
}
