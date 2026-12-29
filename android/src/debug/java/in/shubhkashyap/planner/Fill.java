package in.shubhkashyap.planner;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.util.Log;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

/** Only in test builds: takes a plan from a file, says where the server is, and writes the state to the log. */
public final class Fill extends BroadcastReceiver {
    @Override public void onReceive(Context c, Intent i) {
        PendingResult r = goAsync(); Store.WORK.execute(() -> { try {
            Store s = Store.of(c); String f = i.getStringExtra("file"); if (f != null) s.take(new String(Files.readAllBytes(new File(f).toPath()), StandardCharsets.UTF_8)); if (i.hasExtra("cloud")) s.cloud.at(new org.json.JSONObject(i.getStringExtra("cloud"))); if (i.getBooleanExtra("page", false)) Log.i("Fill", "page " + s.cloud.page(i.getBooleanExtra("calendar", false)));
            if (i.getBooleanExtra("wake", false)) Remind.wake(c); if (i.getBooleanExtra("now", false)) Log.i("Fill", "sync " + s.now()); Log.i("Fill", "items " + Plan.list(s.look().data, "items").size() + " water " + s.look().water(s.look().today) + " mood " + s.look().mood(s.look().today) + " sync " + s.info()); App.changed(c);
        } catch (Exception e) { Log.e("Fill", "failed", e); } finally { r.finish(); } });
    }
}
