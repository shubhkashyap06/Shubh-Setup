package in.shubhkashyap.planner;

import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** The plan, cut into small records, so that two devices can change it at the same time. planner/js/records.js explains it;
 *  this does the same for the phone. "items/m1x" and "habits/k2f/log/2027-01-05" are records: a name and a value. */
final class Records {
    private static final Object ONE = new Object(), WORDS = new Object();
    private static final class Parts extends LinkedHashMap<String, Object> { Parts is(String k, Object v) { put(k, v); return this; } }
    private static final class Each { final Object of; Each(Object of) { this.of = of; } }
    private static final class Listed { final Parts in; Listed(Parts in) { this.in = in; } }
    private static Parts parts() { return new Parts(); }
    private static final Parts SHAPE = parts()
        .is("profile", new Each(ONE))
        .is("items", new Listed(parts().is("doneOn", new Each(ONE)).is("skip", WORDS).is("checks", new Listed(parts().is("on", new Each(ONE))))))
        .is("water", new Each(new Listed(parts())))
        .is("habits", new Listed(parts().is("log", new Each(ONE))))
        .is("goals", new Listed(parts().is("steps", new Listed(parts())).is("marks", new Each(ONE))))
        .is("focus", parts().is("sessions", new Listed(parts())).is("active", ONE))
        .is("journal", new Each(parts().is("text", ONE).is("mood", ONE)))
        .is("workout", parts().is("exercises", new Listed(parts())).is("plans", new Listed(parts())).is("week", new Each(ONE)).is("dates", new Each(ONE)).is("rests", new Each(ONE)).is("sessions", new Listed(parts().is("sets", new Listed(parts())))).is("timer", ONE));
    /** these belong to a device, not to the person */
    private static final Set<String> HERE = new HashSet<>(java.util.Arrays.asList("profile/reminders", "profile/sound", "profile/weekView"));

    static final class Rec { final Object v; final int i; Rec(Object v, int i) { this.v = v; this.i = i; } }

    private static boolean none(Object x) { return x == null || x == JSONObject.NULL; }
    private static boolean empty(Object x) { return none(x) || "".equals(x) || Boolean.FALSE.equals(x) || x instanceof JSONArray && ((JSONArray) x).length() == 0 || x instanceof JSONObject && ((JSONObject) x).length() == 0; }
    private static String esc(String s) { return s.replace("%", "%25").replace("/", "%2F"); }
    private static String raw(String s) { return s.replace("%2F", "/").replace("%25", "%"); }
    private static List<String> names(JSONObject o) { List<String> l = new ArrayList<>(); for (Iterator<String> i = o.keys(); i.hasNext(); ) l.add(i.next()); return l; }

    /** the same thing always gives the same text */
    static String text(Object x) {
        if (none(x)) return "null";
        if (x instanceof JSONArray) { StringBuilder s = new StringBuilder("["); JSONArray a = (JSONArray) x; for (int i = 0; i < a.length(); i++) s.append(i > 0 ? "," : "").append(text(a.opt(i))); return s.append(']').toString(); }
        if (x instanceof JSONObject) { StringBuilder s = new StringBuilder("{"); JSONObject o = (JSONObject) x; for (String k : new TreeSet<>(names(o))) if (!empty(o.opt(k))) s.append(s.length() > 1 ? "," : "").append(JSONObject.quote(k)).append(':').append(text(o.opt(k))); return s.append('}').toString(); }
        if (x instanceof Number) { double d = ((Number) x).doubleValue(); return d == Math.rint(d) && Math.abs(d) < 1e15 ? String.valueOf((long) d) : String.valueOf(d); }
        return x instanceof String ? JSONObject.quote((String) x) : String.valueOf(x);
    }

    /** every record of a plan */
    static Map<String, Rec> cut(JSONObject plan) { Map<String, Rec> out = new LinkedHashMap<>(); walk(SHAPE, plan, "", out); return out; }
    private static void walk(Object at, Object x, String path, Map<String, Rec> out) {
        if (at instanceof Parts) { JSONObject o = x instanceof JSONObject ? (JSONObject) x : null; for (Map.Entry<String, Object> e : ((Parts) at).entrySet()) { Object y = o == null ? null : o.opt(e.getKey()); if (e.getValue() == ONE) { if (!empty(y)) out.put(path + e.getKey(), new Rec(y, -1)); } else walk(e.getValue(), y, path + e.getKey() + "/", out); } }
        else if (at instanceof Each) { if (!(x instanceof JSONObject)) return; Object of = ((Each) at).of; JSONObject o = (JSONObject) x; for (String k : names(o)) { String p = path + esc(k); if (of == ONE) { if (!HERE.contains(p)) out.put(p, new Rec(o.opt(k), -1)); } else walk(of, o.opt(k), p + "/", out); } }
        else if (at == WORDS) { if (x instanceof JSONArray) for (int i = 0; i < ((JSONArray) x).length(); i++) out.put(path + esc(((JSONArray) x).optString(i)), new Rec(1, -1)); }
        else if (x instanceof JSONArray) { JSONArray a = (JSONArray) x; Parts in = ((Listed) at).in;
            for (int i = 0; i < a.length(); i++) { JSONObject y = a.optJSONObject(i); if (y == null || Plan.str(y, "id").isEmpty()) continue; String p = path + esc(Plan.str(y, "id")); if (out.containsKey(p)) continue;
                JSONObject v = new JSONObject(); for (String k : names(y)) if (!k.equals("id") && !in.containsKey(k) && !empty(y.opt(k))) set(v, k, y.opt(k));
                out.put(p, new Rec(v, i)); for (Map.Entry<String, Object> e : in.entrySet()) walk(e.getValue(), y.opt(e.getKey()), p + "/" + e.getKey() + "/", out); } }
    }
    static Map<String, String> texts(Map<String, Rec> r) { Map<String, String> o = new LinkedHashMap<>(); for (Map.Entry<String, Rec> e : r.entrySet()) o.put(e.getKey(), text(e.getValue().v)); return o; }
    static List<String> changed(Map<String, String> was, Map<String, String> now) { List<String> l = new ArrayList<>(); for (Map.Entry<String, String> e : now.entrySet()) if (!e.getValue().equals(was.get(e.getKey()))) l.add(e.getKey()); for (String k : was.keySet()) if (!now.containsKey(k)) l.add(k); return l; }

    private static void set(JSONObject o, String k, Object v) { try { o.put(k, v == null ? JSONObject.NULL : v); } catch (JSONException e) { throw new IllegalStateException(e); } }
    private static void insert(JSONArray a, int at, Object v) { try { for (int i = a.length(); i > at; i--) a.put(i, a.get(i - 1)); a.put(at, v); } catch (JSONException e) { throw new IllegalStateException(e); } }

    /** writes one record into a plan, or takes it out. False when it has no place there */
    static boolean put(JSONObject plan, String path, boolean gone, Object v, int i) {
        if (HERE.contains(path)) return false;
        String[] seg = path.split("/", -1); Object at = SHAPE, o = plan; List<Object[]> up = new ArrayList<>();
        for (int n = 0; n < seg.length; n++) {
            String k = raw(seg[n]); boolean last = n == seg.length - 1;
            if (at == WORDS) { if (!last) return false; JSONArray a = (JSONArray) o; int x = -1; for (int j = 0; j < a.length(); j++) if (k.equals(a.optString(j))) x = j; if (gone) { if (x >= 0) a.remove(x); } else if (x < 0) a.put(k); return true; }
            if (at instanceof Listed) {
                JSONArray a = (JSONArray) o; Parts in = ((Listed) at).in; int x = -1; for (int j = 0; j < a.length() && x < 0; j++) if (k.equals(Plan.str(a.optJSONObject(j), "id"))) x = j;
                if (last) {
                    if (gone) { if (x >= 0) a.remove(x); prune(up); return x >= 0; }
                    if (!(v instanceof JSONObject)) return false;
                    JSONObject e; if (x >= 0) e = a.optJSONObject(x); else { e = new JSONObject(); set(e, "id", k); insert(a, i >= 0 && i < a.length() ? i : a.length(), e); }
                    for (String f : names(e)) if (!f.equals("id") && !in.containsKey(f)) e.remove(f);
                    for (String f : names((JSONObject) v)) if (!f.equals("id") && !in.containsKey(f)) set(e, f, ((JSONObject) v).opt(f)); return true;
                }
                if (x < 0) return false;
                o = a.optJSONObject(x); at = in; continue;
            }
            JSONObject c = (JSONObject) o; at = at instanceof Parts ? ((Parts) at).get(k) : ((Each) at).of; if (at == null) return false;
            if (at == ONE) { if (!last) return false; if (gone) { c.remove(k); prune(up); } else set(c, k, v); return true; }
            if (last) return false;
            boolean wantList = at instanceof Listed || at == WORDS; Object y = c.opt(k); if (wantList ? !(y instanceof JSONArray) : !(y instanceof JSONObject)) { if (gone) return false; set(c, k, y = wantList ? new JSONArray() : new JSONObject()); }
            up.add(new Object[]{c, k}); o = y;
        }
        return false;
    }
    /** a day with nothing left on it goes too */
    private static void prune(List<Object[]> up) {
        for (int n = up.size() - 1; n >= 0; n--) { JSONObject o = (JSONObject) up.get(n)[0]; String k = (String) up.get(n)[1]; if (!k.matches("\\d{4}-\\d\\d-\\d\\d")) return; Object x = o.opt(k); if (x instanceof JSONObject) { for (String f : names((JSONObject) x)) if (!empty(((JSONObject) x).opt(f))) return; } else if (!empty(x)) return; o.remove(k); }
    }

    /** a record that came in */
    static final class In { String path; Object v; boolean gone; int i; long t; }
    static int depth(String p) { int n = 0; for (int i = 0; i < p.length(); i++) if (p.charAt(i) == '/') n++; return n; }
    /** a thing before what is inside it, and lists in their order */
    static void order(List<In> l) { Collections.sort(l, (a, b) -> depth(a.path) != depth(b.path) ? depth(a.path) - depth(b.path) : a.i - b.i); }
}
