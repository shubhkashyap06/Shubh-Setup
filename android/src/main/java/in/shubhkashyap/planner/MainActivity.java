package in.shubhkashyap.planner;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.appwidget.AppWidgetManager;
import android.content.ActivityNotFoundException;
import android.content.ComponentName;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Insets;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.webkit.JavascriptInterface;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.window.OnBackInvokedDispatcher;
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import org.json.JSONException;
import org.json.JSONObject;

/** The planner page in a window of its own. The page is inside the app (assets/planner); its plan lives in Store, which the widgets
 *  and the reminders share. What the two say to each other stands in planner/js/host.js. */
public final class MainActivity extends Activity implements Store.Page {
    private static final String HOST = "planner.example", HOME = "https://" + HOST + "/";     // not a real site: answered from inside the app
    private static final int FILE = 1, SAVE = 2, ASK = 3;
    private Store store; private WebView web; private FrameLayout box; private boolean ready; private volatile String view = "", given = ""; private ValueCallback<Uri[]> picking; private String saving;
    private long lastSync, lively; private int fails;

    @SuppressLint({"SetJavaScriptEnabled", "AddJavascriptInterface"})
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b); store = Store.of(this); if (b == null) read(getIntent()); // when Android brings the app back, what opened it then is long done
        web = new WebView(this); web.setBackgroundColor(0xff05070b); WebSettings s = web.getSettings(); s.setJavaScriptEnabled(true); s.setDomStorageEnabled(true); s.setTextZoom(100); s.setAllowFileAccess(false); s.setAllowContentAccess(false); s.setGeolocationEnabled(false); s.setSupportMultipleWindows(false);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER); web.addJavascriptInterface(new Bridge(), "ShubhApp"); web.setWebViewClient(new Pages()); web.setWebChromeClient(new Files());
        if ((getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0) WebView.setWebContentsDebuggingEnabled(true);
        box = new FrameLayout(this); box.setBackgroundColor(0xff05070b); box.addView(web, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT)); setContentView(box);
        if (Build.VERSION.SDK_INT >= 30) { getWindow().setDecorFitsSystemWindows(false); box.setOnApplyWindowInsetsListener((v, i) -> { insets(i); return WindowInsets.CONSUMED; }); }
        if (Build.VERSION.SDK_INT >= 33) getOnBackInvokedDispatcher().registerOnBackInvokedCallback(OnBackInvokedDispatcher.PRIORITY_DEFAULT, this::back);
        web.loadUrl(HOME); Remind.channels(this); App.periodic(this);
    }
    private volatile int top, bottom;
    /** the page fills the whole screen and leaves room for the bars itself. The keyboard pushes it up */
    private void insets(WindowInsets w) {
        if (web == null) return; Insets i = w.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout()), k = w.getInsets(WindowInsets.Type.ime()); float d = getResources().getDisplayMetrics().density; top = Math.round(i.top / d); bottom = k.bottom > 0 ? 0 : Math.round(i.bottom / d);
        FrameLayout.LayoutParams p = (FrameLayout.LayoutParams) web.getLayoutParams(); if (p.bottomMargin != k.bottom || p.leftMargin != i.left || p.rightMargin != i.right) { p.bottomMargin = k.bottom; p.leftMargin = i.left; p.rightMargin = i.right; web.setLayoutParams(p); } room();
    }
    private String margins() { return "document.documentElement.style.setProperty('--top','" + top + "px');document.documentElement.style.setProperty('--foot','" + bottom + "px')"; }
    private void room() { if (ready) js(margins()); }

    // ---- what opened it: the icon, a widget, a shared text or a sync link
    private void read(Intent i) {
        if (i == null) return; Uri u = i.getData(); view = "";
        if (Intent.ACTION_SEND.equals(i.getAction())) { String t = i.getStringExtra(Intent.EXTRA_TEXT), h = i.getStringExtra(Intent.EXTRA_SUBJECT); if (h != null && (t == null || !t.contains(h))) t = h + (t == null ? "" : " " + t); if (t != null) view = "type " + t.replaceAll("\\s+", " ").trim(); }
        else if (u != null && "view".equals(u.getScheme())) { view = u.getSchemeSpecificPart(); }
        else if (u != null && "shubhplanner".equals(u.getScheme()) && (i.getFlags() & Intent.FLAG_ACTIVITY_LAUNCHED_FROM_HISTORY) == 0) { view = "settings"; if (u.getQueryParameter("code") != null) store.arrive(u.getQueryParameter("code")); }
        if (view.equals("water")) view = "today"; if (view.equals("month")) view = "week";
    }
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); setIntent(i); read(i); if (!ready) return; if (!view.isEmpty()) say("view", view); }

    // ---- between the page and the app
    private void js(String s) { if (web != null) web.evaluateJavascript(s, null); }
    private void say(String kind, String text) { Store.MAIN.post(() -> { if (ready) js("window.ShubhOn&&ShubhOn(" + JSONObject.quote(kind + ":" + text).replace("\u2028", "\\u2028").replace("\u2029", "\\u2029") + ")"); }); }
    @Override public void plan(String text) { say("plan", (Remind.on(this) ? "1" : "0") + store.give(text) + ":" + text); }
    @Override public void sync(String info) { say("sync", info); }
    private final class Bridge {
        /** what the page needs before it starts */
        @JavascriptInterface public String first() { try { String t = store.text(); store.first(t); return new JSONObject().put("plan", t == null ? JSONObject.NULL : t).put("remind", Remind.on(MainActivity.this)).put("view", given = view).put("water", Remind.water(MainActivity.this)).put("look", store.set.getString("look", "auto")).put("pin", AppWidgetManager.getInstance(MainActivity.this).isRequestPinAppWidgetSupported()).put("sync", new JSONObject(store.info())).toString(); } catch (JSONException e) { return "{}"; } }
        @JavascriptInterface public void send(String m) { int i = m.indexOf(':'); String k = i < 0 ? m : m.substring(0, i), v = i < 0 ? "" : m.substring(i + 1); if (k.equals("save")) { lively = System.currentTimeMillis(); int c = v.indexOf(':'); store.fromPage(Integer.parseInt(v.substring(0, c)), v.substring(c + 1)); if (!asked && v.contains("\"time\":") && !v.matches("(?s).*\"items\":\\s*\\[\\s*\\].*")) Store.MAIN.post(MainActivity.this::askOnce); } else Store.MAIN.post(() -> hear(k, v)); }
    }
    private void hear(String k, String v) {
        switch (k) {
            case "ready": ready = true; room(); sync(store.info()); if (!view.equals(given)) say("view", view); if (view.startsWith("type ") || view.equals("type")) keyboard(); break;
            case "remind": store.set.edit().putBoolean("remind", v.equals("1")).apply(); if (v.equals("1")) allow(); App.changed(this); break;
            case "note": Remind.post(this, "note", 0, "focus", v, "", Ink.HAPPY, "today", null); break;
            case "water": store.set.edit().putInt("water", Integer.parseInt(v)).putLong("drank", System.currentTimeMillis()).apply(); if (!v.equals("0")) allow(); App.changed(this); break;
            case "look": store.set.edit().putString("look", v).apply(); App.changed(this); break;
            case "widget": for (Class<?> w : Widgets.ALL) if (w.getName().endsWith("$" + v)) AppWidgetManager.getInstance(this).requestPinAppWidget(new ComponentName(this, w), null, null); break;
            case "exit": moveTaskToBack(true); break;
            case "file": try { JSONObject o = new JSONObject(v); saving = o.getString("text"); startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType(o.optString("type", "application/json")).putExtra(Intent.EXTRA_TITLE, o.optString("name", "planner.json")), SAVE); } catch (JSONException | ActivityNotFoundException e) { saving = null; } break;
            case "sync": try { JSONObject o = new JSONObject(v); String c = o.optString("calendar");
                if (o.optBoolean("signin")) google(false); else if (c.equals("connect")) google(true); else if (c.equals("leave")) store.calendarNow(new JSONObject().put("leave", true)); else if (c.endsWith("days")) store.calendarNow(new JSONObject().put("days", c.equals("days"))); else if (c.equals("now")) store.calendarNow(new JSONObject());
                else if (o.has("mine")) store.begin(o.optBoolean("mine")); else if (o.optBoolean("out")) store.signOut(); else if (o.optBoolean("leave")) store.leave(); else store.soon(0); } catch (JSONException e) { /* nothing */ } break;
            case "cloud": try { store.cloud.at(new JSONObject(v)); } catch (JSONException e) { /* nothing */ } break;
            default: break;
        }
    }
    /** Google's page opens in the browser, in a tab that closes by itself */
    private void google(boolean calendar) {
        try { String a = store.cloud.page(calendar); if (a == null) return; Bundle b = new Bundle(); b.putBinder("android.support.customtabs.extra.SESSION", null); startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(a)).putExtras(b)); } catch (JSONException | GeneralSecurityException | ActivityNotFoundException e) { say("sync", "{\"on\":false,\"trouble\":\"google\"}"); }
    }
    private void keyboard() { web.requestFocus(); if (Build.VERSION.SDK_INT >= 30) web.postDelayed(() -> { WindowInsets i = web.getRootWindowInsets(); if (web.getWindowInsetsController() != null && i != null) web.getWindowInsetsController().show(WindowInsets.Type.ime()); }, 250); }
    private boolean asked;
    /** once, when the first plan with a time is there */
    private void askOnce() { if (asked || !Remind.on(this) || store.set.getBoolean("asked", false)) { asked = true; return; } asked = true; store.set.edit().putBoolean("asked", true).apply(); allow(); }
    private void allow() { if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS}, ASK); }
    @Override public void onRequestPermissionsResult(int code, String[] p, int[] r) { if (code == ASK && r.length > 0 && r[0] != PackageManager.PERMISSION_GRANTED) { store.set.edit().putBoolean("remind", false).putInt("water", 0).apply(); String t = store.text(); if (t != null) plan(t); say("water", "0"); } App.changed(this); }

    // ---- sync while it is on the screen: at once after a change, and now and then
    private final Runnable beat = new Runnable() { @Override public void run() {
        long now = System.currentTimeMillis(), gap = fails > 0 ? Math.min(300000, 5000L << Math.min(6, fails)) : now - lively < 120000 ? 8000 : 25000;
        if (store.syncing() && now - lastSync > gap) { lastSync = now; Store.NET.execute(() -> { String w = store.now(); fails = w.equals("ok") || w.equals("off") ? 0 : fails + 1; }); } Store.MAIN.postDelayed(this, 2000);
    } };
    @Override protected void onStart() { super.onStart(); store.page = this; fails = 0; lastSync = 0; Store.MAIN.post(beat); if (ready) { String t = store.text(); if (t != null) plan(t); } }
    @Override protected void onStop() { super.onStop(); Store.MAIN.removeCallbacks(beat); if (store.page == this) store.page = null; App.soon(this); }
    @Override protected void onDestroy() { super.onDestroy(); ready = false; box.removeAllViews(); if (web != null) web.destroy(); web = null; }
    private static final long[] gone = new long[3];
    /** the web engine of this phone does not run. The widgets and reminders go on without it */
    private void trouble() {
        box.removeAllViews(); web.destroy(); web = null; int p = Math.round(28 * getResources().getDisplayMetrics().density); TextView t = new TextView(this); t.setTextColor(0xffffffff); t.setTextSize(17); t.setGravity(Gravity.CENTER); t.setPadding(p, p, p, p);
        t.setText("The planner cannot open because Android System WebView keeps closing.\n\nUpdate it in the Play Store, then tap here. Your plans and widgets are fine."); t.setOnClickListener(v -> { java.util.Arrays.fill(gone, 0); recreate(); }); box.addView(t, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
    }
    private void back() { if (ready) say("back", ""); else moveTaskToBack(true); }
    @SuppressLint("GestureBackNavigation") @Override public void onBackPressed() { back(); }

    // ---- files
    private final class Files extends WebChromeClient {
        @Override public boolean onShowFileChooser(WebView w, ValueCallback<Uri[]> to, FileChooserParams p) { if (picking != null) picking.onReceiveValue(null); picking = to; try { startActivityForResult(new Intent(Intent.ACTION_GET_CONTENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), FILE); return true; } catch (ActivityNotFoundException e) { picking = null; return false; } }
    }
    @Override protected void onActivityResult(int code, int result, Intent i) {
        Uri u = result == RESULT_OK && i != null ? i.getData() : null; if (code == FILE && picking != null) { picking.onReceiveValue(u == null ? null : new Uri[]{u}); picking = null; }
        if (code == SAVE) { String t = saving; saving = null; if (u != null && t != null) Store.WORK.execute(() -> { try (OutputStream o = getContentResolver().openOutputStream(u, "wt")) { if (o != null) o.write(t.getBytes(StandardCharsets.UTF_8)); } catch (IOException e) { /* the file is not there: the person sees that */ } }); }
    }

    /** answers for the page from inside the app. Everything else opens in the browser */
    private final class Pages extends WebViewClient {
        private WebResourceResponse none() { return new WebResourceResponse("text/plain", "utf-8", 404, "Not found", null, new ByteArrayInputStream(new byte[0])); }
        @Override public WebResourceResponse shouldInterceptRequest(WebView w, WebResourceRequest r) {
            Uri u = r.getUrl(); if (!HOST.equals(u.getHost())) return none(); String p = u.getPath() == null || u.getPath().equals("/") ? "/index.html" : u.getPath(); if (p.contains("..")) return none();
            try {
                InputStream in = getAssets().open("planner" + p); String t = p.endsWith(".html") ? "text/html" : p.endsWith(".js") ? "text/javascript" : p.endsWith(".css") ? "text/css" : p.endsWith(".webp") ? "image/webp" : p.endsWith(".jpg") ? "image/jpeg" : p.endsWith(".png") ? "image/png" : p.endsWith(".woff2") ? "font/woff2" : "application/octet-stream";
                if (p.equals("/index.html")) { byte[] b = new byte[in.available()]; int n = 0; while (n < b.length) { int k = in.read(b, n, b.length - n); if (k < 0) break; n += k; } String s = new String(b, 0, n, StandardCharsets.UTF_8).replace("<link rel=\"stylesheet\"", "<script>" + margins() + ";window.ShubhHost={name:'android',first:JSON.parse(ShubhApp.first()),send:function(t){ShubhApp.send(t)},on:function(f){window.ShubhOn=f}}</script>\n<link rel=\"stylesheet\""); in = new ByteArrayInputStream(s.getBytes(StandardCharsets.UTF_8)); }
                return new WebResourceResponse(t, t.startsWith("text") ? "utf-8" : null, in);
            } catch (IOException e) { return none(); }
        }
        @Override public boolean shouldOverrideUrlLoading(WebView w, WebResourceRequest r) { Uri u = r.getUrl(); if (HOST.equals(u.getHost())) return false; if ("https".equals(u.getScheme()) || "http".equals(u.getScheme()) || "mailto".equals(u.getScheme()) || "tel".equals(u.getScheme())) try { startActivity(new Intent(Intent.ACTION_VIEW, u)); } catch (ActivityNotFoundException e) { /* no app for it */ } return true; }
        /** Android closed the page's engine, mostly to save memory: open the page again. If that happens all the time, say so instead */
        @Override public boolean onRenderProcessGone(WebView w, android.webkit.RenderProcessGoneDetail d) {
            ready = false; long now = System.currentTimeMillis(); if (now - gone[0] < 60000) { trouble(); return true; } System.arraycopy(gone, 1, gone, 0, 2); gone[2] = now; recreate(); return true;
        }
    }
}
