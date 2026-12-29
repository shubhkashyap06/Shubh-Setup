package in.shubhkashyap.planner;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.Base64;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** The person's account in Supabase, the same way as planner/js/account.js: signing in with Google happens in the browser, which
 *  comes back with a code that only this phone can use (PKCE). What it needs to remember lies in one small file. */
final class Cloud {
    static final class Trouble extends IOException { final String word; final long now; Trouble(String word, long now) { super(word); this.word = word; this.now = now; } }
    /** where the account is kept */
    interface Box { String read(); void write(String s); long clock(); }

    static final String BACK = "shubhplanner://signin", SCOPES = "https://www.googleapis.com/auth/calendar.events https://www.googleapis.com/auth/calendar.app.created";
    private static final Base64.Encoder TO = Base64.getUrlEncoder().withoutPadding();
    private final Box box; private JSONObject o;                      // { cloud: { url, key, provider }, me: { user, email, at, rt, exp }, signin: { proof, calendar } }
    Cloud(Box b) { box = b; try { String s = b.read(); o = s == null ? new JSONObject() : new JSONObject(s); } catch (JSONException e) { o = new JSONObject(); } }

    private synchronized JSONObject get(String k) { return o.optJSONObject(k); }
    private synchronized void set(String k, JSONObject v) { try { o.put(k, v); } catch (JSONException e) { return; } if (v == null) o.remove(k); box.write(o.toString()); }
    boolean known() { return get("cloud") != null; }
    boolean signedIn() { return get("me") != null; }
    String user() { JSONObject m = get("me"); return m == null ? "" : m.optString("user"); }
    String email() { JSONObject m = get("me"); return m == null ? "" : m.optString("email"); }
    /** the page says which Supabase project it is. Another one means a new start */
    void at(JSONObject c) { JSONObject was = get("cloud"); if (was != null && was.optString("url").equals(c.optString("url")) && was.optString("key").equals(c.optString("key"))) return; if (was != null && !was.optString("url").equals(c.optString("url"))) set("me", null); set("cloud", c); }

    // ---- requests
    private static byte[] utf(String s) { return s.getBytes(StandardCharsets.UTF_8); }
    private static final class Answer { int code; JSONObject j; }
    private Answer send(String path, JSONObject body, String token) throws IOException {
        JSONObject c = get("cloud"); if (c == null) throw new Trouble("setup", 0); HttpURLConnection h = null; Answer a = new Answer(); String text;
        try {
            h = (HttpURLConnection) new URL(c.optString("url") + path).openConnection(); h.setConnectTimeout(8000); h.setReadTimeout(path.startsWith("/functions") ? 60000 : 15000); h.setRequestMethod("POST"); h.setDoOutput(true); h.setUseCaches(false); h.setRequestProperty("content-type", "application/json"); h.setRequestProperty("apikey", c.optString("key")); if (token != null) h.setRequestProperty("authorization", "Bearer " + token);
            byte[] b = utf(body.toString()); h.setFixedLengthStreamingMode(b.length); h.getOutputStream().write(b); a.code = h.getResponseCode();
            InputStream in = a.code < 400 ? h.getInputStream() : h.getErrorStream(); ByteArrayOutputStream o = new ByteArrayOutputStream(); if (in != null) { byte[] q = new byte[16384]; for (int n; (n = in.read(q)) > 0; ) o.write(q, 0, n); } text = new String(o.toByteArray(), StandardCharsets.UTF_8);
        } catch (IOException e) { throw new Trouble("offline", 0); } finally { if (h != null) h.disconnect(); }
        try { a.j = new JSONObject(text); } catch (JSONException e) { /* some answers are empty */ } return a;
    }
    private String keep(JSONObject s) { try { JSONObject u = s.optJSONObject("user"), m = new JSONObject(); m.put("user", u == null ? user() : u.optString("id")).put("email", u == null ? email() : u.optString("email")).put("at", s.getString("access_token")).put("rt", s.getString("refresh_token")).put("exp", box.clock() + s.optLong("expires_in", 3600) * 1000); set("me", m); return m.getString("at"); } catch (JSONException e) { return null; } }
    /** a key that is good for at least another minute */
    private synchronized String token(boolean fresh) throws IOException {
        JSONObject m = get("me"); if (m == null) throw new Trouble("signin", 0); if (!fresh && m.optLong("exp") - box.clock() > 60000) return m.optString("at"); Answer a;
        try { a = send("/auth/v1/token?grant_type=refresh_token", new JSONObject().put("refresh_token", m.optString("rt")), null); } catch (JSONException e) { throw new Trouble("server", 0); }
        if (a.code == 200 && a.j != null) return keep(a.j); if (a.code >= 400 && a.code < 500 && a.code != 429) { set("me", null); throw new Trouble("signin", 0); } throw new Trouble("server", 0);
    }
    private Answer withKey(String path, JSONObject body) throws IOException { Answer a = send(path, body, token(false)); if (a.code == 401) a = send(path, body, token(true)); if (a.code == 401 || a.code == 403) throw new Trouble("signin", 0); return a; }

    // ---- signing in
    private static String url(String s) { try { return URLEncoder.encode(s, "UTF-8"); } catch (IOException e) { throw new IllegalStateException(e); } }
    /** the address of Google's page. calendar: also ask for the calendar */
    String page(boolean calendar) throws JSONException, GeneralSecurityException {
        JSONObject c = get("cloud"); if (c == null) return null; byte[] r = new byte[32]; new SecureRandom().nextBytes(r); String proof = TO.encodeToString(r), hash = TO.encodeToString(MessageDigest.getInstance("SHA-256").digest(utf(proof))); set("signin", new JSONObject().put("proof", proof).put("calendar", calendar));
        return c.optString("url") + "/auth/v1/authorize?provider=" + url(c.optString("provider", "google")) + "&redirect_to=" + url(BACK) + "&code_challenge=" + hash + "&code_challenge_method=s256" + (calendar ? "&scopes=" + url(SCOPES) + "&access_type=offline&prompt=consent&include_granted_scopes=true" + (email().isEmpty() ? "" : "&login_hint=" + url(email())) : "&prompt=select_account");
    }
    /** back from Google with a code. Answers "" after signing in, or Google's lasting key when the calendar was asked for */
    String finish(String code) throws IOException {
        JSONObject w = get("signin"); set("signin", null); if (w == null || code == null) return null; Answer a;
        try { a = send("/auth/v1/token?grant_type=pkce", new JSONObject().put("auth_code", code).put("code_verifier", w.optString("proof")), null); } catch (JSONException e) { throw new Trouble("google", 0); }
        if (a.code != 200 || a.j == null || !a.j.has("access_token")) throw new Trouble("google", 0); boolean had = signedIn(); JSONObject u = a.j.optJSONObject("user");
        if (!w.optBoolean("calendar")) { keep(a.j); return ""; } if (had && u != null && !u.optString("id").equals(user())) try { send("/auth/v1/logout?scope=local", new JSONObject(), a.j.optString("access_token")); } catch (IOException e) { /* it runs out by itself */ } else keep(a.j); // another Google account may bring the calendar
        String k = a.j.optString("provider_refresh_token"); if (k.isEmpty()) throw new Trouble("scope", 0); return k;
    }
    void signOut() { JSONObject m = get("me"); set("me", null); if (m != null) try { send("/auth/v1/logout?scope=local", new JSONObject(), m.optString("at")); } catch (IOException e) { /* it runs out by itself */ } }

    // ---- the planner's own functions
    JSONObject sync(long since, JSONArray put) throws IOException, JSONException {
        Answer a = withKey("/rest/v1/rpc/planner_sync", new JSONObject().put("since", since).put("put", put)); if (a.code == 404) throw new Trouble("nostore", 0); if (a.code != 200 || a.j == null) throw new Trouble("server", 0);
        if (a.j.has("error")) throw new Trouble(a.j.getString("error"), a.j.optLong("now")); return a.j;
    }
    /** true when something in the plan changed */
    boolean calendar(JSONObject body) throws IOException, JSONException {
        Answer a = withKey("/functions/v1/calendar", body.put("zone", java.time.ZoneId.systemDefault().getId())); if (a.code == 404) throw new Trouble("setup", 0); if (a.j == null) throw new Trouble("server", 0); if (a.j.has("error")) throw new Trouble(a.j.getString("error"), 0); return a.j.optInt("changes") > 0;
    }
    void leave() throws IOException { Answer a = withKey("/rest/v1/rpc/planner_leave", new JSONObject()); if (a.code >= 300) throw new Trouble("server", 0); set("me", null); }
}
