#!/usr/bin/env python3
"""
Sends the notification digests.

Two rules that matter more than the code:

  1. Nobody is emailed who did not ask. `digest` defaults to
     weekly on the record, but a record only exists once someone
     has opened the preferences, so silence is the default for
     anyone who never touched it.
  2. Every message carries a working one-click unsubscribe that
     needs no sign-in. A link that asks you to log in first is
     not an unsubscribe link.

    python3 tools/send_digest.py --kind daily
"""

import argparse
import json
import os
import sys
import urllib.request

API = os.environ.get("SITE_API", "https://eeg.studio/api")
KEY = os.environ.get("DIGEST_API_KEY", "")
MAIL_KEY = os.environ.get("MAIL_API_KEY", "")
MAIL_FROM = os.environ.get("MAIL_FROM", "Signal Studio <notifications@eeg.studio>")


def call(path, method="GET", payload=None):
    req = urllib.request.Request(API + path, method=method)
    req.add_header("authorization", "Bearer " + KEY)
    req.add_header("user-agent", "SignalStudio-digest/1.0")
    if payload is not None:
        req.add_header("content-type", "application/json")
        req.data = json.dumps(payload).encode()
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.loads(r.read().decode())


def body_for(name, items, kind, unsub_token):
    lines = [
        f"Hello {name},",
        "",
        f"Here is your {kind} summary from the Signal Studio forum.",
        "",
    ]
    for it in items:
        lines.append(f"  {it.get('title', '(untitled)')}")
        if it.get("excerpt"):
            lines.append(f"    {it['excerpt'][:140]}")
        lines.append(f"    https://eeg.studio/community/thread/?id={it.get('post_id', '')}")
        lines.append("")
    lines += [
        "---",
        "Change what you receive: https://eeg.studio/account/#privacy",
        f"Stop all of it in one click: https://eeg.studio/api/notify/unsubscribe?t={unsub_token}",
    ]
    return "\n".join(lines)


def send(to, subject, text):
    """Kept provider-agnostic on purpose. Fill in whichever you use;
    the shape below is what most transactional APIs expect."""
    if not MAIL_KEY:
        print(f"[dry run] would send to {to}: {subject}")
        return
    payload = {"from": MAIL_FROM, "to": [to], "subject": subject, "text": text}
    req = urllib.request.Request(
        os.environ.get("MAIL_ENDPOINT", "https://api.resend.com/emails"),
        method="POST", data=json.dumps(payload).encode())
    req.add_header("authorization", "Bearer " + MAIL_KEY)
    req.add_header("content-type", "application/json")
    with urllib.request.urlopen(req, timeout=30) as r:
        r.read()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--kind", choices=["daily", "weekly"], default="daily")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    if not KEY:
        print("DIGEST_API_KEY is not set; nothing to do.", file=sys.stderr)
        return 0

    try:
        data = call(f"/notify/digest?kind={args.kind}")
    except Exception as e:                                   # noqa: BLE001
        print(f"could not fetch the digest queue: {e}", file=sys.stderr)
        return 1

    sent = 0
    for person in data.get("recipients", []):
        items = person.get("items", [])
        if not items:
            continue                                        # nothing happened: no email
        text = body_for(person.get("name", "there"), items, args.kind,
                        person.get("unsub_token", ""))
        subject = f"Signal Studio: {len(items)} update" + ("s" if len(items) > 1 else "")
        if args.dry_run:
            print(f"--- {person.get('email')} ---\n{text}\n")
        else:
            send(person["email"], subject, text)
        sent += 1

    print(f"{sent} digest(s) sent")
    return 0


if __name__ == "__main__":
    sys.exit(main())
