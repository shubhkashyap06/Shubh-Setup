package in.shubhkashyap.planner;

import android.app.Activity;
import android.appwidget.AppWidgetHost;
import android.appwidget.AppWidgetHostView;
import android.appwidget.AppWidgetManager;
import android.content.ComponentName;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Shader;
import android.graphics.drawable.BitmapDrawable;
import android.os.Bundle;
import android.widget.FrameLayout;

/** Only in test builds: a small home screen that holds the widgets, for emulators that have none.
 *  adb shell appwidget grantbind --package in.shubhkashyap.planner; adb shell am start -n in.shubhkashyap.planner/.HomeScreen --es show "Today,0,0,4,4;Water,0,4,2,2" */
public final class HomeScreen extends Activity {
    private AppWidgetHost host;
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b); host = new AppWidgetHost(this, 77); host.deleteHost(); host = new AppWidgetHost(this, 77); AppWidgetManager m = AppWidgetManager.getInstance(this); FrameLayout f = new FrameLayout(this); setContentView(f); boolean light = getIntent().getBooleanExtra("light", false);
        int w = getResources().getDisplayMetrics().widthPixels, h = getResources().getDisplayMetrics().heightPixels; Bitmap p = Bitmap.createBitmap(w / 4, h / 4, Bitmap.Config.ARGB_8888); Paint q = new Paint(); q.setDither(true);
        q.setShader(new LinearGradient(0, 0, w / 8f, h / 4f, light ? new int[]{0xffbfe6f7, 0xffe9f6e4, 0xff7dbd72} : new int[]{0xff2a1670, 0xff0c6a96, 0xff7a3cc8}, null, Shader.TileMode.CLAMP)); new Canvas(p).drawPaint(q); f.setBackground(new BitmapDrawable(getResources(), p));
        float d = getResources().getDisplayMetrics().density, side = 16 * d, top = 40 * d, cw = (w - 2 * side) / 4, ch = getIntent().getIntExtra("cell", 98) * d, gap = 6 * d; String s = getIntent().getStringExtra("show"); if (s == null) s = "Today,0,0,4,4;Water,0,4,2,2;Focus,2,4,2,2";
        for (String one : s.split(";")) {
            String[] x = one.split(","); ComponentName c = new ComponentName(getPackageName(), Widgets.class.getName() + "$" + x[0]); int id = host.allocateAppWidgetId(), pw = Math.round(Integer.parseInt(x[3]) * cw - 2 * gap), ph = Math.round(Integer.parseInt(x[4]) * ch - 2 * gap);
            Bundle o = new Bundle(); int dw = Math.round(pw / d), dh = Math.round(ph / d); o.putInt(AppWidgetManager.OPTION_APPWIDGET_MIN_WIDTH, dw); o.putInt(AppWidgetManager.OPTION_APPWIDGET_MAX_WIDTH, dw); o.putInt(AppWidgetManager.OPTION_APPWIDGET_MIN_HEIGHT, dh); o.putInt(AppWidgetManager.OPTION_APPWIDGET_MAX_HEIGHT, dh);
            if (!m.bindAppWidgetIdIfAllowed(id, c, o)) { android.util.Log.e("HomeScreen", "not allowed to show " + x[0]); continue; }
            AppWidgetHostView v = host.createView(this, id, m.getAppWidgetInfo(id)); v.setPadding(0, 0, 0, 0); FrameLayout.LayoutParams l = new FrameLayout.LayoutParams(pw, ph); l.leftMargin = Math.round(side + Integer.parseInt(x[1]) * cw + gap); l.topMargin = Math.round(top + Integer.parseInt(x[2]) * ch + gap); f.addView(v, l);
        }
    }
    @Override protected void onNewIntent(android.content.Intent i) { super.onNewIntent(i); if (i.hasExtra("show")) { setIntent(i); recreate(); } }
    @Override protected void onStart() { super.onStart(); host.startListening(); }
    @Override protected void onStop() { super.onStop(); try { host.stopListening(); } catch (RuntimeException e) { /* fine */ } }
}
