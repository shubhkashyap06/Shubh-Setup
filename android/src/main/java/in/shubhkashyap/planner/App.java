package in.shubhkashyap.planner;

import android.app.job.JobInfo;
import android.app.job.JobParameters;
import android.app.job.JobScheduler;
import android.app.job.JobService;
import android.content.ComponentName;
import android.content.Context;
import android.os.Build;

/** What happens around a change, and the sync while the app is closed. Nothing of this app keeps running in between. */
final class App {
    private static final int EVERY = 1, SOON = 2;
    private static final Runnable[] late = new Runnable[1];

    /** the plan has changed: the widgets, the notifications and the next alarm follow, once for several quick changes */
    static void changed(Context c) {
        Context a = c.getApplicationContext(); Store.MAIN.post(() -> { if (late[0] != null) Store.MAIN.removeCallbacks(late[0]); late[0] = () -> { late[0] = null; Store.WORK.execute(() -> refresh(a)); }; Store.MAIN.postDelayed(late[0], 120); });
    }
    static void refresh(Context c) { Widgets.all(c); Remind.tidy(c); Remind.plan(c); }

    /** every quarter of an hour, the least that Android allows, and only with a connection */
    static void periodic(Context c) {
        JobScheduler s = c.getSystemService(JobScheduler.class); if (!Store.of(c).syncing()) { s.cancel(EVERY); s.cancel(SOON); return; }
        if (s.getPendingJob(EVERY) == null) s.schedule(new JobInfo.Builder(EVERY, new ComponentName(c, Job.class)).setPeriodic(JobInfo.getMinPeriodMillis()).setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY).setPersisted(true).build());
    }
    /** right after a tap on a widget. Without a connection it waits for one */
    static void soon(Context c) {
        if (!Store.of(c).syncing()) return; JobInfo.Builder b = new JobInfo.Builder(SOON, new ComponentName(c, Job.class)).setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY);
        if (Build.VERSION.SDK_INT >= 31) b.setExpedited(true); else b.setMinimumLatency(1);
        JobScheduler s = c.getSystemService(JobScheduler.class); if (s.schedule(b.build()) != JobScheduler.RESULT_SUCCESS && Build.VERSION.SDK_INT >= 31) s.schedule(new JobInfo.Builder(SOON, new ComponentName(c, Job.class)).setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY).setMinimumLatency(1).build());
    }
    public static final class Job extends JobService {
        @Override public boolean onStartJob(JobParameters p) { Store s = Store.of(this); Store.NET.execute(() -> { String w = s.now(); Store.WORK.execute(() -> { refresh(this); jobFinished(p, !w.equals("ok") && !w.equals("off") && !w.equals("signin") && p.getJobId() == SOON); }); }); return true; }
        @Override public boolean onStopJob(JobParameters p) { return p.getJobId() == SOON; }
    }
}
