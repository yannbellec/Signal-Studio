// Supabase Edge Function: send email on new reply via Resend.
// Triggered by a Database Webhook on table `notifications` (INSERT).
// Deploy: supabase functions deploy notify-email --no-verify-jwt
// Set secret: supabase secrets set RESEND_API_KEY=re_xxx

import { serve } from "https://deno.land/std@0.224.0/http/server.ts";

const RESEND_API_KEY = Deno.env.get("RESEND_API_KEY")!;
const FROM = "Signal Studio <onboarding@resend.dev>"; // change to your verified domain later

serve(async (req) => {
  try {
    const payload = await req.json();
    // Database Webhook sends { type, table, record, ... }
    const rec = payload.record || payload;
    // We need recipient email. notifications stores user_id (Clerk id), not email.
    // For MVP: include email in the notification via a join, or pass it through.
    // Here we expect an `email` field; if absent, skip silently.
    const to = rec.email;
    const actor = rec.actor_name || "Someone";
    if (!to) return new Response("no email", { status: 200 });

    const r = await fetch("https://api.resend.com/emails", {
      method: "POST",
      headers: {
        "Authorization": `Bearer ${RESEND_API_KEY}`,
        "Content-Type": "application/json",
      },
      body: JSON.stringify({
        from: FROM,
        to,
        subject: `${actor} replied to your post on Signal Studio`,
        html: `<p><strong>${actor}</strong> replied to your post.</p><p><a href="https://eeg.studio/forum.html">View on the forum -></a></p>`,
      }),
    });
    const out = await r.text();
    return new Response(out, { status: r.ok ? 200 : 500 });
  } catch (e) {
    return new Response(String(e), { status: 500 });
  }
});
