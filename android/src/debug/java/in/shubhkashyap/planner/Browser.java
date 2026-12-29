package in.shubhkashyap.planner;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.util.Log;
import java.net.HttpURLConnection;
import java.net.URL;

/** Only in test builds, for emulators without a browser: signs in by itself at a stand-in for Google and comes back like a browser does. */
public final class Browser extends Activity {
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b); String who = getSharedPreferences("browser", 0).getString("who", "phone@example.com"), first = getIntent().getDataString();
        if (getIntent().hasExtra("who")) { getSharedPreferences("browser", 0).edit().putString("who", getIntent().getStringExtra("who")).apply(); finish(); return; }
        new Thread(() -> { try {
            String at = first + "&login_hint=" + Uri.encode(who); Log.i("Browser", at.replaceAll("[?].*", ""));
            for (int i = 0; i < 8 && at != null && !at.startsWith("shubhplanner:"); i++) { HttpURLConnection c = (HttpURLConnection) new URL(at).openConnection(); c.setInstanceFollowRedirects(false); String to = c.getHeaderField("Location"); at = to == null ? null : new URL(at).toURI().resolve(to).toString(); c.disconnect(); }
            if (at != null) startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(at)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); else Log.e("Browser", "led nowhere");
        } catch (Exception e) { Log.e("Browser", "failed", e); } finish(); }).start();
    }
}
