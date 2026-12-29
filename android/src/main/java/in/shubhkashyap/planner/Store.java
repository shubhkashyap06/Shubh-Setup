package in.shubhkashyap.planner;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.time.Instant;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** The plan on this phone: one file that the planner page, the widgets and the reminders share. It is the planner's own backup
 *  format, the same as on the laptop. Whoever changes it does it here, so that everyone else hears about it. */
final class Store implements Sync.Home {
    interface Change { void on(Plan p) throws JSONException; }
    /** the planner page, while it is open */
    interface Page { void plan(String text); void sync(String info); }

    static final ExecutorService WORK = Executors.newSingleThreadExecutor(), NET = Executors.newSingleThreadExecutor();
    static final Handler MAIN = new Handler(Looper.getMainLooper());
    private static Store one;
    static synchronized Store of(Context c) { if (one == null) one = new Store(c.getApplicationContext()); return one; }

    final Context app; final SharedPreferences set; Page page;
    private final File file, side;
    private JSONObject data, sync; private Map<String, String> base; private String word = "ok", trouble = "", calWord = ""; private boolean busy, asks, due, calBusy; private long tried;
    final Cloud cloud;

    private Store(Context c) {
        app = c; set = c.getSharedPreferences("app", 0); file = new File(c.getFilesDir(), "Shubh Planner.json"); side = new File(c.getFilesDir(), "sync.json");
        try { JSONObject d = new JSONObject(read(file)); data = d.optJSONObject("data") != null ? d.getJSONObject("data") : d; } catch (IOException | JSONException e) { data = new JSONObject(); if (file.length() > 0) file.renameTo(new File(c.getFilesDir(), "unreadable.json")); }
        try { sync = new JSONObject(read(side)); } catch (IOException | JSONException e) { sync = null; }
        if (sync != null) base = Records.texts(Records.cut(data));
        File acc = new File(c.getFilesDir(), "account.json"); cloud = new Cloud(new Cloud.Box() {
            @Override public String read() { try { return Store.read(acc); } catch (IOException e) { return null; } }
            @Override public void write(String s) { Store.write(acc, s); }
            @Override public long clock() { return System.currentTimeMillis(); } });
    }
    private static String read(File f) throws IOException { try (FileInputStream in = new FileInputStream(f)) { byte[] b = new byte[(int) f.length()]; int n = 0; while (n < b.length) { int k = in.read(b, n, b.length - n); if (k < 0) break; n += k; } return new String(b, 0, n, StandardCharsets.UTF_8); } }
    /** all or nothing: a full copy first, then it takes the place of the old one */
    private static void write(File f, String s) { File t = new File(f.getPath() + ".new"); try (FileOutputStream o = new FileOutputStream(t)) { o.write(s.getBytes(StandardCharsets.UTF_8)); o.getFD().sync(); } catch (IOException e) { Log.e("Planner", "not saved", e); return; } if (!t.renameTo(f)) Log.e("Planner", "not saved"); }

    /** what is in the plan now. Never change it: Store.change does that on a copy */
    synchronized Plan look() { return new Plan(data, System.currentTimeMillis()); }
    synchronized boolean empty() { return data.length() == 0; }
    synchronized String text() { return data.length() == 0 ? null : wrap(data); }
    private static String wrap(JSONObject d) { try { return new JSONObject().put("app", "ambitious-planner").put("v", 1).put("saved", Instant.now().toString()).put("data", d).toString(); } catch (JSONException e) { throw new IllegalStateException(e); } }

    /** a change made outside the page: by a widget, a reminder or a shared text */
    synchronized boolean change(Change c) {
        try { JSONObject d = new JSONObject(data.toString()); c.on(new Plan(d, System.currentTimeMillis())); keep(d, false); if (page != null) page.plan(wrap(d)); return true; } catch (JSONException e) { Log.e("Planner", "change", e); return false; }
    }
    synchronized boolean take(String text) { try { keep(inside(text), false); return true; } catch (JSONException e) { return false; } }
    private static JSONObject inside(String text) throws JSONException { JSONObject d = new JSONObject(text); return d.optJSONObject("data") != null ? d.getJSONObject("data") : d; }

    // ---- the page sends the whole plan after each change. In the same moment a widget or another device may have changed something
    // too, so every plan that goes to the page has a number, and only what is new since the one it knew goes in
    private final Map<Integer, String> given = new HashMap<>(); private int number; private String known;
    synchronized int give(String text) { given.put(++number, text); given.remove(number - 8); return number; }
    synchronized void first(String text) { given.clear(); number = 0; known = text; }
    synchronized void fromPage(int rev, String text) {
        try {
            String g = given.get(rev); if (g != null) { known = g; given.keySet().removeIf(k -> k <= rev); } JSONObject d = inside(text); Map<String, Records.Rec> now = Records.cut(d); Map<String, String> was = known == null ? new HashMap<>() : Records.texts(Records.cut(inside(known))); boolean alone = was.equals(Records.texts(Records.cut(data))); known = text;
            if (alone) { keep(d, false); return; }
            JSONObject c = new JSONObject(data.toString()); List<String> l = Records.changed(was, Records.texts(now)); l.sort((a, b) -> Records.depth(a) - Records.depth(b)); for (String p : l) { Records.Rec r = now.get(p); Records.put(c, p, r == null, r == null ? null : r.v, r == null ? 0 : r.i); } keep(c, false); if (page != null) page.plan(wrap(c));
        } catch (JSONException e) { Log.e("Planner", "page", e); }
    }
    private void keep(JSONObject d, boolean quiet) throws JSONException {
        data = d;
        if (sync != null) { Map<String, String> was = base; base = Records.texts(Records.cut(d)); if (!quiet) { List<String> l = Records.changed(was, base); if (!l.isEmpty()) { long t = Sync.time(sync, clock()); for (String p : l) sync.getJSONObject("dirty").put(p, t); write(side, sync.toString()); soon(700); } } }
        write(file, wrap(d)); App.changed(app);
    }

    // ---- sync
    @Override public synchronized JSONObject state() { try { return sync == null ? null : new JSONObject(sync.toString()); } catch (JSONException e) { return null; } }
    @Override public synchronized void state(JSONObject s) { boolean was = sync != null; sync = s; if (s == null) { base = null; side.delete(); } else { if (!was || base == null) base = Records.texts(Records.cut(data)); write(side, s.toString()); } }
    @Override public synchronized JSONObject plan() { return data; }
    @Override public synchronized void take(List<Records.In> in, boolean clean) {
        try {
            JSONObject d = clean ? new JSONObject() : new JSONObject(data.toString()); if (clean) { JSONObject p = Plan.obj(data, "profile"), q = new JSONObject(); if (p != null && p.has("sound")) q.put("sound", p.get("sound")); d.put("profile", q); }
            for (Records.In r : in) Records.put(d, r.path, r.gone, r.v, r.i); keep(d, true); if (page != null) page.plan(wrap(d));
        } catch (JSONException e) { Log.e("Planner", "take", e); }
    }
    @Override public long clock() { return System.currentTimeMillis(); }
    @Override public JSONObject ask(long since, JSONArray put) throws IOException, JSONException { return cloud.sync(since, put); }
    @Override public void sent(List<String> names) { for (String n : names) if (n.startsWith("items/")) due = true; }
    synchronized boolean syncing() { return sync != null; }
    /** what the page shows about it */
    synchronized String info() {
        try { JSONObject o = new JSONObject().put("on", sync != null).put("email", cloud.email()).put("word", sync != null && !cloud.signedIn() ? "signin" : busy ? "busy" : word).put("ask", asks); if (!trouble.isEmpty()) o.put("trouble", trouble); if (calBusy) o.put("calbusy", true);
            if (sync != null) { o.put("last", sync.optLong("last")).put("waiting", sync.getJSONObject("dirty").length()); JSONObject c = sync.optJSONObject("cal"); if (c != null) o.put("cal", calWord.isEmpty() ? c : new JSONObject(c.toString()).put("problem", calWord)); } return o.toString(); } catch (JSONException e) { return "{\"on\":false}"; }
    }
    private void tell() { Page p = page; if (p != null) p.sync(info()); }
    private final Runnable later = () -> NET.execute(this::now);
    void soon(long ms) { MAIN.removeCallbacks(later); MAIN.postDelayed(later, ms); }
    /** talks to the server, so never on the main thread */
    String now() {
        if (!syncing() || !cloud.signedIn()) return "off";
        synchronized (Sync.class) { busy = true; tell(); String w = Sync.run(this); if (w.equals("ok") && wantsCalendar()) { calendar(new JSONObject()); w = Sync.run(this); } busy = false; word = w; tell(); return w; }
    }
    private synchronized boolean wantsCalendar() { JSONObject c = sync == null ? null : sync.optJSONObject("cal"); long n = clock(); return c != null && !c.optString("problem").matches("signin|setup") && n - tried > 10000 && (due || n - Math.max(c.optLong("ran"), tried) > 300000); }
    private void calendar(JSONObject body) { due = false; tried = clock(); calBusy = true; tell(); try { cloud.calendar(body); calWord = ""; } catch (Cloud.Trouble e) { calWord = e.word.equals("offline") ? "" : e.word; } catch (IOException | JSONException e) { calWord = "server"; } calBusy = false; }

    // ---- what the page asks for
    /** the browser came back from Google */
    void arrive(String code) {
        NET.execute(() -> { trouble = ""; word = "busy"; tell();
            try {
                String k = cloud.finish(code); if (k == null) { word = "ok"; tell(); return; } if (!k.isEmpty()) { calendar(new JSONObject().put("token", k)); if (syncing()) { now(); return; } }
                synchronized (this) { if (sync != null && sync.optString("user").equals(cloud.user())) { NET.execute(this::now); return; } state(null); }
                boolean there = cloud.sync(0, new JSONArray()).optLong("seq") > 0; if (there && !Records.cut(data).keySet().stream().allMatch(x -> x.startsWith("profile/"))) { asks = true; word = "ok"; tell(); } else begin(!there);
            } catch (Cloud.Trouble e) { word = "ok"; if (e.word.equals("scope")) calWord = "scope"; else trouble = e.word; tell(); } catch (IOException | JSONException e) { word = "ok"; trouble = "server"; tell(); } });
    }
    void begin(boolean mine) { NET.execute(() -> { asks = false; trouble = ""; try { synchronized (this) { state(Sync.begin(cloud.user(), data, mine)); } } catch (JSONException e) { return; } now(); App.periodic(app); }); }
    void calendarNow(JSONObject body) { NET.execute(() -> { calendar(body); now(); }); }
    void signOut() { NET.execute(() -> { asks = false; trouble = ""; state(null); word = "ok"; tell(); cloud.signOut(); App.periodic(app); }); }
    void leave() { NET.execute(() -> { try { cloud.leave(); } catch (IOException e) { trouble = "leave"; tell(); trouble = ""; return; } state(null); word = "ok"; tell(); App.periodic(app); }); }
}
