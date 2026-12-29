package in.shubhkashyap.planner;

import android.app.AlarmManager;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.drawable.Icon;
import android.os.Build;
import android.service.notification.StatusBarNotification;
import java.time.Instant;
import java.time.LocalDate;
import java.time.LocalTime;
import java.time.ZoneId;
import java.util.HashSet;
import java.util.Set;
import org.json.JSONObject;

/** Gogo's reminders. Only the next moment is given to Android as an alarm, and nothing runs until then. */
final class Remind {
    private static final long HOUR = 3600000L, LATE = HOUR;
    private static long at(int day, int minute) { return LocalDate.ofEpochDay(day).atTime(LocalTime.of(minute / 60, minute % 60)).atZone(ZoneId.systemDefault()).toInstant().toEpochMilli(); }
    static boolean on(Context c) { return Store.of(c).set.getBoolean("remind", true); }
    static int water(Context c) { return Store.of(c).set.getInt("water", 0); }

    /** sets the alarm for whatever comes first: a planned time, the end of focus time, water, a new day for the widgets */
    static void plan(Context c) {
        Store s = Store.of(c); Plan p = s.look(); boolean on = on(c), widgets = Widgets.any(c); long now = p.now, first = Long.MAX_VALUE; boolean sharp = false;
        int[] n = p.next(p.today, p.minute); if (n != null && (on || widgets)) { first = at(n[0], n[1]); sharp = on; }
        long f = p.focusEnd(); if (f > now && f <= first) { first = f; sharp = true; }
        for (String x : s.set.getStringSet("snoozed", new HashSet<>())) { long t = Long.parseLong(x.substring(x.lastIndexOf('|') + 1)); if (t <= first) { first = Math.max(t, now + 1000); sharp = true; } }
        long w = nextWater(c, p); if (w < first) { first = w; sharp = false; }
        if (widgets && at(p.today + 1, 0) + 2000 < first) { first = at(p.today + 1, 0) + 2000; sharp = false; }
        AlarmManager a = c.getSystemService(AlarmManager.class); PendingIntent i = Widgets.tap(c, "wake", "-", 0, 0); if (first == Long.MAX_VALUE) { a.cancel(i); return; }
        if (sharp && (Build.VERSION.SDK_INT < 31 || a.canScheduleExactAlarms())) a.setExactAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, first, i); else if (sharp) a.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, first, i); else a.set(AlarmManager.RTC_WAKEUP, first, i);
    }
    private static long nextWater(Context c, Plan p) { // from 9 to 21 o'clock, until the day's water is reached
        int h = water(c); if (h == 0) return Long.MAX_VALUE; long last = Math.max(Store.of(c).set.getLong("drank", 0), at(p.today, 540) - h * HOUR), t = Math.max(last + h * HOUR, p.now + 1000);
        return p.water(p.today) >= p.target() || t > at(p.today, 1260) ? at(p.today + 1, 540) : t;
    }

    /** the alarm rang, the phone was started, or its clock was changed */
    static void wake(Context c) {
        Store s = Store.of(c); Plan p = s.look(); SharedPreferences.Editor e = s.set.edit(); long now = p.now, last = Math.min(s.set.getLong("woke", now - 60000), now); e.putLong("woke", now);
        if (on(c)) for (int d = p.today - 1; d <= p.today; d++) for (Plan.Occ o : p.on(d)) if (o.time >= 0 && !o.done) { long t = at(d, o.time); if (t <= now + 1500 && t > last + 1500 && now - t < LATE) say(c, p, o); }
        Set<String> wait = new HashSet<>(s.set.getStringSet("snoozed", new HashSet<>())); for (String x : new HashSet<>(wait)) { String[] q = x.split("\\|"); if (Long.parseLong(q[2]) > now + 1500) continue; wait.remove(x); JSONObject it = Plan.byId(Plan.arr(p.data, "items"), q[0]); int d = Integer.parseInt(q[1]); if (it != null && Plan.occurs(it, d) && !Plan.doneOn(it, d)) for (Plan.Occ o : p.on(d)) if (o.id().equals(q[0])) say(c, p, o); } e.putStringSet("snoozed", wait);
        long f = p.focusEnd(); if (f != 0 && f <= now + 500) { int m = (int) Math.round(Plan.num(p.active(), "length", 0) / 60000); s.change(Plan::stopFocus); if (now - f < LATE) post(c, "focus", 0, "focus", "Focus time is up", m + " minutes saved. Well done!", Ink.HAPPY, "today", null); }
        if (water(c) > 0) { long w = Math.max(s.set.getLong("drank", 0), at(p.today, 540) - water(c) * HOUR) + water(c) * HOUR; if (now >= w - 1500 && now >= at(p.today, 540) - 1500 && now <= at(p.today, 1265) && p.water(p.today) < p.target()) { e.putLong("drank", now); post(c, "water", 0, "water", "Time for water", "Drink a glass, then carry on.", Ink.WATER, "water", new Object[]{"drink", "I drank it", "", 0}); } }
        e.apply();
    }
    static void snooze(Context c, String id, int day) { gone(c, id, day); SharedPreferences set = Store.of(c).set; Set<String> l = new HashSet<>(set.getStringSet("snoozed", new HashSet<>())); l.removeIf(x -> x.startsWith(id + "|" + day + "|")); l.add(id + "|" + day + "|" + (System.currentTimeMillis() + 600000)); set.edit().putStringSet("snoozed", l).apply(); }
    private static void say(Context c, Plan p, Plan.Occ o) { post(c, o.id(), o.day, "plans", o.title(), "It's " + p.clock(o.time) + ". You planned this.", o.title().toLowerCase(java.util.Locale.ROOT).matches(".*\\b(gym|workout|training|run)\\b.*") ? Ink.GYM : Ink.BELL, "today", new Object[]{"done", "Done", o.id(), o.day}); }

    // ---- notifications
    static void channels(Context c) {
        NotificationManager m = c.getSystemService(NotificationManager.class); if (m.getNotificationChannel("plans") != null) return;
        NotificationChannel a = new NotificationChannel("plans", "Plans", NotificationManager.IMPORTANCE_HIGH), b = new NotificationChannel("water", "Water", NotificationManager.IMPORTANCE_DEFAULT), f = new NotificationChannel("focus", "Focus time", NotificationManager.IMPORTANCE_HIGH);
        a.setDescription("When something you planned begins"); b.setDescription("A glass now and then"); f.setDescription("When focus time is over"); a.enableVibration(true); m.createNotificationChannel(a); m.createNotificationChannel(b); m.createNotificationChannel(f);
    }
    /** first: { what a tap does, its word, id, day }; "In 10 min" comes with plans */
    static void post(Context c, String id, int day, String channel, String title, String text, int pose, String view, Object[] first) {
        channels(c); Notification.Builder b = new Notification.Builder(c, channel).setSmallIcon(R.drawable.ic_tick).setColor(0xff1fa870).setContentTitle(title).setContentText(text).setAutoCancel(true).setCategory(Notification.CATEGORY_REMINDER).setContentIntent(Widgets.open(c, view)).setLargeIcon(Icon.createWithBitmap(portrait(c, pose))).setOnlyAlertOnce(true);
        if (first != null) b.addAction(new Notification.Action.Builder(null, (String) first[1], Widgets.tap(c, (String) first[0], (String) first[2], (Integer) first[3], 0)).build()); if (channel.equals("plans")) b.addAction(new Notification.Action.Builder(null, "In 10 min", Widgets.tap(c, "snooze", id, day, 0)).build());
        try { c.getSystemService(NotificationManager.class).notify(id + "@" + day, 1, b.build()); } catch (SecurityException e) { /* not allowed: then not */ }
    }
    static Bitmap portrait(Context c, int pose) { Ink.dogs(c); Ink.fonts(c); int n = 216; Bitmap b = Bitmap.createBitmap(n, n, Bitmap.Config.ARGB_8888); Canvas v = new Canvas(b); Ink k = new Ink(v); k.box(0, 0, n, n, n / 2f, 0xff3f8cff, 0xff9ad8ff); k.hill(n, n, n / 2f, n / 2f, n * 1.62f, n * .9f, 0xff43b46b); k.dog(n / 2f + 4, n * .86f, 148, pose, true); return b; }
    static void gone(Context c, String id, int day) { c.getSystemService(NotificationManager.class).cancel(id + "@" + day, 1); }
    /** what was done on another device needs no reminder here any more */
    static void tidy(Context c) {
        NotificationManager m = c.getSystemService(NotificationManager.class); if (m == null) return; Plan p = null;
        for (StatusBarNotification n : m.getActiveNotifications()) { String t = n.getTag(); int k = t == null ? -1 : t.lastIndexOf('@'); if (k < 0 || !"plans".equals(n.getNotification().getChannelId())) continue; if (p == null) p = Store.of(c).look(); JSONObject it = Plan.byId(Plan.arr(p.data, "items"), t.substring(0, k)); int d = Integer.parseInt(t.substring(k + 1)); if (it == null || Plan.doneOn(it, d)) m.cancel(t, n.getId()); }
    }
}
