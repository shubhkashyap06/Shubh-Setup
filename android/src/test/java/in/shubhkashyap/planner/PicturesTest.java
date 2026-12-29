package in.shubhkashyap.planner;

import static org.junit.Assert.assertTrue;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import java.io.File;
import java.io.FileOutputStream;
import java.nio.file.Files;
import java.time.LocalDateTime;
import java.time.ZoneId;
import java.util.Locale;
import java.util.TimeZone;
import org.json.JSONObject;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.GraphicsMode;

/** Draws every widget with a sample plan, in the sizes that home screens really give. With PICTURES=folder they are saved there. */
@RunWith(RobolectricTestRunner.class) @Config(sdk = 34) @GraphicsMode(GraphicsMode.Mode.NATIVE)
public class PicturesTest {
    static JSONObject sample() throws Exception { return new JSONObject(new String(Files.readAllBytes(new File("src/test/sample.json").toPath()), "UTF-8")).getJSONObject("data"); }
    static long at(int h, int m) { return LocalDateTime.of(2026, 12, 29, h, m).atZone(ZoneId.systemDefault()).toInstant().toEpochMilli(); }
    private static void save(Bitmap b, String name) throws Exception { String to = System.getenv("PICTURES"); if (to == null) return; new File(to).mkdirs(); try (FileOutputStream o = new FileOutputStream(new File(to, name + ".png"))) { b.compress(Bitmap.CompressFormat.PNG, 100, o); } }

    @Test public void widgets() throws Exception {
        TimeZone.setDefault(TimeZone.getTimeZone("Asia/Calcutta")); Locale.setDefault(Locale.forLanguageTag("en-IN")); Context c = RuntimeEnvironment.getApplication(); JSONObject s = sample();
        for (int look = 0; look < 2; look++) for (Tiles.Kind k : Tiles.Kind.values()) for (int size = 0; size < 2; size++) {
            float w = k.w > 200 ? (size == 0 ? 364 : 312) : size == 0 ? 172 : 146, h = k.h > 200 ? (size == 0 ? 412 : 330) : size == 0 ? 196 : 152; Tiles t = new Tiles(new Plan(s, at(10, 24)), k, w, h, look == 1, 0xff2a3a8e, false); Bitmap b = t.draw(c, 2);
            save(b, (look == 1 ? "light-" : "dark-") + size + "-" + k.name().toLowerCase(Locale.ROOT)); int solid = 0; for (int x = 0; x < b.getWidth(); x += 7) for (int y = 0; y < b.getHeight(); y += 7) if (b.getPixel(x, y) >>> 24 > 100) solid++; assertTrue(k + " is empty", solid > 100);
            for (Tiles.Hit q : t.hits) { assertTrue(k + " has a place outside: " + q.say, q.x > -6 && q.y > -8 && q.x + q.w < t.W + 7 && q.y + q.h < t.H + 9); assertTrue(k + ": " + q.say, q.w * t.z >= (k == Tiles.Kind.MOOD ? 24 : 29) && q.h * t.z >= 26 && !q.say.isEmpty()); }
        }
        JSONObject none = new JSONObject(); for (Tiles.Kind k : Tiles.Kind.values()) save(new Tiles(new Plan(none, at(15, 0)), k, k.w * 1.1f, k.h * 1.15f, false, 0xff2a3a8e, false).draw(c, 2), "none-" + k.name().toLowerCase(Locale.ROOT));
        Bitmap g = Bitmap.createBitmap(216 * 5, 216, Bitmap.Config.ARGB_8888); Canvas v = new Canvas(g); int i = 0; for (int f : new int[]{Ink.BELL, Ink.GYM, Ink.WATER, Ink.HAPPY, Ink.CRY}) v.drawBitmap(Remind.portrait(c, f), 216 * i++, 0, null); save(g, "portraits");
    }
}
