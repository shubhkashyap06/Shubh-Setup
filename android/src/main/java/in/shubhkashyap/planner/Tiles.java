package in.shubhkashyap.planner;

import static in.shubhkashyap.planner.Ink.*;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import in.shubhkashyap.planner.Plan.Occ;
import java.util.ArrayList;
import java.util.Calendar;
import java.util.List;
import java.util.Locale;
import org.json.JSONObject;

/** Draws the widgets. The same ones as on the laptop (src/widgets.cpp), in the same units: a square is 158 wide, and everything
 *  grows and shrinks with the room that the home screen gives. A widget is a picture with places on it that can be pressed. */
final class Tiles {
    enum Kind {
        CLOCK(158, 158), DAY(158, 158), ADD(332, 158), TODAY(332, 332), NEXT(332, 158), WATER(158, 158), FOCUS(158, 158), HABITS(332, 158), GOGO(158, 158), MOOD(158, 158),
        WEEK(332, 158), MONTH(332, 332), GOALS(332, 158), WORKOUT(332, 158), YEAR(332, 158), COMING(332, 158), LATER(332, 158), TIME(332, 158);
        final int w, h; Kind(int w, int h) { this.w = w; this.h = h; }
    }
    static final class Hit { float x, y, w, h; String act, id = "", say; int arg, day; }
    /** a clock that runs by itself in the finished widget */
    static final class Run { float x, y, w, h, size; long end; int hue; }

    static final int RED = 0, ORANGE = 1, YELLOW = 2, GREEN = 3, TEAL = 4, BLUE = 5, INDIGO = 6, PURPLE = 7;
    private static final int[] D = {0xffff5d55, 0xffff9d2b, 0xffffd02e, 0xff33d463, 0xff45d3cd, 0xff40a6ff, 0xff8280ff, 0xffc870ff}, L = {0xfff0342b, 0xfff07c00, 0xffc98a00, 0xff17a645, 0xff0b9793, 0xff0a74f0, 0xff5653dd, 0xff9b34d8};
    static final float R = 27;

    final Plan p; final Kind kind; final float W, H, z; final boolean light, real; final int ink, sub, faint, fill, tone;
    final List<Hit> hits = new ArrayList<>(); Run run; private Ink k; private float oy;

    /** w and h in dp. tone: a colour from the wallpaper, see Look */
    Tiles(Plan p, Kind kind, float w, float h, boolean light, int tone, boolean real) {
        this.p = p; this.kind = kind; z = Math.max(.6f, Math.min(1.5f, Math.min(w / kind.w, h / kind.h))); W = w / z; H = h / z; this.light = light; this.tone = tone; this.real = real;
        ink = light ? 0xff15151a : WHITE; sub = light ? 0xb835353f : 0xb4ebebf5; faint = light ? 0x5a35353f : 0x5aebebf5; fill = light ? 0x1c30303c : 0x26e6e6f4;
    }
    Bitmap draw(Context c, float density) {
        fonts(c); dogs(c); Bitmap b = Bitmap.createBitmap(Math.max(1, Math.round(W * z * density)), Math.max(1, Math.round(H * z * density)), Bitmap.Config.ARGB_8888); Canvas cv = new Canvas(b); cv.scale(z * density, z * density); k = new Ink(cv);
        glass(); oy = Math.max(0, (H - 158) / 2);
        switch (kind) {
            case CLOCK: clock(); break; case DAY: day(); break; case ADD: add(); break; case TODAY: today(); break; case NEXT: next(); break; case WATER: water(); break; case FOCUS: focus(); break; case HABITS: habits(); break; case GOGO: gogo(); break; case MOOD: mood(); break;
            case WEEK: week(); break; case MONTH: month(); break; case GOALS: goals(); break; case WORKOUT: workout(); break; case YEAR: year(); break; case COMING: coming(); break; case LATER: later(); break; default: time();
        }
        return b;
    }

    // ---- pieces
    private void glass() {
        float[] v = new float[3]; Color.colorToHSV(tone, v); int a, b;
        if (light) { v[1] = Math.min(.10f, v[1] * .3f); v[2] = 1; a = al(Color.HSVToColor(v), .90f); v[2] = .965f; b = al(Color.HSVToColor(v), .84f); } else { v[1] = Math.min(.62f, v[1]); v[2] = .235f; a = al(Color.HSVToColor(v), .84f); v[2] = .135f; b = al(Color.HSVToColor(v), .78f); }
        k.box(0, 0, W, H, R, a, b); k.frame(0, 0, W, H, R, 1.1f, light ? 0xd0ffffff : 0x4cffffff, light ? 0x18000000 : 0x14ffffff);
    }
    private int hue(int i) { return light ? L[i] : D[i]; }
    private Hit hit(float x, float y, float w, float h, String act, String say) { Hit t = new Hit(); t.x = x; t.y = y; t.w = w; t.h = h; t.act = act; t.say = say; hits.add(t); return t; }
    private void open(String view, String say) { hit(0, 0, W, H, "open", say).id = view; }
    private void head(int icon, int h, String t, String meta, float y) { k.icon(icon, 17, hue(h), 24.5f, y + 24.5f); k.say(t, SEMI, 14, hue(h), 37, y + 29.5f, W - 50); if (!meta.isEmpty()) k.say(meta, TEXT, 13, sub, 100, y + 29.3f, W - 116, RIGHT); }
    private void tick(float x, float y, boolean on, int h) { if (on) { k.disc(x, y, 10, hue(h)); k.icon(0xe034, 12, WHITE, x, y + .3f); } else k.circle(x, y, 9.1f, 1.7f, faint); }
    private void button(float x, float y, float w, float h, String t, int c, String act, String say, String id, int day) { Hit q = hit(x - 4, y - 7, w + 8, h + 14, act, say); q.id = id; q.day = day; k.box(x, y, w, h, h / 2, al(c, light ? .15f : .24f)); k.say(t, SEMI, 13.5f, c, x, y + h / 2 + 4.8f, w, MIDDLE); }
    private void bar(float x, float y, float w, float h, double part, int a, int b) { k.box(x, y, w, h, h / 2, fill); if (part > 0) k.pill(x, y, Math.max(h, (float) (w * Math.min(1, part))), h, a, b); }
    private void empty(int icon, int h, String t, String more) { k.icon(icon, 30, al(hue(h), .9f), 40, oy + 92); k.say(t, SEMI, 16, ink, 68, oy + 89, W - 84); k.say(more, TEXT, 13, sub, 68, oy + 109, W - 82); }
    private static String n(int v) { return String.valueOf(v); }

    // ---- the widgets
    private void clock() { // only for the picture in the list of widgets: on the home screen the hands move by themselves (layout/clock)
        face(k, W / 2, H / 2, Math.min(W, H) / 158, light); int m = p.minute; hand(m / 720f, 34, 6.6f); hand(m % 60 / 60f, 53, 5.6f); k.disc(W / 2, H / 2, 4.4f, 0xff17171c); k.disc(W / 2, H / 2, 2.3f, 0xffff8a1f);
    }
    static void face(Ink k, float x, float y, float s, boolean light) {
        k.c.save(); k.c.translate(x, y); k.c.scale(s, s); k.disc(0, 0, 66, light ? WHITE : 0xfff7f7fa); String[] w = {"12", "3", "6", "9"};
        for (int i = 0; i < 60; i++) { double a = Math.toRadians(i * 6); float q = (float) Math.sin(a), c = -(float) Math.cos(a), in = i % 5 != 0 ? 60.2f : 57.5f; k.line(q * in, c * in, q * 62, c * 62, i % 5 != 0 ? 1 : 2.1f, i % 5 != 0 ? 0x5017171c : 0xff17171c); }
        for (int i = 0; i < 4; i++) { double a = i * Math.PI / 2; k.say(w[i], SEMI, 17, 0xff17171c, (float) Math.sin(a) * 45 - 20, -(float) Math.cos(a) * 45 + 6, 40, MIDDLE); } k.c.restore();
    }
    private void hand(float turn, float l, float t) { float s = (float) Math.sin(turn * 2 * Math.PI), c = -(float) Math.cos(turn * 2 * Math.PI), x = W / 2, y = H / 2; k.line(x, y, x + s * 13, y + c * 13, 2.6f, 0xff17171c); k.line(x + s * 14, y + c * 14, x + s * l, y + c * l, t, 0xff17171c); }
    private void day() {
        List<Occ> l = p.on(p.today); int left = 0; Occ next = null; for (Occ o : l) if (!o.done) { left++; if (next == null && o.time >= p.minute) next = o; } float x = (W - 158) / 2 * .4f, w = W - 2 * x - 30;
        k.say(Plan.words(p.today, "EEEE"), SEMI, 15.5f, hue(RED), x + 16, oy + 32, w); k.say(n(Plan.date(p.today).getDayOfMonth()), BIG, 62, ink, x + 13, oy + 90);
        k.say(left > 0 ? left + " left today" : l.isEmpty() ? "Nothing planned" : "All done", SEMI, 14, ink, x + 16, oy + 119, w); k.say(next != null ? p.clock(next.time) + "  " + next.title() : Plan.words(p.today, "MMMM yyyy"), TEXT, 13, sub, x + 16, oy + 138, w); open("today", "Open today");
    }
    private void add() {
        head(0xe016, BLUE, "New plan", "", oy); open("type", "Add a plan"); float w = W - 28; k.box(14, oy + 42, w, 44, 14, fill); k.say("gym at 6 pm every weekday", TEXT, 16, faint, 28, oy + 70, w - 62); k.disc(W - 37, oy + 64, 15, hue(BLUE)); k.icon(0xe032, 15, WHITE, W - 37, oy + 64);
        k.say("Type it the way you would say it", TEXT, 13.5f, sub, 18, oy + 107.5f, w - 6); float b = (w - 16) / 3; String[] t = {"Water", "Focus", "Planner"}; button(14, oy + 119, b, 27, t[0], hue(BLUE), "drink", "Drink a glass of water", "", 0); button(22 + b, oy + 119, b, 27, t[1], hue(INDIGO), "open", "Open focus", "focus", 0); button(30 + 2 * b, oy + 119, b, 27, t[2], hue(GREEN), "open", "Open the planner", "today", 0);
    }
    private void rows(List<Occ> l, int n, int all, float y, float step, boolean late, int h) { // late: the first ones are from earlier days
        Occ next = null; for (int i = 0; i < n && next == null; i++) if (l.get(i).day == p.today && !l.get(i).done && l.get(i).time >= p.minute) next = l.get(i);
        for (int i = 0; i < n; i++, y += step) {
            Occ o = l.get(i); boolean old = late && o.day < p.today; float mid = y + step / 2; String c = old ? Plan.words(o.day, "d MMM") : o.time >= 0 ? p.clock(o.time) : ""; Hit t = hit(4, y, 48, step, "tick", (o.done ? "Mark not done: " : "Mark done: ") + o.title()); t.id = o.id(); t.day = o.day;
            tick(27, mid, o.done, h); float cw = c.isEmpty() ? 0 : k.wide(c, o == next ? SEMI : TEXT, 13) + 10; k.say(o.title(), TEXT, 15.5f, o.done ? faint : ink, 47, mid + 5.4f, W - 65 - cw); if (!c.isEmpty()) k.say(c, o == next ? SEMI : TEXT, 13, old ? hue(ORANGE) : o == next ? hue(h) : o.done ? faint : sub, W - 18 - cw, mid + 4.8f, cw, RIGHT);
            if (i < n - 1 || all > n) k.box(47, y + step - .35f, W - 65, .7f, .3f, al(fill, .9f));
        }
        if (all > n) k.say((all - n) + " more", SEMI, 13.5f, sub, 47, y + step / 2 + 4.8f);
    }
    private void today() {
        List<Occ> l = p.on(p.today), q = p.late(), r = new ArrayList<>(); int done = 0; for (Occ o : l) if (o.done) done++; open("today", "Open today"); k.say("Today", BIG, 25, ink, 18, 41);
        if (l.isEmpty() && q.isEmpty()) { float m = H / 2; k.dog(W / 2, m + 30, Math.min(104, H - 150), SIT, !light); k.say("A free day", SEMI, 18, ink, 16, m + 64, W - 32, MIDDLE); k.say("Tap to plan something", TEXT, 14, sub, 16, m + 86, W - 32, MIDDLE); hits.get(0).id = "type"; return; }
        float part = l.isEmpty() ? 0 : (float) done / l.size(); int c = hue(BLUE); k.ring(W - 32, 32, 11.5f, 5, 1, al(c, .24f), al(c, .24f)); k.ring(W - 32, 32, 11.5f, 5, part, c, c); if (!l.isEmpty()) k.say(done == l.size() ? "All done" : done + " of " + l.size(), TEXT, 13.5f, sub, 120, 37, W - 172, RIGHT);
        int room = Math.max(1, (int) ((H - 58 - 8) / 33)), late = Math.min(q.size(), l.size() > 5 ? 2 : 3); float step = Math.min(38, (H - 58 - 8) / room); r.addAll(q.subList(0, late));
        if (late + l.size() > room) { for (Occ o : l) if (!o.done) r.add(o); for (Occ o : l) if (o.done) r.add(o); } else r.addAll(l); // what is done goes last when there is no room for everything
        int all = q.size() + l.size(); rows(r, all > room ? Math.max(1, room - 1) : r.size(), all, 58, step, true, BLUE);
    }
    private void next() {
        List<Occ> l = p.on(p.today); Occ at = null; boolean running = false; int h = hue(ORANGE); for (Occ o : l) if (at == null && o.time >= 0 && !o.done) { if (o.time >= p.minute - 1) at = o; else if (o.time + o.dur() > p.minute) { at = o; running = true; } }
        if (at == null) {
            head(0xe022, ORANGE, "Next up", "", oy); String m = "Plans with a time show here"; int[] q = p.next(p.today + 1, -1); if (q != null) for (Occ o : p.on(q[0])) if (o.time == q[1] && !o.done) { m = (q[0] == p.today + 1 ? "Tomorrow" : Plan.words(q[0], "EEE d MMM")) + " " + p.clock(q[1]) + "  " + o.title(); break; }
            empty(0xe009, INDIGO, l.isEmpty() ? "Your day is open" : "Nothing more today", m); open("today", "Open today"); return;
        }
        int left = Math.max(0, at.time - p.minute), dur = at.dur(); float part = running ? Math.min(1, (float) (p.minute - at.time) / Math.max(1, dur)) : left <= 0 ? 1 : left < 180 ? 1 - left / 180f : .02f, y = oy; open("today", "Open today");
        k.ring(68, y + 79, 43, 11, 1, al(h, .22f), al(h, .22f)); k.ring(68, y + 79, 43, 11, part, 0xffff6a3d, 0xffffc23a);
        if (running || left == 0) k.say("Now", BIG, 23, ink, 28, y + 87, 80, MIDDLE); else if (left < 60 && real) { run = new Run(); run.x = 28; run.y = y + 60; run.w = 80; run.h = 38; run.size = 21; run.hue = ink; Calendar c = Calendar.getInstance(); c.setTimeInMillis(p.now); c.set(Calendar.HOUR_OF_DAY, at.time / 60); c.set(Calendar.MINUTE, at.time % 60); c.set(Calendar.SECOND, 0); c.set(Calendar.MILLISECOND, 0); run.end = c.getTimeInMillis(); }
        else { k.say(left < 100 ? n(left) : left / 60 + " h", BIG, left < 100 ? 33 : 25, ink, 28, y + 85, 80, MIDDLE); k.say(left < 100 ? "min" : left % 60 != 0 ? left % 60 + " min" : " ", TEXT, 12, sub, 28, y + 102, 80, MIDDLE); }
        k.say("Next up", SEMI, 14, h, 132, y + 35); k.say(at.title(), BIG, 20.5f, ink, 132, y + 63, W - 148); k.say(running ? "until " + p.clock((at.time + dur) % 1440) : "at " + p.clock(at.time), TEXT, 14.5f, sub, 132, y + 86, W - 148); button(132, y + 106, 78, 32, "Done", h, "tick", "Mark done: " + at.title(), at.id(), p.today);
    }
    private void water() {
        double have = p.water(p.today), want = p.target(); float v = want > 0 ? (float) Math.min(1, have / want) : 0, y = H - (v > 0 ? 12 + v * (H - 34) : 0); boolean oz = p.oz(); String t, u; open("water", "Open water");
        if (oz) { t = n((int) Math.round(have / Plan.OZ)); u = "of " + Math.round(want / Plan.OZ) + " oz"; } else { t = have >= 1000 ? trim(Math.floor(have / 10 + .5) / 100) : n((int) Math.round(have)); u = (have >= 1000 ? "of " : "ml of ") + trim(want / 1000) + " L"; }
        float big = t.length() > 3 ? 34 : 40; if (k.wide(u, TEXT, 14) > W - 34 - k.wide(t, BIG, big)) big = 34; if (k.wide(u, TEXT, 14) > W - 34 - k.wide(t, BIG, big)) u = oz ? "oz" : have >= 1000 ? "L" : "ml"; // it has to fit beside the number
        if (v > 0) { k.wave(W, H, R, y - 1, 3.2f, .040f, 1.2f, 0x7048b8ff, 0x703a8dff); k.wave(W, H, R, y + 3, 3.6f, .034f, 4.1f, 0xff35b4ff, 0xff1668f2); }
        for (int half = 0; half < (v > 0 ? 2 : 1); half++) { // the words are white where the water covers them
            k.c.save(); if (v > 0) k.c.clipRect(0, half == 1 ? y + 3 : 0, W, half == 1 ? H : y + 3); int a = half == 1 ? WHITE : ink, b = half == 1 ? 0xd0ffffff : sub, c = half == 1 ? WHITE : hue(BLUE);
            k.icon(0xe001, 17, c, 24.5f, 24.5f); k.say("Water", SEMI, 14, c, 37, 29.5f); float w = k.say(t, BIG, big, a, 15, 78); k.say(u, TEXT, 14, b, 19 + w, 78, W - 34 - w); k.c.restore(); }
        float by = H - 33, bx = W - 33; hit(W - 66, H - 66, 66, 66, "drink", "Drink a glass of water"); k.disc(bx, by, 19, v > .16f ? WHITE : hue(BLUE)); k.icon(0xe032, 18, v > .16f ? 0xff1a6ff0 : WHITE, bx, by); if (have > 0) { hit(0, H - 58, 62, 58, "undrink", "Take the last glass back"); k.disc(31, by + 2, 14, v > .12f ? 0x48ffffff : fill); k.icon(0xe033, 13, v > .12f ? WHITE : ink, 31, by + 2); }
    }
    private static String trim(double v) { String s = String.format(Locale.ROOT, "%.2f", v); return s.replaceAll("0+$", "").replaceAll("\\.$", ""); }
    private void focus() {
        long end = p.focusEnd(); int left = (int) Math.max(0, (end - p.now) / 1000), c = hue(INDIGO); float x = W / 2, y = oy, q = (W - 158) / 2; k.ring(x, y + 66, 45, 11, 1, al(c, .24f), al(c, .24f));
        if (left > 0) { double len = Plan.num(p.active(), "length", 1) / 1000; k.ring(x, y + 66, 45, 11, (float) Math.min(1, left / Math.max(1, len)), 0xff6f6cff, 0xffc86bff); hit(x - 60, y + 8, 120, 120, "stop", "Stop focus time and save it");
            if (real) { run = new Run(); run.x = x - 44; run.y = y + 47; run.w = 88; run.h = 34; run.size = left >= 3600 ? 16 : 21; run.hue = ink; run.end = end; } else k.say(left / 60 + ":" + String.format(Locale.ROOT, "%02d", left % 60), BIG, 23, ink, x - 45, y + 72, 90, MIDDLE);
            k.icon(0xe013, 13, sub, x, y + 90); k.say("Focus", SEMI, 13, c, q + 16, y + 142, 126, MIDDLE); return; }
        int[] v = p.lengths(); k.ring(x, y + 66, 45, 11, 1, 0xff6f6cff, 0xffc86bff); k.say(n(v[0]), BIG, 32, ink, x - 40, y + 72, 80, MIDDLE); k.icon(0xe014, 14, c, x, y + 90); hit(x - 60, y + 4, 120, 116, "focus", "Start " + v[0] + " minutes of focus time").arg = v[0];
        for (int i = 0; i < 3; i++) { float bx = q + 17 + i * 42; k.box(bx, y + 126, 40, 22, 11, i == 0 ? al(c, .28f) : fill); k.say(n(v[i]), SEMI, 13, i == 0 ? c : ink, bx, y + 141.6f, 40, MIDDLE); hit(bx - 1, y + 118, 42, 38, "focus", "Start " + v[i] + " minutes of focus time").arg = v[i]; }
    }
    private void habits() {
        List<JSONObject> all = Plan.list(p.data, "habits"), show = new ArrayList<>(); int due = 0, done = 0, t = p.today, c = hue(GREEN); int most = Math.max(4, (int) ((W - 20) / 82)); for (JSONObject h : all) if (Plan.due(h, t)) { due++; if (Plan.kept(h, t)) done++; if (show.size() < most) show.add(h); }
        for (JSONObject h : all) if (!Plan.due(h, t) && show.size() < most) show.add(h); // today's first
        head(0xe01a, GREEN, "Habits", due == 0 ? "" : done == due ? "All done" : done + " of " + due, oy); open("habits", "Open habits"); float cw = (W - 20) / most, y0 = oy; if (show.isEmpty()) { k.say("Small things, every day", SEMI, 16, ink, 100, y0 + 69, W - 116); k.say("Read 10 pages, stretch, no phone after 11", TEXT, 13, sub, 100, y0 + 89, W - 116); }
        for (int i = 0; i < most; i++) { float x = 10 + cw * i, cx = x + cw / 2, cy = y0 + 70;
            if (i >= show.size()) { if (i > show.size()) break; k.circle(cx, cy, 22, 6, fill); k.icon(0xe032, 15, sub, cx, cy); k.say("Add", TEXT, 12, sub, x + 2, y0 + 115, cw - 4, MIDDLE); break; }
            JSONObject h = show.get(i); String name = Plan.str(h, "name"); boolean on = Plan.kept(h, t); int got = 0, of = 0; for (int d = t - 6; d <= t; d++) { boolean y = Plan.kept(h, d); if (y) got++; if (y || Plan.due(h, d)) of++; }
            Hit q = hit(x, y0 + 38, cw, 118, "habit", (on ? "Not kept today: " : "Kept today: ") + name); q.id = Plan.str(h, "id"); q.day = t; k.circle(cx, cy, 22, 6, al(c, .22f)); float part = of > 0 ? (float) got / of : 0; if (part >= 1) k.circle(cx, cy, 22, 6, c); else k.ring(cx, cy, 22, 6, part, c, c);
            if (on) { k.disc(cx, cy, 14, c); k.icon(0xe034, 16, WHITE, cx, cy + .4f); } else if (!name.isEmpty()) k.say(name.substring(0, name.offsetByCodePoints(0, 1)).toUpperCase(Locale.getDefault()), SEMI, 17, ink, cx - 15, cy + 6, 30, MIDDLE);
            String one = name, two = null; if (k.wide(one, SEMI, 12) > cw - 5) for (int j = one.length() - 1; j > 0; j--) if (name.charAt(j) == ' ' && k.wide(name.substring(0, j), SEMI, 12) <= cw - 5) { one = name.substring(0, j); two = name.substring(j + 1); break; } // a long name takes two lines
            k.say(one, SEMI, 12, ink, x + 2, y0 + 115, cw - 4, MIDDLE); if (two != null) k.say(two, SEMI, 12, ink, x + 2, y0 + 129, cw - 4, MIDDLE); int s = Plan.streak(h, t); if (s > 1) { float w = k.wide(n(s), SEMI, 12) + 13, y = y0 + (two != null ? 145 : 132); k.icon(0xe002, 12.5f, hue(ORANGE), cx - w / 2 + 5, y - 4.4f); k.say(n(s), SEMI, 12, sub, cx - w / 2 + 13, y); } }
    }
    private void gogo() {
        int[] a = new int[2]; int s = p.score(a), m = p.minute; boolean night = m >= 1260 || m < 300, dusk = m >= 1020 && !night, dawn = m >= 300 && m < 480; int f = s >= 60 ? HAPPY : m >= 1200 && s >= 0 && s < 25 && !night ? CRY : night ? NAP : SIT; float by = H - 158, bx = (W - 158) / 2;
        if (night) k.box(0, 0, W, H, R, 0xff0f1538, 0xff39418f); else if (dusk) k.box(0, 0, W, H, R, 0xff5a4ad0, 0xffff9468); else if (dawn) k.box(0, 0, W, H, R, 0xff7f8cf5, 0xffffc49a); else k.box(0, 0, W, H, R, 0xff2f93f7, 0xffa9e2ff);
        if (night) for (float[] q : new float[][]{{98, 24, 1}, {118, 44, 1.4f}, {82, 58, .9f}, {140, 64, 1}, {26, 74, 1.1f}, {58, 88, .8f}, {128, 16, .8f}}) k.disc(q[0] / 158 * W, q[1], q[2], 0xd0ffffff); else k.disc(dawn || dusk ? 30 : W - 30, dawn || dusk ? by + 112 : 34, dawn || dusk ? 20 : 15, dawn || dusk ? 0xffffe0a8 : 0xfffff0b0);
        k.hill(W, H, R, bx + 34, by + 268, 144, night ? 0xff1d2a5c : dusk ? 0xff5d3b9a : 0xff4fbf73); k.hill(W, H, R, bx + 126, by + 292, 160, night ? 0xff16214a : dusk ? 0xff4a2f85 : 0xff37a862); k.dog(W / 2 + 17, H - 11, 90, f, true);
        k.say(s < 0 ? "Hi!" : a[1] == 0 ? "Drink up" : a[0] == a[1] ? "All done" : a[0] + " of " + a[1], BIG, 19, WHITE, 15, 32, W - 30); k.say(s < 0 ? "Any plans?" : a[1] == 0 || a[0] == a[1] ? "Good human" : "done today", TEXT, 12.5f, 0xe0ffffff, 15.5f, 49, W - 30); k.frame(0, 0, W, H, R, 1, 0x40ffffff, 0x18ffffff); open("today", "Open today");
    }
    private static final int[] FACE = {0x60a0a0b0, 0xffff6f61, 0xffffa24d, 0xffffd34d, 0xff9adf5c, 0xff3dd6a3};
    private void face(float x, float y, float r, int mood, boolean lit) {
        k.disc(x, y, r, lit ? FACE[mood] : al(FACE[mood], .45f)); int d = mood > 0 ? 0xd8352208 : 0xb0ffffff; float e = r * .34f, t = r * .13f; k.disc(x - e, y - r * .2f, r * .115f, d); k.disc(x + e, y - r * .2f, r * .115f, d);
        if (mood == 3 || mood == 0) k.line(x - e * .95f, y + r * .34f, x + e * .95f, y + r * .34f, t, d); else if (mood > 3) k.smile(x, mood == 4 ? y - r * .02f : y - r * .08f, mood == 4 ? r * .46f : r * .56f, t, mood == 4 ? .85f : 1.05f, true, d); else k.smile(x, mood == 1 ? y + r * .86f : y + r * .92f, r * .5f, t, mood == 1 ? .95f : .7f, false, d);
    }
    private static final String[] MOOD = {"Mood", "Rough", "Low", "Okay", "Good", "Great"};
    private void mood() {
        int m = p.mood(p.today); float x = W / 2, g = Math.min(34, (W - 23) / 5); head(0xe00c, YELLOW, MOOD[m], "", 0); open("journal", "Open the journal"); face(x, oy + 74, 31, m, true);
        for (int i = 1; i <= 5; i++) { float q = x + (i - 3) * g; face(q, oy + 130, 11, i, m == 0 || i == m); if (i == m) k.circle(q, oy + 130, 14, 1.6f, ink); hit(q - g / 2, oy + 108, g, H - oy - 108, "mood", "I feel " + MOOD[i].toLowerCase(Locale.ROOT)).arg = i; }
    }
    private static int shade(Occ o) { return Plan.on(o.it, "cal") ? RED : Plan.repeats(o.it) ? INDIGO : o.time >= 0 ? BLUE : TEAL; }
    private void week() {
        int t = p.today, a = p.startOfWeek(t); float w = (W - 20) / 7, y = 10; open("week", "Open the week");
        for (int i = 0; i < 7; i++) { int d = a + i; List<Occ> l = p.on(d); float x = 10 + i * w, m = x + w / 2; boolean now = d == t; if (now) k.box(x + 1.5f, y, w - 3, 62, 14, fill); k.say(Plan.words(d, "EEE"), now ? SEMI : TEXT, 11.5f, now ? hue(RED) : sub, x, y + 17, w, MIDDLE); if (now) k.disc(m, y + 34, 12, hue(RED)); k.say(n(Plan.date(d).getDayOfMonth()), SEMI, 15, now ? WHITE : d < t ? sub : ink, x, y + 39.4f, w, MIDDLE);
            int dots = Math.min(4, l.size()); for (int j = 0; j < dots; j++) k.disc(m - (dots - 1) * 2.9f + j * 5.8f, y + 53, 2, l.get(j).done ? faint : hue(shade(l.get(j)))); }
        float step = 23, q = y + 72; int room = Math.max(1, (int) ((H - q - 8) / step)); List<Occ> l = new ArrayList<>(); for (int d = t; d < a + 14 && l.size() < room; d++) for (Occ o : p.on(d)) if (!o.done && (d > t || o.time < 0 || o.time >= p.minute) && l.size() < room) l.add(o);
        k.box(16, q - 5, W - 32, .7f, .3f, fill); if (l.isEmpty()) k.say("Nothing planned for the next days", TEXT, 13.5f, sub, 16, q + 17, W - 32); step = Math.min(27, (H - q - 8) / room);
        for (int i = 0; i < l.size(); i++) { Occ o = l.get(i); float b = q + i * step, mid = b + step / 2; String c = (o.day == t ? "" : o.day == t + 1 ? "Tomorrow" : Plan.words(o.day, "EEE")) + (o.time >= 0 ? (o.day == t ? "" : " ") + p.clock(o.time) : o.day == t ? "Today" : ""); float cw = k.wide(c, TEXT, 12.5f) + 8; k.box(18, mid - 7, 3, 14, 1.5f, hue(shade(o))); k.say(o.title(), SEMI, 13.5f, ink, 28, mid + 4.8f, W - 44 - cw); k.say(c, TEXT, 12.5f, sub, W - 16 - cw, mid + 4.5f, cw, RIGHT); }
    }
    private void month() {
        java.time.LocalDate now = Plan.date(p.today); int y = now.getYear(), m = now.getMonthValue(), t = p.today, first = Plan.first(y, m), len = now.lengthOfMonth(), start = p.weekStart(), off = (Plan.weekday(first) - start + 7) % 7, lines = (off + len + 6) / 7; open("week", "Open the month"); hits.get(0).id = "month";
        float w = k.say(Plan.words(first, "MMMM"), BIG, 23, ink, 18, 40); k.say(n(y), TEXT, 23, faint, 24 + w, 40); float cw = (W - 24) / 7, y0 = 76, ch = (H - y0 - 46) / lines; for (int i = 0; i < 7; i++) k.say(Plan.words(Plan.first(2026, 11) + (i + start) % 7, "EEE"), SEMI, 11, sub, 12 + i * cw, 66, cw, MIDDLE);
        for (int i = 0; i < len; i++) { int d = first + i, c = (off + i) % 7, r = (off + i) / 7; List<Occ> l = p.on(d); float mid = 12 + c * cw + cw / 2, q = y0 + r * ch + ch * .38f; if (d == t) k.disc(mid, q, 14.5f, hue(RED)); k.say(n(i + 1), d == t ? SEMI : TEXT, 15, d == t ? WHITE : d < t ? sub : ink, mid - 20, q + 5.4f, 40, MIDDLE); int dots = Math.min(3, l.size()); for (int j = 0; j < dots; j++) k.disc(mid - (dots - 1) * 2.7f + j * 5.4f, q + 19, 1.8f, hue(shade(l.get(j)))); }
        k.box(18, H - 42, W - 36, .8f, .4f, fill); StringBuilder s = new StringBuilder(); for (Occ o : p.on(t)) if (!o.done) s.append(s.length() > 0 ? ", " : "").append(o.title()); w = k.say(Plan.words(t, "EEE d"), SEMI, 13.5f, hue(RED), 18, H - 18); k.say(s.length() > 0 ? s.toString() : "Nothing left today", TEXT, 13.5f, sub, 28 + w, H - 18, W - 46 - w);
    }
    private void goals() {
        int[][] c = {{0xffa06bff, 0xffff6fb5}, {0xffff6f8f, 0xffffa94d}, {0xff3d9bff, 0xff45d9c8}}; List<JSONObject> l = Plan.list(p.data, "goals"); head(0xe003, PURPLE, "Goals", "", 0); open("goals", "Open goals"); if (l.isEmpty()) { empty(0xe011, PURPLE, "What do you want from " + p.year() + "?", "Add a goal in the planner"); return; }
        int n = Math.min(l.size(), Math.max(1, (int) ((H - 44) / 36))); float step = Math.min(48, (H - 46) / Math.max(3, n)); for (int i = 0; i < n; i++) { JSONObject g = l.get(i); Plan.Part q = p.goal(g); float y = 42 + i * step, w = q.words.isEmpty() ? 0 : k.wide(q.words, TEXT, 12.5f) + 10; k.say(Plan.str(g, "title"), SEMI, 14, ink, 16, y + 14, W - 32 - w); if (w > 0) k.say(q.words, TEXT, 12.5f, sub, W - 16 - w, y + 14, w, RIGHT); bar(16, y + 21, W - 32, 7, Plan.on(g, "done") ? 1 : Math.max(0, q.part), c[i % 3][0], c[i % 3][1]); }
    }
    private void workout() {
        int t = p.today, a = p.startOfWeek(t), done = 0, all = 0, c = hue(GREEN); float y = oy; for (int i = 0; i < 7; i++) { boolean o = p.workoutOver(p.workoutDone(a + i), a + i), w = p.workoutPlan(a + i) != null; if (o) done++; if (o || w) all++; }
        JSONObject w = p.workoutPlan(t), s = p.workoutDone(t); if (s != null && Plan.list(s, "sets").isEmpty() && w == null) s = null; JSONObject use = s != null ? s : w; int want = Plan.sets(use), got = s == null ? 0 : Plan.list(s, "sets").size(); boolean over = p.workoutOver(s, t); float part = over ? 1 : want > 0 ? (float) got / want : 0; open("workout", "Open workout");
        k.ring(68, y + 79, 43, 11, 1, al(c, .22f), al(c, .22f)); k.ring(68, y + 79, 43, 11, Math.min(1, part), 0xff23c55e, 0xffb6e640); k.icon(use != null ? 0xe004 : 0xe009, 27, c, 68, y + (use != null ? 71 : 79)); if (use != null) k.say(got + "/" + Math.max(want, got), SEMI, 13.5f, ink, 28, y + 99, 80, MIDDLE);
        k.say("Workout", SEMI, 14, c, 132, y + 35); k.say(use != null ? Plan.str(use, "name") : p.workoutChoice(t).equals("rest") ? "Rest day" : "No workout", BIG, 20.5f, ink, 132, y + 62, W - 148); k.say(over ? "Well trained!" : all > 0 ? done + " of " + all + " this week" : "Choose your week", TEXT, 14, sub, 132, y + 83, W - 148); float g = Math.min(30, (W - 158) / 6.4f);
        for (int i = 0; i < 7; i++) { int d = a + i; boolean o = p.workoutOver(p.workoutDone(d), d), q = p.workoutPlan(d) != null; float x = 143 + i * g; if (o) k.disc(x, y + 119, 11, c); else if (q) k.disc(x, y + 119, 11, fill); if (d == t) k.circle(x, y + 119, 11.6f, 1.6f, c); k.say(Plan.words(d, "EEEEE"), SEMI, 11.5f, o ? WHITE : d == t ? c : q ? ink : faint, x - 11, y + 123.2f, 22, MIDDLE); }
    }
    private void year() {
        int t = p.today, y = p.year(), first = Plan.first(y, 1), good = 0; boolean[] f = p.good(y); for (int i = 0; i < f.length && first + i <= t; i++) if (f[i]) good++; int days = t < first ? first - t : first + f.length - t; String h = n(days); float o = oy; open("goals", "Open the year");
        k.say(h, BIG, h.length() > 2 ? 40 : 52, ink, 14, o + 62, 104); k.say((days == 1 ? "day " : "days ") + (t < first ? "until" : "left in"), TEXT, 13.5f, sub, 17, o + 84); k.say(n(y), SEMI, 13.5f, hue(RED), 17, o + 102); if (good > 0) { k.disc(21, o + 131.5f, 4, hue(GREEN)); k.say(good + " good", TEXT, 12.5f, sub, 30, o + 136); }
        float dx = (W - 122 - 14) / 30, dy = Math.min(14, (H - 34) / 11), top = (H - dy * 11) / 2, s = Math.min(2.4f, dx * .34f); for (int mo = 1, i = 0; mo <= 12; mo++) for (int q = 0; q < java.time.YearMonth.of(y, mo).lengthOfMonth(); q++, i++) { int d = first + i; k.disc(122 + q * dx, top + (mo - 1) * dy, d == t ? s * 1.5f : s, d == t ? hue(RED) : d < t && f[i] ? hue(GREEN) : d < t ? sub : al(faint, .62f)); }
    }
    private void coming() {
        List<Occ> l = p.coming(); open("week", "Open the week"); if (l.isEmpty()) { head(0xe007, RED, "Coming up", "", oy); empty(0xe005, RED, "Nothing ahead", "Exams, trips and deadlines show here"); return; }
        int room = Math.max(1, (int) ((H - 14) / 45.5f)), n = Math.min(room, l.size()); float step = Math.min(54, (H - 18) / Math.max(3, n)), y = l.size() < 3 && room >= 3 ? (H - n * step) / 2 : (H - n * step) / 2;
        for (int i = 0; i < n; i++, y += step) { Occ o = l.get(i); int d = o.day - p.today; float c = y + step / 2; k.box(14, c - 18.5f, 37, 37, 10, light ? 0xf0ffffff : 0xfff6f6fa); k.say(Plan.words(o.day, "MMM").toUpperCase(Locale.getDefault()), SEMI, 9, 0xfff0342b, 14, c - 7, 37, MIDDLE); k.say(n(Plan.date(o.day).getDayOfMonth()), SEMI, 18, 0xff17171c, 14, c + 11, 37, MIDDLE); k.say(o.title(), SEMI, 14.5f, ink, 63, c - 2.5f, W - 80); k.say((d == 1 ? "Tomorrow" : "In " + d + " days") + (o.time >= 0 ? ", " + p.clock(o.time) : ""), TEXT, 13, sub, 63, c + 14.5f, W - 80); }
    }
    private void later() {
        List<Occ> l = p.later(); head(0xe00e, TEAL, "Later", l.isEmpty() ? "" : n(l.size()), 0); open("week", "Open later"); if (l.isEmpty()) { empty(0xe00e, TEAL, "Nothing waiting", "Try: buy a mouse later"); return; }
        int room = Math.max(1, (int) ((H - 41 - 6) / 35)); float step = Math.min(40, (H - 41 - 6) / room); int n = Math.min(room, l.size()); rows(l, n, n, 41, step, false, TEAL);
    }
    private void time() {
        int t = p.today, top = 1, all = 0, c = hue(INDIGO); int[] v = new int[7]; for (int i = 0; i < 7; i++) { v[i] = p.focusOn(t - 6 + i); top = Math.max(top, v[i]); all += v[i]; } head(0xe024, INDIGO, "Focus week", "", 0); open("focus", "Open focus"); float y = oy;
        k.say(all >= 60 ? all / 60 + " h" : all + " min", BIG, 34, ink, 15, y + 82, 120); if (all >= 60 && all % 60 != 0) k.say("and " + all % 60 + " min", TEXT, 14, sub, 17, y + 103); k.say("Today " + v[6] + " min", SEMI, 13, c, 17, y + 139); float g = (W - 146 - 10) / 7, w = Math.min(24, g * .68f), high = H - 76;
        for (int i = 0; i < 7; i++) { float h = v[i] > 0 ? Math.max(12, high * v[i] / top) : 5, x = 146 + i * g; if (i == 6) k.box(x, H - 33 - h, w, h, Math.min(6, h / 2), 0xff7f7cff, 0xffb06bff); else k.box(x, H - 33 - h, w, h, Math.min(6, h / 2), al(c, v[i] > 0 ? .5f : .25f)); k.say(Plan.words(t - 6 + i, "EEEEE"), i == 6 ? SEMI : TEXT, 11.5f, i == 6 ? c : sub, x - 4, H - 16, w + 8, MIDDLE); }
    }
}
