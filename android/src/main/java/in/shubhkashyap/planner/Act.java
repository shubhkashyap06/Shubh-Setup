package in.shubhkashyap.planner;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import java.util.List;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;

/** A tap on a widget or a notification, the alarm, and what Android tells after a restart or a change of the clock. */
public final class Act extends BroadcastReceiver {
    @Override public void onReceive(Context c, Intent i) {
        String act = i.getAction(); if (act == null) return; Uri u = i.getData(); List<String> s = u == null ? null : u.getPathSegments(); boolean own = s != null && s.size() == 3 && "act".equals(u.getScheme());
        String id = own ? s.get(0) : ""; int day = own ? number(s.get(1)) : 0, arg = own ? number(s.get(2)) : 0; PendingResult r = goAsync(); Context a = c.getApplicationContext();
        Runnable end = () -> { try { App.refresh(a); if (own && !act.equals("wake")) App.soon(a); } finally { if (r != null) r.finish(); } };
        if (act.equals("wake")) { // just before a reminder: is it done already on another device?
            Store.WORK.execute(() -> { Store st = Store.of(a); if (st.syncing()) { Future<?> f = Store.NET.submit(st::now); try { f.get(5, TimeUnit.SECONDS); } catch (Exception e) { /* then without */ } } Remind.wake(a); end.run(); }); return;
        }
        Store.WORK.execute(() -> { try { Store st = Store.of(a); if (own) handle(a, st, act, id, day, arg); else { Remind.wake(a); App.periodic(a); } } finally { end.run(); } });
    }
    private static int number(String s) { try { return Integer.parseInt(s); } catch (NumberFormatException e) { return 0; } }
    static void handle(Context c, Store s, String act, String id, int day, int arg) {
        switch (act) {
            case "tick": s.change(p -> p.tick(id, day)); break;
            case "done": s.change(p -> { org.json.JSONObject it = Plan.byId(Plan.arr(p.data, "items"), id); if (it != null && !Plan.doneOn(it, day)) p.tick(id, day); }); Remind.gone(c, id, day); break;
            case "snooze": Remind.snooze(c, id, day); break;
            case "habit": s.change(p -> p.tickHabit(id, day)); break;
            case "drink": s.change(p -> p.drink(p.glass())); Remind.gone(c, "water", 0); break;
            case "undrink": s.change(Plan::undrink); break;
            case "mood": s.change(p -> p.setMood(arg)); break;
            case "focus": s.change(p -> p.startFocus(arg)); break;
            case "stop": s.change(Plan::stopFocus); break;
            default: break;
        }
    }
}
