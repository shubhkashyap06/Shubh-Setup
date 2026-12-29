package in.shubhkashyap.planner;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** Keeps this phone in step with the other devices, the same way as planner/js/sync.js: each change is a record with a time, and
 *  for each record the newest change wins. */
final class Sync {
    /** where the plan and the state of the sync live */
    interface Home {
        JSONObject state();                                          // a copy, or null when sync is off
        void state(JSONObject s);
        JSONObject plan();
        /** puts records from other devices into the plan. clean: they take the place of everything here */
        void take(List<Records.In> in, boolean clean);
        /** asks the server. Fails with a Trouble */
        JSONObject ask(long since, JSONArray put) throws IOException, JSONException;
        /** these went out */
        void sent(List<String> names);
        long clock();
    }
    private static final int MANY = 400, BIG = 2000000;

    /** the state after signing in. mine: what is already on this phone stays and is added */
    static JSONObject begin(String user, JSONObject plan, boolean mine) throws JSONException {
        JSONObject dirty = new JSONObject(); if (mine) for (String p : Records.cut(plan).keySet()) dirty.put(p, 1);
        JSONObject s = new JSONObject().put("user", user).put("seq", 0).put("fresh", false).put("dirty", dirty).put("t", 0).put("seen", 0).put("skew", 0).put("last", 0); if (!mine) s.put("clean", true); return s;
    }
    /** a time for a change made now: always later than anything seen so far */
    static long time(JSONObject st, long clock) throws JSONException { long t = Math.max(clock + st.optLong("skew"), Math.max(st.optLong("t"), st.optLong("seen")) + 1); st.put("t", t); return t; }
    private static void fixClock(JSONObject st, long skew) throws JSONException {
        long by = skew - st.optLong("skew"); if (Math.abs(by) < 2000) return;
        JSONObject d = st.getJSONObject("dirty"); List<String> names = new ArrayList<>(); for (Iterator<String> i = d.keys(); i.hasNext(); ) names.add(i.next()); for (String p : names) if (d.getLong(p) > 1) d.put(p, Math.max(d.getLong(p) + by, st.optLong("seen") + 1)); st.put("t", 0).put("skew", skew);
    }

    /** one exchange with the server. "ok", "again" or "off"; throws a Trouble with a word for what went wrong */
    static String round(Home h) throws IOException, JSONException {
        JSONObject st = h.state(); if (st == null) return "off";
        String user = st.optString("user"); long seq = st.getLong("seq"), since = seq, skew = 0; boolean was = st.optBoolean("fresh"), more = !was;
        List<String> sent = new ArrayList<>(); List<Long> times = new ArrayList<>(); JSONArray put = new JSONArray(); JSONObject dirty = st.getJSONObject("dirty"), r = null;
        if (was && dirty.length() > 0) {
            Map<String, Records.Rec> all = Records.cut(h.plan()); List<String> names = new ArrayList<>(); for (Iterator<String> i = dirty.keys(); i.hasNext(); ) names.add(i.next());
            Collections.sort(names, (a, b) -> Records.depth(a) != Records.depth(b) ? Records.depth(a) - Records.depth(b) : a.compareTo(b)); int size = 0;   // a thing before what is inside it
            for (String p : names) {
                if (put.length() >= MANY || size >= BIG) { more = true; break; } Records.Rec x = all.get(p); JSONArray w = new JSONArray().put(p).put(dirty.getLong(p)); if (x != null) { w.put(x.v == null ? JSONObject.NULL : x.v); if (x.i >= 0) w.put(x.i); size += p.length() + String.valueOf(x.v).length(); } else size += p.length(); put.put(w); sent.add(p); times.add(dirty.getLong(p));
            }
        }
        List<Records.In> got = new ArrayList<>(); boolean first = true;
        do {
            long asked = h.clock();
            try { r = h.ask(since, first ? put : new JSONArray()); } catch (Cloud.Trouble e) {
                if (e.word.equals("clock") && first && !st.optBoolean("clocked")) { synchronized (h) { JSONObject s = h.state(); if (s != null && s.optString("user").equals(user)) { fixClock(s, e.now - h.clock()); s.put("clocked", true); h.state(s); } } return "again"; }
                throw e;
            }
            skew = r.optLong("now") - (asked + h.clock()) / 2; JSONArray g = r.getJSONArray("get");
            for (int i = 0; i < g.length(); i++) { JSONArray w = g.getJSONArray(i); Records.In in = new Records.In(); in.path = w.getString(0); in.t = w.getLong(1); in.gone = w.length() < 3; in.v = in.gone ? null : w.get(2); in.i = w.optInt(3, 0); got.add(in); }
            since = r.getLong("seq"); first = false;
        } while (r.optBoolean("more"));
        Records.order(got);
        synchronized (h) {
            JSONObject s = h.state(); if (s == null || !s.optString("user").equals(user)) return "off";
            if (s.getLong("seq") != seq) return "again";
            JSONObject d = s.getJSONObject("dirty"); long seen = s.optLong("seen");
            for (int i = 0; i < sent.size(); i++) { if (d.optLong(sent.get(i), -1) == times.get(i)) d.remove(sent.get(i)); seen = Math.max(seen, times.get(i)); }
            List<Records.In> in = new ArrayList<>(); for (Records.In x : got) { seen = Math.max(seen, x.t); if (d.optLong(x.path, -1) >= x.t) continue; d.remove(x.path); in.add(x); }
            boolean clean = s.optBoolean("clean"); s.put("seen", seen).put("seq", since).put("fresh", true).put("last", h.clock()); s.remove("clocked"); s.remove("clean"); s.remove("cal"); if (r.optJSONObject("cal") != null) s.put("cal", r.getJSONObject("cal")); fixClock(s, skew); h.state(s);
            if (!in.isEmpty() || clean) h.take(in, clean); if (!sent.isEmpty()) h.sent(sent);
            return more && d.length() > 0 ? "again" : "ok";
        }
    }
    /** until this phone is in step. A word: ok, off, offline, signin, ... */
    static String run(Home h) { try { String w; int n = 0; do w = round(h); while (w.equals("again") && ++n < 200); return w; } catch (Cloud.Trouble e) { return e.word; } catch (IOException | JSONException | RuntimeException e) { return "server"; } }
}
