package in.shubhkashyap.planner;

import android.app.PendingIntent;
import android.app.WallpaperColors;
import android.app.WallpaperManager;
import android.appwidget.AppWidgetManager;
import android.appwidget.AppWidgetProvider;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.util.TypedValue;
import android.view.View;
import android.widget.RemoteViews;
import in.shubhkashyap.planner.Tiles.Kind;

/** The widgets on the home screen. Android wants a class for each, which only says which one it is. */
public final class Widgets {
    public abstract static class One extends AppWidgetProvider {
        private final Kind kind; One(Kind k) { kind = k; }
        @Override public void onUpdate(Context c, AppWidgetManager m, int[] ids) { PendingResult r = goAsync(); Store.WORK.execute(() -> { try { Look l = Look.of(c); for (int id : ids) show(c, m, id, kind, l); Remind.plan(c); App.periodic(c); } finally { if (r != null) r.finish(); } }); }
        @Override public void onAppWidgetOptionsChanged(Context c, AppWidgetManager m, int id, Bundle b) { onUpdate(c, m, new int[]{id}); }
    }
    public static final class Clock extends One { public Clock() { super(Kind.CLOCK); } }
    public static final class Day extends One { public Day() { super(Kind.DAY); } }
    public static final class Add extends One { public Add() { super(Kind.ADD); } }
    public static final class Today extends One { public Today() { super(Kind.TODAY); } }
    public static final class Next extends One { public Next() { super(Kind.NEXT); } }
    public static final class Water extends One { public Water() { super(Kind.WATER); } }
    public static final class Focus extends One { public Focus() { super(Kind.FOCUS); } }
    public static final class Habits extends One { public Habits() { super(Kind.HABITS); } }
    public static final class Gogo extends One { public Gogo() { super(Kind.GOGO); } }
    public static final class Mood extends One { public Mood() { super(Kind.MOOD); } }
    public static final class Week extends One { public Week() { super(Kind.WEEK); } }
    public static final class Month extends One { public Month() { super(Kind.MONTH); } }
    public static final class Goals extends One { public Goals() { super(Kind.GOALS); } }
    public static final class Workout extends One { public Workout() { super(Kind.WORKOUT); } }
    public static final class Year extends One { public Year() { super(Kind.YEAR); } }
    public static final class Coming extends One { public Coming() { super(Kind.COMING); } }
    public static final class Later extends One { public Later() { super(Kind.LATER); } }
    public static final class Time extends One { public Time() { super(Kind.TIME); } }
    static final Class<?>[] ALL = {Clock.class, Day.class, Add.class, Today.class, Next.class, Water.class, Focus.class, Habits.class, Gogo.class, Mood.class, Week.class, Month.class, Goals.class, Workout.class, Year.class, Coming.class, Later.class, Time.class};

    /** light or dark glass, and the colour in it, from the wallpaper */
    static final class Look {
        boolean light; int tone = 0xff2a3a6e;
        static Look of(Context c) {
            Look l = new Look(); String want = Store.of(c).set.getString("look", "auto");
            if (Build.VERSION.SDK_INT >= 27) try {
                WallpaperColors w = WallpaperManager.getInstance(c).getWallpaperColors(WallpaperManager.FLAG_SYSTEM);
                if (w != null) { Color p = w.getPrimaryColor(); l.tone = p.toArgb(); l.light = Build.VERSION.SDK_INT >= 31 ? (w.getColorHints() & WallpaperColors.HINT_SUPPORTS_DARK_TEXT) != 0 : p.luminance() > .55f; if (w.getSecondaryColor() != null && grey(l.tone)) l.tone = w.getSecondaryColor().toArgb(); }
            } catch (RuntimeException e) { /* some phones do not tell */ }
            if (want.equals("light")) l.light = true; if (want.equals("dark")) l.light = false; return l;
        }
        private static boolean grey(int c) { return Math.max(Color.red(c), Math.max(Color.green(c), Color.blue(c))) - Math.min(Color.red(c), Math.min(Color.green(c), Color.blue(c))) < 18; }
    }

    static boolean any(Context c) { AppWidgetManager m = AppWidgetManager.getInstance(c); for (Class<?> k : ALL) if (m.getAppWidgetIds(new ComponentName(c, k)).length > 0) return true; return false; }
    static void all(Context c) { AppWidgetManager m = AppWidgetManager.getInstance(c); if (m == null) return; Look l = null; for (int i = 0; i < ALL.length; i++) for (int id : m.getAppWidgetIds(new ComponentName(c, ALL[i]))) { if (l == null) l = Look.of(c); show(c, m, id, Kind.values()[i], l); } }

    static void show(Context c, AppWidgetManager m, int id, Kind k, Look l) {
        Bundle b = m.getAppWidgetOptions(id); int w = b.getInt(AppWidgetManager.OPTION_APPWIDGET_MIN_WIDTH), h = b.getInt(AppWidgetManager.OPTION_APPWIDGET_MAX_HEIGHT), w2 = b.getInt(AppWidgetManager.OPTION_APPWIDGET_MAX_WIDTH), h2 = b.getInt(AppWidgetManager.OPTION_APPWIDGET_MIN_HEIGHT);
        if (w < 40 || h < 40) { w = w2 = k.w > 200 ? 340 : 160; h = h2 = k.h > 200 ? 380 : 170; }
        boolean tablet = c.getResources().getConfiguration().smallestScreenWidthDp >= 600 && w2 > 40 && h2 > 40 && (w2 != w || h2 != h); RemoteViews v = view(c, k, w, h, l); m.updateAppWidget(id, tablet ? new RemoteViews(view(c, k, w2, h2, l), v) : v);
    }
    /** one finished widget: the picture, what runs in it, and the places that can be pressed */
    static RemoteViews view(Context c, Kind k, float w, float h, Look l) {
        float d = c.getResources().getDisplayMetrics().density; Tiles t = new Tiles(Store.of(c).look(), k, w, h, l.light, l.tone, true); String p = c.getPackageName();
        if (k == Kind.CLOCK) { RemoteViews v = new RemoteViews(p, l.light ? R.layout.clock_light : R.layout.clock); v.setOnClickPendingIntent(R.id.root, open(c, "today")); return v; }
        Bitmap b = t.draw(c, Math.min(d, 3)); RemoteViews v = new RemoteViews(p, R.layout.tile); v.setImageViewBitmap(R.id.pic, b); v.removeAllViews(R.id.zones); float s = t.z * d;
        if (t.run != null) { Tiles.Run r = t.run; RemoteViews q = new RemoteViews(p, R.layout.run); place(q, R.id.pad, r.x * s, r.y * s, (r.x + r.w) * s, (r.y + r.h) * s, w * d, h * d); q.setChronometer(R.id.run, SystemClock.elapsedRealtime() + r.end - System.currentTimeMillis(), null, true); q.setChronometerCountDown(R.id.run, true); q.setTextColor(R.id.run, r.hue); q.setTextViewTextSize(R.id.run, TypedValue.COMPLEX_UNIT_PX, r.size * s); v.addView(R.id.zones, q); }
        for (Tiles.Hit x : t.hits) { RemoteViews q = new RemoteViews(p, R.layout.zone); place(q, R.id.pad, x.x * s, x.y * s, (x.x + x.w) * s, (x.y + x.h) * s, w * d, h * d); q.setContentDescription(R.id.tap, x.say); q.setOnClickPendingIntent(R.id.tap, x.act.equals("open") ? open(c, x.id) : tap(c, x.act, x.id, x.day, x.arg)); v.addView(R.id.zones, q); }
        return v;
    }
    /** padding puts a thing into its place, which works on every version */
    private static void place(RemoteViews v, int id, float l, float t, float r, float b, float w, float h) { v.setViewPadding(id, Math.max(0, Math.round(l)), Math.max(0, Math.round(t)), Math.max(0, Math.round(w - r)), Math.max(0, Math.round(h - b))); v.setViewVisibility(id, View.VISIBLE); }

    static PendingIntent open(Context c, String view) { return PendingIntent.getActivity(c, 0, new Intent(c, MainActivity.class).setAction(Intent.ACTION_VIEW).setData(Uri.fromParts("view", view, null)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK), PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT); }
    static PendingIntent tap(Context c, String act, String id, int day, int arg) { return PendingIntent.getBroadcast(c, 0, new Intent(c, Act.class).setAction(act).setData(new Uri.Builder().scheme("act").authority(act).appendPath(id.isEmpty() ? "-" : id).appendPath(String.valueOf(day)).appendPath(String.valueOf(arg)).build()), PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT); }
}
