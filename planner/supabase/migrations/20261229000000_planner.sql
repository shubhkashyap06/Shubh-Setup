-- What the planner keeps in Supabase. Run it once, in the SQL editor or with "supabase db push".
--
-- A plan is cut into small records (js/records.js): "items/m1x", "habits/k2f/log/2027-01-05". For each of them the newest
-- change wins, so two devices can work at the same time and offline. Everything lies in a schema that the web API does not
-- show. A signed-in person reaches only their own records, and only through planner_sync() and planner_leave() below.
create schema if not exists planner;
revoke all on schema planner from public;

create table if not exists planner.people (
  id uuid primary key references auth.users (id) on delete cascade,
  seq bigint not null default 0,                 -- the number of the newest change
  n int not null default 0,                      -- how many records there are
  calendar text,                                 -- the calendar made for the plans in Google, kept in case Google is connected again
  made timestamptz not null default now()
);
create table if not exists planner.records (
  person uuid not null references planner.people (id) on delete cascade,
  path text not null,
  t bigint not null,                             -- when it was changed, in milliseconds
  seq bigint not null,                           -- a device asks for everything after the last number it has seen
  gone boolean not null default false,           -- deleted things leave their name behind, so that other devices hear about it
  v jsonb, i int,                                -- the value, and its place in its list
  primary key (person, path)
);
create index if not exists records_new on planner.records (person, seq);

-- Google Calendar, for people who connected it. Only the calendar function gets here: it holds their key to Google
create table if not exists planner.google (
  person uuid primary key references planner.people (id) on delete cascade,
  token text not null, email text, zone text not null default 'UTC',
  days boolean not null default false,           -- also send plans that have a day but no time
  marks jsonb not null default '{}',             -- how far each calendar has been read
  pushed bigint not null default 0,              -- how far the plan has been sent
  ran timestamptz, problem text, lease timestamptz
);
create table if not exists planner.links (       -- which plan is which event
  person uuid not null references planner.people (id) on delete cascade,
  item text not null, cal text not null, event text not null, was text,
  primary key (person, item)
);
create unique index if not exists links_event on planner.links (person, cal, event);
create index if not exists links_none on planner.links (person) where was is null;

alter table planner.people enable row level security;
alter table planner.records enable row level security;
alter table planner.google enable row level security;
alter table planner.links enable row level security;

-- Puts changes in: [path, time] takes something out, [path, time, value] or [path, time, value, place] writes it.
-- lost: names of which a newer version is here already
create or replace function planner.write(who uuid, put jsonb, out top bigint, out lost text[]) language plpgsql set search_path = '' as $$
declare s bigint; fresh int;
begin
  insert into planner.people (id) values (who) on conflict do nothing;
  select seq into s from planner.people where id = who for update;            -- one device at a time
  with came as (
    select distinct on (r->>0) r->>0 as path, (r->>1)::bigint as t, jsonb_array_length(r) < 3 as gone, r->2 as v, (r->>3)::int as i, nr
    from jsonb_array_elements(put) with ordinality as x (r, nr) order by r->>0, (r->>1)::bigint desc
  ), won as (
    insert into planner.records as old (person, path, t, seq, gone, v, i) select who, path, t, s + nr, gone, v, i from came
    on conflict (person, path) do update set t = excluded.t, seq = excluded.seq, gone = excluded.gone, v = excluded.v, i = excluded.i where excluded.t > old.t
    returning path, xmax = 0 as added
  )
  select coalesce((select array_agg(path) from came where path not in (select path from won)), '{}'), (select count(*) from won where added) into lost, fresh;
  top := s + jsonb_array_length(put);
  update planner.people set seq = top, n = n + fresh where id = who;
end $$;

-- One exchange with a device: it sends its changes and gets what is new since the number it has seen
create or replace function public.planner_sync(since bigint default 0, put jsonb default '[]') returns jsonb language plpgsql security definer set search_path = '' as $$
declare
  who uuid := auth.uid(); clock bigint := floor(extract(epoch from clock_timestamp()) * 1000);
  was bigint; have int; top bigint; upto bigint; lost text[] := '{}'; got jsonb; more boolean := false; k int; cal jsonb;
begin
  if who is null then return jsonb_build_object('error', 'signin', 'now', clock); end if;
  if since is null or since < 0 or jsonb_typeof(put) is distinct from 'array' then return jsonb_build_object('error', 'refused', 'now', clock); end if;
  k := jsonb_array_length(put);
  select seq, n into was, have from planner.people where id = who;
  select jsonb_build_object('ran', floor(extract(epoch from g.ran) * 1000), 'problem', g.problem, 'email', g.email, 'days', g.days) into cal from planner.google g where g.person = who;
  if k > 0 then
    if k > 500 or exists (select 1 from jsonb_array_elements(put) r where jsonb_typeof(r) <> 'array' or jsonb_array_length(r) not between 2 and 4 or jsonb_typeof(r->0) <> 'string' or length(r->>0) not between 1 and 600
      or jsonb_typeof(r->1) <> 'number' or (r->>1)::numeric < 1 or (r->>1)::numeric > 9e15 or length((r->2)::text) > 400000) then return jsonb_build_object('error', 'refused', 'now', clock); end if;
    if exists (select 1 from jsonb_array_elements(put) r where (r->>1)::bigint > clock + 120000) then return jsonb_build_object('error', 'clock', 'now', clock); end if; -- a clock that runs ahead would win for ever
    if coalesce(have, 0) + k > 60000 then return jsonb_build_object('error', 'full', 'now', clock); end if;
    select w.top, w.lost into top, lost from planner.write(who, put) w; was := top - k;
  else top := coalesce(was, 0); was := top; end if;
  if since < was or cardinality(lost) > 0 then
    with page as (                                                              -- at most 500 records or 3 MB at once
      select path, t, gone, v, i, seq, row_number() over (order by seq) as nr, sum(coalesce(length(v::text), 0)) over (order by seq) as weight
      from planner.records where person = who and seq > since and seq <= was order by seq limit 501
    ), kept as (select * from page where nr <= 500 and (nr = 1 or weight <= 3000000)),
    out as (select path, t, gone, v, i, seq from kept union all select path, t, gone, v, i, null from planner.records where person = who and path = any (lost) and path not in (select path from kept))
    select coalesce(jsonb_agg(case when gone then jsonb_build_array(path, t) when i is null then jsonb_build_array(path, t, v) else jsonb_build_array(path, t, v, i) end), '[]'), max(seq), (select count(*) from page) > (select count(*) from kept)
      into got, upto, more from out;
  end if;
  return jsonb_strip_nulls(jsonb_build_object('seq', case when more then upto else top end, 'more', more, 'now', clock, 'cal', cal)) || jsonb_build_object('get', coalesce(got, '[]'));
end $$;

-- The person leaves: the synced copy, the connection to Google and the account go. The plans on their devices stay
create or replace function public.planner_leave() returns void language plpgsql security definer set search_path = '' as $$
begin
  if auth.uid() is null then return; end if;
  delete from planner.people where id = auth.uid();
  begin delete from auth.users where id = auth.uid(); exception when insufficient_privilege then null; end;
end $$;

-- For the calendar function: starts a run, and gives it everything it needs. Null when there is nothing to do or another run is busy
create or replace function public.planner_calendar_open(who uuid, change jsonb default null) returns jsonb language plpgsql security definer set search_path = '' as $$
declare g planner.google; top bigint;
begin
  if change ? 'token' then
    insert into planner.people (id) values (who) on conflict do nothing;
    insert into planner.google (person, token, email, zone) values (who, change->>'token', change->>'email', coalesce(change->>'zone', 'UTC'))
      on conflict (person) do update set token = excluded.token, email = excluded.email, zone = excluded.zone, problem = null, marks = '{}', pushed = 0, lease = null; -- connected again: look at everything once more
  end if;
  if change ? 'days' then update planner.google set days = (change->>'days')::boolean, pushed = 0 where person = who; end if;
  update planner.google set lease = now() + interval '3 minutes' where person = who and (lease is null or lease < now() or change ? 'force') returning * into g;
  if g.person is null then return null; end if;
  select seq into top from planner.people where id = who;
  return jsonb_build_object('google', to_jsonb(g), 'calendar', (select calendar from planner.people where id = who), 'top', top,
    'links', coalesce((select jsonb_agg(jsonb_build_array(item, cal, event, was)) from planner.links where person = who), '[]'),
    'items', coalesce((select jsonb_agg(jsonb_build_array(path, t, gone, v, seq)) from planner.records where person = who and path like 'items/%'), '[]'));
end $$;
-- ... and ends it: writes what came from Google, and notes how far it got
create or replace function public.planner_calendar_close(who uuid, result jsonb) returns jsonb language plpgsql security definer set search_path = '' as $$
declare lost text[] := '{}'; l jsonb;
begin
  if coalesce(jsonb_array_length(result->'put'), 0) > 0 then select w.lost into lost from planner.write(who, result->'put') w; end if;
  for l in select * from jsonb_array_elements(coalesce(result->'links', '[]')) loop    -- [item] is no event any more, [item, calendar, event, how both were]
    if jsonb_array_length(l) = 1 then delete from planner.links where person = who and item = l->>0;
    else delete from planner.links where person = who and cal = l->>1 and event = l->>2 and item <> l->>0;
      insert into planner.links (person, item, cal, event, was) values (who, l->>0, l->>1, l->>2, l->>3) on conflict (person, item) do update set cal = excluded.cal, event = excluded.event, was = excluded.was; end if;
  end loop;
  if result ? 'calendar' then update planner.people set calendar = result->>'calendar' where id = who; end if;
  if (result->>'leave')::boolean then delete from planner.links where person = who; delete from planner.google where person = who;
  else update planner.google set lease = null, ran = now(), problem = result->>'problem', marks = coalesce(result->'marks', marks), pushed = coalesce((result->>'pushed')::bigint, pushed) where person = who; end if;
  return to_jsonb(lost);
end $$;

-- Who may call what
revoke all on all tables in schema planner from public, anon, authenticated;
revoke all on function planner.write(uuid, jsonb), public.planner_sync(bigint, jsonb), public.planner_leave(), public.planner_calendar_open(uuid, jsonb), public.planner_calendar_close(uuid, jsonb) from public, anon, authenticated;
grant execute on function public.planner_sync(bigint, jsonb), public.planner_leave() to authenticated;
grant execute on function public.planner_calendar_open(uuid, jsonb), public.planner_calendar_close(uuid, jsonb) to service_role;
