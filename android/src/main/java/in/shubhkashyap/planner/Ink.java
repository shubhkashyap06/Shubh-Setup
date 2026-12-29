package in.shubhkashyap.planner;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.SweepGradient;
import android.graphics.Typeface;
import android.text.TextPaint;

/** Shapes and type for the widgets, in the same units and with the same names as on the laptop (src/draw.h). */
final class Ink {
    static Typeface TEXT, SEMI, BIG, ICON;
    static final int LEFT = 0, MIDDLE = 1, RIGHT = 2, WHITE = 0xffffffff;
    static synchronized void fonts(Context c) { if (ICON != null) return; TEXT = c.getResources().getFont(R.font.shubh_text); SEMI = c.getResources().getFont(R.font.shubh_semi); BIG = c.getResources().getFont(R.font.shubh_big); ICON = c.getResources().getFont(R.font.shubh_icons); }

    final Canvas c;
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.DITHER_FLAG);
    private final TextPaint t = new TextPaint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG | Paint.LINEAR_TEXT_FLAG);
    private final RectF r = new RectF();
    Ink(Canvas c) { this.c = c; }

    static int al(int hue, float a) { return hue & 0xffffff | Math.min(255, Math.round((hue >>> 24) * a)) << 24; }
    static int mix(int a, int b, float k) { return Color.argb(Math.round(Color.alpha(a) + (Color.alpha(b) - Color.alpha(a)) * k), Math.round(Color.red(a) + (Color.red(b) - Color.red(a)) * k), Math.round(Color.green(a) + (Color.green(b) - Color.green(a)) * k), Math.round(Color.blue(a) + (Color.blue(b) - Color.blue(a)) * k)); }
    private Paint fill(int hue) { p.reset(); p.setAntiAlias(true); p.setDither(true); p.setStyle(Paint.Style.FILL); p.setColor(hue); return p; }
    private Paint pen(float thick, int hue) { fill(hue); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(thick); p.setStrokeCap(Paint.Cap.ROUND); p.setStrokeJoin(Paint.Join.ROUND); return p; }

    void box(float x, float y, float w, float h, float round, int hue) { r.set(x, y, x + w, y + h); c.drawRoundRect(r, round, round, fill(hue)); }
    void box(float x, float y, float w, float h, float round, int top, int bottom) { r.set(x, y, x + w, y + h); fill(WHITE).setShader(new LinearGradient(0, y, 0, y + h, top, bottom, Shader.TileMode.CLAMP)); c.drawRoundRect(r, round, round, p); }
    /** a pill that goes from one colour to another */
    void pill(float x, float y, float w, float h, int a, int b) { r.set(x, y, x + w, y + h); fill(WHITE).setShader(new LinearGradient(x, 0, x + w, 0, a, b, Shader.TileMode.CLAMP)); c.drawRoundRect(r, h / 2, h / 2, p); }
    void frame(float x, float y, float w, float h, float round, float thick, int top, int bottom) { float k = thick / 2; r.set(x + k, y + k, x + w - k, y + h - k); pen(thick, WHITE).setShader(new LinearGradient(0, y, 0, y + h, top, bottom, Shader.TileMode.CLAMP)); c.drawRoundRect(r, round - k, round - k, p); }
    void disc(float x, float y, float rad, int hue) { c.drawCircle(x, y, rad, fill(hue)); }
    void circle(float x, float y, float rad, float thick, int hue) { c.drawCircle(x, y, rad, pen(thick, hue)); }
    /** from the top, clockwise. a at its start, b at its end; a full one goes down from a to b */
    void ring(float x, float y, float rad, float thick, float part, int a, int b) {
        if (part <= 0) return; r.set(x - rad, y - rad, x + rad, y + rad);
        if (part >= 1) { pen(thick, WHITE).setShader(new LinearGradient(0, y - rad, 0, y + rad, a, b, Shader.TileMode.CLAMP)); c.drawCircle(x, y, rad, p); return; }
        Matrix m = new Matrix(); SweepGradient g = new SweepGradient(x, y, new int[]{a, b, a}, new float[]{0, part, 1}); m.setRotate(-90, x, y); g.setLocalMatrix(m); pen(thick, WHITE).setShader(g); p.setStrokeCap(Paint.Cap.BUTT); c.drawArc(r, -90, 360 * part, false, p);
        disc(x, y - rad, thick / 2, a); double e = Math.toRadians(360 * part - 90); disc(x + rad * (float) Math.cos(e), y + rad * (float) Math.sin(e), thick / 2, b);
    }
    void line(float x0, float y0, float x1, float y1, float thick, int hue) { c.drawLine(x0, y0, x1, y1, pen(thick, hue)); }
    /** half: how far to each side, in radians */
    void smile(float x, float y, float rad, float thick, float half, boolean up, int hue) { r.set(x - rad, y - rad, x + rad, y + rad); float d = (float) Math.toDegrees(half); c.drawArc(r, (up ? 90 : -90) - d, 2 * d, false, pen(thick, hue)); }
    private Path tile(float w, float h, float round) { Path q = new Path(); r.set(0, 0, w, h); q.addRoundRect(r, round, round, Path.Direction.CW); return q; }
    /** water in a tile of w by h */
    void wave(float w, float h, float round, float y, float tall, float often, float from, int top, int bottom) {
        Path q = new Path(); q.moveTo(0, h); for (float x = 0; x <= w + 2; x += 2) q.lineTo(x, y + tall * (float) Math.sin(x * often + from)); q.lineTo(w + 2, h); q.close(); q.op(tile(w, h, round), Path.Op.INTERSECT);
        fill(WHITE).setShader(new LinearGradient(0, y, 0, h, top, bottom, Shader.TileMode.CLAMP)); c.drawPath(q, p);
    }
    void hill(float w, float h, float round, float x, float y, float rad, int hue) { Path q = new Path(); q.addCircle(x, y, rad, Path.Direction.CW); q.op(tile(w, h, round), Path.Op.INTERSECT); c.drawPath(q, fill(hue)); }

    private TextPaint type(Typeface f, float size, int hue) { t.setTypeface(f); t.setTextSize(size); t.setColor(hue); t.setLetterSpacing(f == BIG ? -.015f : 0); return t; }
    float wide(String s, Typeface f, float size) { return type(f, size, 0).measureText(s); }
    /** too long for w: it ends in "…". Returns its width */
    float say(String s, Typeface f, float size, int hue, float x, float base, float w, int align) {
        type(f, size, hue); if (w > 0 && t.measureText(s) > w + .5f) { int n = t.breakText(s, true, Math.max(0, w - t.measureText("…")), null); while (n > 0 && s.charAt(n - 1) == ' ') n--; s = s.substring(0, n) + "…"; }
        float k = t.measureText(s); c.drawText(s, align == LEFT ? x : align == MIDDLE ? x + (w - k) / 2 : x + w - k, base, t); return k;
    }
    float say(String s, Typeface f, float size, int hue, float x, float base) { return say(s, f, size, hue, x, base, 0, LEFT); }
    float say(String s, Typeface f, float size, int hue, float x, float base, float w) { return say(s, f, size, hue, x, base, w, LEFT); }
    void icon(int i, float size, int hue, float x, float y) { type(ICON, size, hue); String s = String.valueOf((char) i); t.setLetterSpacing(0); Paint.FontMetrics m = t.getFontMetrics(); c.drawText(s, x - t.measureText(s) / 2, y - (m.ascent + m.descent) / 2, t); }

    // ---- The dog, pixel for pixel (res/raw/gogo, made by art/phone.py)
    static final int SIT = 0, HAPPY = 2, CRY = 4, NAP = 14, WATER = 15, BREAK = 17, GYM = 19, BELL = 21;
    private static byte[] art; private static int[] at, tone;
    static synchronized void dogs(Context c) {
        if (art != null) return;
        try (java.io.DataInputStream in = new java.io.DataInputStream(c.getResources().openRawResource(R.raw.gogo))) { int n = in.readUnsignedByte(); int[] q = new int[n]; for (int i = 0; i < n; i++) q[i] = in.readInt(); int k = in.readUnsignedByte(); int[] a = new int[k + 1]; for (int i = 0; i <= k; i++) a[i] = in.readUnsignedShort(); byte[] b = new byte[a[k]]; in.readFully(b); tone = q; at = a; art = b; } catch (java.io.IOException e) { throw new IllegalStateException(e); }
    }
    /** mid: the middle of him, foot: where he stands. size: how high he is. rim: a light edge on dark ground */
    void dog(float mid, float foot, float size, int frame, boolean rim) {
        byte[] g = new byte[36 * 34]; int n = 0; for (int i = at[frame]; i < at[frame + 1] && n < g.length; i++) for (int k = (art[i] & 255) >> 5; k >= 0 && n < g.length; k--) g[n++] = (byte) (art[i] & 31);
        Matrix m = c.getMatrix(); float[] v = new float[9]; m.getValues(v); float s = v[Matrix.MSCALE_X]; int cell = Math.max(1, (int) (size * s / 36)), x0 = Math.round(mid * s + v[Matrix.MTRANS_X]) - 18 * cell, y0 = Math.round(foot * s + v[Matrix.MTRANS_Y]) - 34 * cell; // whole pixels, so he stays sharp
        c.save(); c.setMatrix(new Matrix()); fill(0).setAntiAlias(false);
        for (int y = -1; y <= 34; y++) for (int x = -1; x <= 36; x++) { int q = px(g, x, y), hue; if (q != 0) hue = tone[q]; else if (rim && (body(g, x - 1, y) || body(g, x + 1, y) || body(g, x, y - 1) || body(g, x, y + 1))) hue = 0xfffff3df; else continue; p.setColor(hue); c.drawRect(x0 + x * cell, y0 + y * cell, x0 + (x + 1) * cell, y0 + (y + 1) * cell, p); }
        c.restore();
    }
    private static int px(byte[] g, int x, int y) { return x < 0 || y < 0 || x >= 36 || y >= 34 ? 0 : g[y * 36 + x]; }
    private static boolean body(byte[] g, int x, int y) { int q = px(g, x, y); return q != 0 && q != 16 && q != 17 && q != 29 && q != 30; }
}
