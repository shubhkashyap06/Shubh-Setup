# Shubh Planner

The planner of [Shubh Setup](../README.md), as a website of your own. You can install it on a phone and a laptop like an app, and it works without internet. With a free database of your own, all your devices show the same plans, and Google Calendar goes both ways.

![The planner on a laptop and a phone, and the phone's widgets](../docs/planner.jpg)

## Put it on the web

You need this project on your GitHub, and a free [Vercel](https://vercel.com) account.

1. In Vercel, press **Add New**, then **Project**, and import this repository.
2. Under **Root Directory**, choose `planner`. Leave everything else as it is.
3. Press **Deploy**.

That is your planner's address. Open it and install it: in Chrome or Edge with **Install** in Settings, on an iPhone with **Share**, then **Add to Home Screen**. Each time this repository changes, Vercel updates the site by itself.

Any other host for plain files works too, because nothing here has to run on a server.

## Sync

Until you do this, each device keeps its own plans. It takes about 20 minutes, once, and everything is free.

You will move between two websites: **Supabase** keeps your plans, and **Google** lets you sign in and shares your calendar.

### 1. Make the database

1. On [supabase.com](https://supabase.com/dashboard), press **New project**. Pick a region near you, such as Mumbai.
2. Open **SQL Editor**. Copy everything in [this file](supabase/migrations/20261229000000_planner.sql) into it and press **Run**.
3. Open **Authentication**, then **Sign In / Providers**, then **Google**. Copy the **Callback URL** you see there. Leave the page open.

### 2. Let Google know your planner

1. On [console.cloud.google.com](https://console.cloud.google.com), make a new project.
2. Search for **Google Calendar API** and press **Enable**.
3. Open **Google Auth Platform** and press **Get started**. Name it Planner, enter your email, and choose **External**.
4. Under **Audience**, press **Publish app**. Without this, Google ends the calendar connection every 7 days.
5. Under **Clients**, press **Create client** and choose **Web application**. Under **Authorized redirect URIs**, add the callback URL from Supabase. Press **Create**.
6. Copy the **client ID** and the **client secret** into the Google page in Supabase that you left open. Switch Google on and press **Save**.

### 3. Say where people may come back to

In Supabase, open **Authentication**, then **URL Configuration**.

- **Site URL**: the address of your planner, such as `https://my-planner.vercel.app`
- **Redirect URLs**: add these three, with your own address in the first one

```
https://my-planner.vercel.app/**
http://127.0.0.1:*/**
shubhplanner://signin
```

The first is for the website, the second for the laptop app and the third for the phone app.

### 4. Connect Google Calendar

Skip this if you do not want your calendar in the planner.

1. In Supabase, open **Edge Functions**, then **Secrets**, and add two: `GOOGLE_CLIENT_ID` and `GOOGLE_CLIENT_SECRET`, with the values from Google.
2. Upload the function. On a computer with [Node](https://nodejs.org), in this folder:

```sh
npx supabase login
npx supabase functions deploy calendar --use-api --project-ref YOUR-PROJECT
```

`YOUR-PROJECT` is the part before `.supabase.co` in your project's address.

Without a computer: in **Edge Functions**, press **Deploy a new function**, then **Via Editor**. Name it `calendar`, paste [index.ts](supabase/functions/calendar/index.ts), add a second file `calendar.js` with [this text](supabase/functions/calendar/calendar.js), and deploy. Then open the function and switch **Verify JWT** off. The function checks for itself who is calling.

### 5. Tell the planner

In Supabase, open **Project Settings**, then **API Keys**. Put the project's address and the **publishable** key into [`config.json`](config.json) on GitHub:

```json
{
  "url": "https://YOUR-PROJECT.supabase.co",
  "key": "sb_publishable_..."
}
```

Both may be public. **Never put the secret key or the Google client secret into a file here.**

A minute later, open your planner, go to **Settings** and press **Sign in with Google**. Google may say that it has not verified the app. That is normal for an app of your own: press **Advanced**, then **Go to**.

In the phone app and the laptop app, open **Settings**, type the address of your planner once, and sign in with the same Google account.

### Only for you

Everyone who opens your planner can sign in and gets their own, separate plans in your database. To keep it to yourself, sign in once. Then switch off **Allow new users to sign up** in Supabase, under **Authentication**, **Sign In / Providers**.

## Good to know

- **Two changes at the same time:** for each plan, habit or glass of water, the newest change wins. Work you do without internet waits and goes out later.
- **Google events** show in the planner, and you can move, rename and tick them there. If you delete one in the planner, it stays in Google.
- **Your plans** go into a second Google calendar called Planner, if they have a time. Your own calendar is not filled with them.
- **What is stored:** your plans are in your own Supabase database, where you can read them. The key to your calendar is there too, in a place that no app can read. Nothing goes to anyone else.
- **To leave:** press **Sign out**, then **Delete my account** in Settings. That removes the synced copy. Each device keeps the plans it has.
- A free Supabase project falls asleep after a week in which nobody used it. Wake it in the Supabase dashboard.

| The planner says | What to do |
|---|---|
| This site is not connected to a database yet | `config.json` is still empty. See step 5 |
| The database is not ready yet | Run the SQL file. See step 1 |
| Google did not finish signing you in | Check the callback URL in Google and the redirect URLs in Supabase. See steps 2 and 3 |
| The Google key is missing on the server | Add the two secrets and the function. See step 4 |
| Google ended the connection | Press **Publish app** in Google, then connect the calendar again |

## For developers

Plain JavaScript, no framework and no build step. `node tools/stamp.mjs` after a change tells installed planners that there is something new. Vercel does that by itself.

| File | What is in it |
|---|---|
| `index.html`, `styles.css`, `js/` | The planner |
| `js/records.js` | Cuts a plan into small records, so that two devices can change different things |
| `js/sync.js`, `js/account.js` | The sync, and signing in |
| `js/connect.js`, `js/host.js` | Its place in Settings, and the planner inside the laptop and phone apps |
| `sw.js`, `manifest.webmanifest` | Working offline and being installed |
| `supabase/migrations` | The database: tables nobody can reach directly, and one function that syncs |
| `supabase/functions/calendar` | Google Calendar, both ways |

```sh
node serve.mjs          # http://localhost:8080, with a stand-in for Supabase and Google, so sync works at once
npm test                # needs nothing else
```

`CLOUD`, `CLOUD_KEY` and `CLOUD_PROVIDER` run the same tests against a real Supabase.

The photo is by [Lukas Seitz](https://unsplash.com/photos/a-green-and-purple-aurora-above-a-snowy-mountain-hKEkRTw8E80) on Unsplash. The type is [Albert Sans](https://github.com/usted/Albert-Sans) (SIL Open Font License). The body comes from [react-native-body-highlighter](https://github.com/HichamELBSI/react-native-body-highlighter) (MIT, © 2022 ELABBASSI Hicham). The licences are in `fonts` and `img`.
