# backend/

`d1/` is the live schema, on Cloudflare D1. See `DATABASE.md` at
the repository root for why the move happened and how to run the
migration.

`schema.supabase.legacy.sql` is the previous Postgres schema,
kept for reference while the old project is still around. Delete
it once the migration is confirmed.

`functions/notify-email/` was a Supabase Edge Function. It has
not been ported; if you still want the email notification, it
becomes a route in `functions/api/[[route]].js` and a call to
whichever mail provider you pick.
