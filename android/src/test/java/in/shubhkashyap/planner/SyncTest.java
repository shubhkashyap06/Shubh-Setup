package in.shubhkashyap.planner;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotEquals;
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertTrue;
import static org.junit.Assume.assumeTrue;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.net.HttpURLConnection;
import java.net.URI;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Random;
import java.util.TreeMap;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.annotation.Config;

/** The phone's sync against a real or stand-in Supabase: CLOUD=http://localhost:8080 CLOUD_KEY=sb_publishable_test gradle test
 *  (node serve.mjs in ../planner runs one). With NODE set, the web planner's own engine works on the same plan at the same time. */
@RunWith(RobolectricTestRunner.class) @Config(sdk = 34, manifest = Config.NONE)
public class SyncTest {
    private static final String CLOUD = System.getenv("CLOUD"), KEY = System.getenv("CLOUD_KEY"), PROVIDER = System.getenv("CLOUD_PROVIDER"), PEER = System.getenv("PEER"); private static int person; private static long time = System.currentTimeMillis();

    private static JSONObject blank() throws JSONException { return new JSONObject("{\"profile\":{},\"items\":[],\"water\":{},\"habits\":[],\"goals\":[],\"focus\":{\"sessions\":[],\"active\":null},\"journal\":{},\"workout\":{\"exercises\":[],\"plans\":[],\"week\":{},\"dates\":{},\"rests\":{},\"sessions\":[],\"timer\":null}}"); }
    private static Map<String, String> texts(JSONObject p) { return new TreeMap<>(Records.texts(Records.cut(p))); }
    interface Change { void on(JSONObject p) throws JSONException; }

    /** what Store does on the phone, in a few lines */
    private static final class Phone implements Sync.Home {
        JSONObject st, plan; Map<String, String> base; boolean on = true; long skew; String box; int calls; final Cloud cloud; final List<String> went = new ArrayList<>();
        Phone() throws JSONException { this(null); }
        Phone(String was) throws JSONException {
            box = was; plan = blank(); cloud = new Cloud(new Cloud.Box() { @Override public String read() { return box; } @Override public void write(String s) { box = s; } @Override public long clock() { return System.currentTimeMillis(); } });
            cloud.at(new JSONObject().put("url", CLOUD).put("key", KEY).put("provider", PROVIDER == null ? "google" : PROVIDER));
        }
        @Override public JSONObject state() { try { return st == null ? null : new JSONObject(st.toString()); } catch (JSONException e) { throw new IllegalStateException(e); } }
        @Override public void state(JSONObject s) { st = s; if (s == null) base = null; else if (base == null) base = Records.texts(Records.cut(plan)); }
        @Override public JSONObject plan() { return plan; }
        @Override public void take(List<Records.In> in, boolean clean) { try { plan = clean ? blank() : new JSONObject(plan.toString()); } catch (JSONException e) { throw new IllegalStateException(e); } for (Records.In r : in) Records.put(plan, r.path, r.gone, r.v, r.i); base = Records.texts(Records.cut(plan)); }
        @Override public JSONObject ask(long since, JSONArray put) throws IOException, JSONException { calls++; if (!on) throw new Cloud.Trouble("offline", 0); return cloud.sync(since, put); }
        @Override public void sent(List<String> names) { went.addAll(names); }
        @Override public long clock() { return time + skew; }
        void change(Change c) throws JSONException { time += 5; JSONObject d = new JSONObject(plan.toString()); c.on(d); plan = d; Map<String, String> was = base; base = Records.texts(Records.cut(d)); if (st == null) return; List<String> l = Records.changed(was, base); if (l.isEmpty()) return; long t = Sync.time(st, clock()); for (String p : l) st.getJSONObject("dirty").put(p, t); }
        void signIn(String who) throws Exception { String code = SyncTest.google(cloud.page(false), who); assertEquals("", cloud.finish(code)); }
        String start(String who, boolean mine) throws Exception { signIn(who); base = null; state(Sync.begin(cloud.user(), plan, mine)); return go(); }
        String go() { return Sync.run(this); }
    }
    /** follows the pages the way a browser does */
    static String google(String page, String who) throws IOException {
        String at = page + "&login_hint=" + who; for (int n = 0; n < 8 && !at.startsWith(Cloud.BACK); n++) { HttpURLConnection c = (HttpURLConnection) new URL(at).openConnection(); c.setInstanceFollowRedirects(false); String l = c.getHeaderField("location"); c.disconnect(); at = l == null ? "" : l.startsWith("/") ? CLOUD + l : l; }
        assertTrue(at, at.startsWith(Cloud.BACK + "?")); for (String p : URI.create(at).getQuery().split("&")) if (p.startsWith("code=")) return p.substring(5); return null;
    }
    private static String who() { return "phone" + ++person + "-" + time + "@example.com"; }
    private static JSONObject item(String id, String title) throws JSONException { return new JSONObject().put("id", id).put("title", title).put("date", "2027-01-05").put("time", 540).put("done", false); }
    private static JSONArray items(JSONObject p) { return p.optJSONArray("items"); }

    @Test public void twoPhones() throws Exception {
        assumeTrue(CLOUD != null); time = System.currentTimeMillis(); String w = who(); Phone a = new Phone(), b = new Phone(); items(a.plan).put(item("a", "Gym").put("repeat", new JSONObject().put("freq", "day")).put("doneOn", new JSONObject())); assertEquals("ok", a.start(w, true)); assertEquals("ok", b.start(w, false)); assertEquals(texts(a.plan), texts(b.plan)); assertEquals(1, items(b.plan).length());
        a.change(p -> items(p).getJSONObject(0).put("title", "Gym with Sam")); b.change(p -> { new Plan(p, time).tick("a", 20820); new Plan(p, time).drink(250); }); a.go(); b.go(); a.go(); assertEquals(texts(a.plan), texts(b.plan)); assertEquals("Gym with Sam", items(b.plan).getJSONObject(0).getString("title")); assertEquals(1, items(a.plan).getJSONObject(0).getJSONObject("doneOn").length()); assertTrue(a.went.contains("items/a"));
        a.change(p -> items(p).getJSONObject(0).put("title", "older")); b.change(p -> items(p).getJSONObject(0).put("title", "newer")); b.go(); a.go(); b.go(); assertEquals("newer", items(a.plan).getJSONObject(0).getString("title")); int n = a.calls; a.go(); assertEquals(n + 1, a.calls); assertEquals(0, a.st.getJSONObject("dirty").length());
        a.on = false; a.change(p -> items(p).put(item("b", "Offline"))); assertEquals("offline", a.go()); assertEquals(1, a.st.getJSONObject("dirty").length()); a.on = true; assertEquals("ok", a.go()); b.go(); assertEquals(2, items(b.plan).length());
        Phone c = new Phone(); items(c.plan).put(item("c", "Mine")); assertEquals("ok", c.start(w, true)); assertEquals(3, items(c.plan).length()); a.go(); assertEquals(texts(a.plan), texts(c.plan));
    }
    @Test public void wrongClocks() throws Exception {
        assumeTrue(CLOUD != null); time = System.currentTimeMillis(); String w = who(); Phone a = new Phone(), b = new Phone(); a.skew = 3 * 86400000L; b.skew = -5 * 3600000L; items(a.plan).put(item("a", "One")); assertEquals("ok", a.start(w, true)); assertEquals("ok", b.start(w, false));
        a.change(p -> items(p).getJSONObject(0).put("title", "first")); b.change(p -> items(p).getJSONObject(0).put("title", "second")); a.go(); b.go(); a.go(); assertEquals("second", items(a.plan).getJSONObject(0).getString("title"));
        Phone c = new Phone(); c.start(w, false); c.skew = 900000; c.change(p -> items(p).getJSONObject(0).put("title", "third")); assertEquals("ok", c.go()); a.go(); assertEquals("third", items(a.plan).getJSONObject(0).getString("title"));
    }
    @Test public void keysAndLeaving() throws Exception {
        assumeTrue(CLOUD != null); time = System.currentTimeMillis(); String w = who(); Phone a = new Phone(), b = new Phone(); items(a.plan).put(item("a", "Stays")); a.start(w, true); b.start(w, false); assertEquals(w, a.cloud.email());
        JSONObject o = new JSONObject(a.box); String old = o.getJSONObject("me").getString("rt"); o.getJSONObject("me").put("exp", 0); a.box = o.toString(); Phone a2 = again(a); assertEquals("ok", a2.go()); assertNotEquals(old, new JSONObject(a2.box).getJSONObject("me").getString("rt"));
        o = new JSONObject(a2.box); o.getJSONObject("me").put("exp", 0).put("rt", "nonsense"); a2.box = o.toString(); Phone a3 = again(a2); assertEquals("signin", a3.go()); assertFalse(a3.cloud.signedIn()); a3.change(p -> items(p).getJSONObject(0).put("title", "While signed out")); assertEquals("signin", a3.go()); a3.signIn(w); assertEquals("ok", a3.go()); b.go(); assertEquals("While signed out", items(b.plan).getJSONObject(0).getString("title"));
        String key = google(b.cloud.page(true), w); assertEquals("google-lasting-key", b.cloud.finish(key)); assertNull(b.cloud.finish("again")); a3.cloud.leave(); assertFalse(a3.cloud.signedIn()); Phone c = new Phone(); c.signIn(w); assertEquals(0, c.cloud.sync(0, new JSONArray()).getLong("seq")); try { c.cloud.sync(0, new JSONArray().put(new JSONArray().put("items/x"))); assertTrue("refused", false); } catch (Cloud.Trouble e) { assertEquals("refused", e.word); }
    }
    /** the app was closed and opened again */
    private static Phone again(Phone p) throws JSONException { JSONObject st = p.st, plan = p.plan; Phone q = new Phone(p.box); q.plan = plan; q.base = Records.texts(Records.cut(plan)); q.st = st; return q; }

    /** the web planner's engine, in a process of its own (planner/tests/peer.mjs) */
    private static final class Web implements AutoCloseable {
        final Process p; final Writer to; final BufferedReader from;
        Web(String who) throws Exception { ProcessBuilder b = new ProcessBuilder("node", PEER, CLOUD, KEY, PROVIDER == null ? "google" : PROVIDER, who); b.redirectError(ProcessBuilder.Redirect.INHERIT); p = b.start(); to = new OutputStreamWriter(p.getOutputStream(), StandardCharsets.UTF_8); from = new BufferedReader(new InputStreamReader(p.getInputStream(), StandardCharsets.UTF_8)); }
        String say(String... w) throws IOException { JSONArray a = new JSONArray(); for (String x : w) a.put(x); to.write(a + "\n"); to.flush(); String r = from.readLine(); if (r == null) throw new IOException("the web engine ended"); return r; }
        @Override public void close() throws Exception { to.close(); p.waitFor(); }
    }
    @Test public void withTheWebPlanner() throws Exception {
        assumeTrue(CLOUD != null && PEER != null); time = System.currentTimeMillis(); String w = who(); Phone a = new Phone(); Random r = new Random(5); items(a.plan).put(item("start", "Start \"quoted\" / नमस्ते 🙂 \u2028")); a.plan.getJSONObject("profile").put("name", "Shubh").put("glass", new JSONObject().put("ml", 250).put("oz", 8.5)); assertEquals("ok", a.start(w, true));
        try (Web web = new Web(w)) {
            assertEquals("ok", web.say("start", "clean")); int id = 0;
            for (int i = 0; i < 260; i++) {
                time = Math.max(time + 3, System.currentTimeMillis()); int k = r.nextInt(8), n = ++id, y = 20820 + r.nextInt(9);
                if (r.nextBoolean()) a.change(p -> { Plan q = new Plan(p, time); JSONArray l = items(p); JSONObject x = l.length() == 0 ? null : l.getJSONObject(r.nextInt(l.length()));
                    switch (k) { case 0: l.put(item("j" + n, "Java " + n).put("dur", 45)); break; case 1: l.put(item("j" + n, "Daily " + n).put("repeat", new JSONObject().put("freq", "week").put("days", new JSONArray().put(1).put(3)))); break; case 2: if (x != null) x.put("title", x.getString("title") + "."); break; case 3: if (x != null) q.tick(x.getString("id"), y); break; case 4: q.drink(250); break; case 5: q.setMood(1 + r.nextInt(5)); break; case 6: q.startFocus(25); break; default: if (l.length() > 5) l.remove(r.nextInt(l.length())); } });
                else web.say("change", String.valueOf(k), String.valueOf(n)); if (r.nextInt(4) == 0) a.go(); if (r.nextInt(4) == 0) web.say("go");
            }
            for (int i = 0; i < 2; i++) { assertEquals("ok", a.go()); assertEquals("ok", web.say("go")); } assertEquals("ok", a.go());
            JSONObject theirs = new JSONObject(web.say("plan")); assertEquals(texts(a.plan), texts(theirs)); assertTrue(items(a.plan).length() > 5); assertEquals("8.5", String.valueOf(a.plan.getJSONObject("profile").getJSONObject("glass").get("oz")));
        }
    }
}
