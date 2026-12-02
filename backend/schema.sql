-- ============================================================
-- Signal Studio Forum, Supabase schema
-- Run this in: Supabase Dashboard -> SQL Editor -> New query -> paste -> Run
-- ============================================================

-- ---------- POSTS ----------
create table if not exists posts (
  id          bigint generated always as identity primary key,
  created_at  timestamptz not null default now(),
  -- Clerk user info (passed from the frontend; Clerk owns identity)
  author_id   text not null,            -- Clerk user id (e.g. user_xxx)
  author_name text not null default 'Anonymous',
  author_img  text,                     -- avatar url from Clerk
  -- content
  title       text not null,
  body        text not null default '',
  kind        text not null default 'message',  -- 'message' | 'pipeline'
  pipeline    text,                     -- optional pipeline description / JSON / link
  vote_count  integer not null default 0  -- denormalized for fast sorting
);

-- ---------- REPLIES ----------
create table if not exists replies (
  id          bigint generated always as identity primary key,
  created_at  timestamptz not null default now(),
  post_id     bigint not null references posts(id) on delete cascade,
  author_id   text not null,
  author_name text not null default 'Anonymous',
  author_img  text,
  body        text not null
);

-- ---------- VOTES ----------
-- one row per (user, post). Toggling handled in the app.
create table if not exists votes (
  id        bigint generated always as identity primary key,
  post_id   bigint not null references posts(id) on delete cascade,
  author_id text not null,
  unique (post_id, author_id)
);

-- ---------- INDEXES ----------
create index if not exists posts_created_idx on posts (created_at desc);
create index if not exists posts_votes_idx   on posts (vote_count desc);
create index if not exists replies_post_idx  on replies (post_id, created_at);

-- ============================================================
-- ROW LEVEL SECURITY
-- V1 approach: public read; inserts allowed (Clerk gates the UI).
-- Stage B will tighten writes via Clerk<->Supabase JWT so users can
-- only edit/delete their own rows. For now we allow open insert.
-- ============================================================
alter table posts   enable row level security;
alter table replies enable row level security;
alter table votes   enable row level security;

-- Everyone can read
create policy "posts read"   on posts   for select using (true);
create policy "replies read" on replies for select using (true);
create policy "votes read"   on votes   for select using (true);

-- Anyone can insert (UI is gated by Clerk sign-in; tightened in Stage B)
create policy "posts insert"   on posts   for insert with check (true);
create policy "replies insert" on replies for insert with check (true);
create policy "votes insert"   on votes   for insert with check (true);
create policy "votes delete"   on votes   for delete using (true);

-- Allow updating the denormalized vote_count
create policy "posts update votecount" on posts for update using (true) with check (true);
