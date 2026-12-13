"""
guard.py - decides who may open the desktop of this machine.

nginx (ss-guard.conf) listens on port 8080, the only port the provider
publishes. Before passing any request to the desktop it asks this guard,
on 127.0.0.1:8092, whether the request may go through.

  /_ss/login?t=<token>  the link made by eeg.studio for the owner, valid
                        a few minutes. If it is good, the browser gets a
                        cookie for 12 hours and goes to the desktop.
  /_ss/check            internal: 204 if the cookie is good, 401 if not.
  /_ss/expired          the page shown when there is no good cookie.

The token and the cookie are checked with SS_CONNECT_SECRET, which only
this machine and the site know.
"""
from __future__ import annotations

import os
import sys
from http.cookies import SimpleCookie
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ss_cloud as sc  # noqa: E402

COOKIE = "ss_cloud"

EXPIRED_PAGE = b"""<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><title>Signal Studio Cloud</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>body{font-family:system-ui,sans-serif;max-width:36em;margin:80px auto;padding:0 20px;color:#1b1b1b}
a{color:#1d4ed8}</style></head><body>
<h1 style="font-weight:400">This link has expired</h1>
<p>For your safety, the link that opens a cloud machine only works for a few minutes.</p>
<p>Open the machine again from <a href="https://eeg.studio/cloud/">eeg.studio/cloud</a>, or from the Cloud tab of the Signal Studio app.</p>
</body></html>"""


def make_handler(secret: str, session_id: str):
    class H(BaseHTTPRequestHandler):
        def _cookie_ok(self) -> bool:
            c = SimpleCookie(self.headers.get("cookie", ""))
            return COOKIE in c and sc.check_cookie(c[COOKIE].value, secret)

        def do_GET(self):
            u = urlparse(self.path)
            if u.path == "/_ss/check":
                self.send_response(204 if self._cookie_ok() else 401)
                self.end_headers()
                return
            if u.path == "/_ss/login":
                token = (parse_qs(u.query).get("t") or [""])[0]
                if not sc.check_connect_token(token, secret, session_id):
                    if self._cookie_ok():
                        self._redirect("/")
                    else:
                        self._expired()
                    return
                self.send_response(302)
                self.send_header("location", "/")
                self.send_header("set-cookie", f"{COOKIE}={sc.make_cookie(secret)}; Path=/; Max-Age=43200; HttpOnly; Secure; SameSite=Lax")
                self.send_header("cache-control", "no-store")
                self.end_headers()
                return
            self._expired()

        def _redirect(self, to):
            self.send_response(302)
            self.send_header("location", to)
            self.end_headers()

        def _expired(self):
            self.send_response(401)
            self.send_header("content-type", "text/html; charset=utf-8")
            self.send_header("content-length", str(len(EXPIRED_PAGE)))
            self.end_headers()
            self.wfile.write(EXPIRED_PAGE)

        def log_message(self, *a):
            pass

    return H


def main() -> int:
    secret, sid = sc.env("SS_CONNECT_SECRET"), sc.env("SS_SESSION_ID")
    if not secret or not sid:
        print("[ss-guard] SS_CONNECT_SECRET and SS_SESSION_ID are required: refusing everyone", flush=True)
    port = int(os.environ.get("SS_GUARD_PORT", "8092"))
    ThreadingHTTPServer(("127.0.0.1", port), make_handler(secret, sid)).serve_forever()
    return 0


if __name__ == "__main__":
    sys.exit(main())
