package in.shubhkashyap.planner;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertTrue;

import android.content.Context;
import java.util.ArrayList;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;

/** The planner page and the widgets change the plan at the same moment: nothing of either is lost. */
@RunWith(RobolectricTestRunner.class) @Config(sdk = 34)
public class StoreTest {
    private static JSONObject item(String id, String title) throws Exception { return new JSONObject().put("id", id).put("title", title).put("date", "2027-01-05").put("time", 540).put("done", false); }
    private static List<String> titles(JSONObject d) throws Exception { List<String> l = new ArrayList<>(); JSONArray a = d.getJSONArray("items"); for (int i = 0; i < a.length(); i++) l.add(a.getJSONObject(i).getString("title") + (a.getJSONObject(i).optBoolean("done") ? " done" : "")); return l; }
    private static JSONObject data(String text) throws Exception { return new JSONObject(text).getJSONObject("data"); }
    private static String wrap(JSONObject d) throws Exception { return new JSONObject().put("app", "ambitious-planner").put("v", 1).put("data", d).toString(); }

    @Test public void both() throws Exception {
        Context c = RuntimeEnvironment.getApplication(); Store s = Store.of(c); JSONObject d = new JSONObject().put("profile", new JSONObject().put("name", "Shubh")).put("items", new JSONArray().put(item("a", "One")).put(item("b", "Two")));
        s.take(wrap(d)); String first = s.text(); s.first(first); int day = Plan.read("2027-01-05");
        // the page has the plan open; a widget ticks something; the page, which does not know that yet, saves another change
        JSONObject page = data(first); page.getJSONArray("items").getJSONObject(1).put("title", "Two, changed"); page.getJSONArray("items").put(item("c", "Three")); s.change(p -> p.tick("a", day)); s.change(p -> p.drink(250)); s.fromPage(0, wrap(page));
        assertEquals(List.of("One done", "Two, changed", "Three"), titles(data(s.text()))); assertEquals(1, data(s.text()).getJSONObject("water").length());
        // it hears of the new plan, takes something out, and that counts
        String now = s.text(); int rev = s.give(now); page = data(now); page.getJSONArray("items").remove(1); s.fromPage(rev, wrap(page)); assertEquals(List.of("One done", "Three"), titles(data(s.text()))); assertEquals(1, data(s.text()).getJSONObject("water").length());
        // two saves in a row from the same page, and between them a widget takes a tick back that the page still shows
        page.getJSONArray("items").getJSONObject(1).put("title", "Three!"); s.fromPage(rev, wrap(page)); s.change(p -> p.tick("a", day)); page.getJSONArray("items").put(item("d", "Four")); s.fromPage(rev, wrap(page)); assertEquals(List.of("One", "Three!", "Four"), titles(data(s.text())));
        // a page that knows no plan yet takes nothing away
        s.first(null); s.fromPage(0, wrap(new JSONObject().put("profile", new JSONObject()).put("items", new JSONArray().put(item("e", "Five"))))); List<String> l = titles(data(s.text())); assertTrue(l.toString(), l.containsAll(List.of("One", "Three!", "Four", "Five"))); assertEquals(4, l.size()); assertEquals("Shubh", data(s.text()).getJSONObject("profile").getString("name"));
    }
}
