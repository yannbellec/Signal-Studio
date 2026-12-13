"""
Tests of the cloud machine agent and guard, against a fake eeg.studio
API and a fake Signal Studio command socket. Standard library only.

    python3 -m unittest discover -s docker/cloud/tests -v
"""
from __future__ import annotations

import base64
import hashlib
import hmac
import json
import shutil
import socket
import subprocess
import sys
import tempfile
import threading
import time
import unittest
import urllib.request
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE.parent / "agent"))
import ss_cloud as sc  # noqa: E402
import agent as ag  # noqa: E402
import guard as gd  # noqa: E402


def token_for(secret: str, sid: str, exp: int) -> str:
    payload = base64.urlsafe_b64encode(json.dumps({"sid": sid, "exp": exp}).encode()).decode().rstrip("=")
    return payload + "." + hmac.new(secret.encode(), payload.encode(), hashlib.sha256).hexdigest()


# ---------- a fake /api/cloud ----------------------------------------

class FakeSite:
    def __init__(self):
        self.files: dict[str, bytes] = {}
        self.calls: list[str] = []
        self.actions: list[str] = []          # what the next heartbeats answer
        self.wait_states: list[str] = []
        self.jobs: list[dict] = []
        self.progress: list[tuple] = []
        self.done: dict = {}
        self.stopped = False
        self.uploads: dict = {}
        site = self

        class H(BaseHTTPRequestHandler):
            def _json(self, code, obj):
                data = json.dumps(obj).encode()
                self.send_response(code)
                self.send_header("content-type", "application/json")
                self.send_header("content-length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)

            def _body(self):
                n = int(self.headers.get("content-length") or 0)
                return self.rfile.read(n) if n else b""

            def _auth(self):
                return self.headers.get("authorization") == "Bearer sa_test"

            def do_GET(self):
                u = urlparse(self.path); q = parse_qs(u.query)
                site.calls.append("GET " + u.path)
                if not self._auth():
                    return self._json(401, {"ok": False, "error": "unknown machine"})
                if u.path == "/api/cloud/files":
                    pre = (q.get("prefix") or [""])[0]
                    return self._json(200, {"items": [{"path": p, "size": len(b)} for p, b in site.files.items() if p.startswith(pre)]})
                if u.path == "/api/cloud/files/get":
                    b = site.files[q["path"][0]]
                    self.send_response(200); self.send_header("content-length", str(len(b))); self.end_headers(); self.wfile.write(b)
                    return
                if u.path == "/api/cloud/agent/jobs/next":
                    return self._json(200, {"job": site.jobs.pop(0) if site.jobs else None})
                return self._json(404, {})

            def do_PUT(self):
                u = urlparse(self.path); q = parse_qs(u.query)
                site.calls.append("PUT " + u.path)
                body = self._body()
                if u.path == "/api/cloud/files/put":
                    site.files[q["path"][0]] = body
                    return self._json(201, {"ok": True})
                if u.path == "/api/cloud/files/upload/part":
                    site.uploads.setdefault(q["upload_id"][0], {})[int(q["n"][0])] = body
                    return self._json(200, {"part": {"partNumber": int(q["n"][0]), "etag": "e"}})
                return self._json(404, {})

            def do_DELETE(self):
                u = urlparse(self.path); q = parse_qs(u.query)
                site.calls.append("DELETE " + q["path"][0])
                site.files.pop(q["path"][0], None)
                return self._json(200, {"ok": True})

            def do_POST(self):
                u = urlparse(self.path)
                site.calls.append("POST " + u.path)
                body = json.loads(self._body() or b"{}")
                if not self._auth():
                    return self._json(401, {"ok": False})
                p = u.path.replace("/api/cloud", "")
                if p == "/agent/hello":
                    return self._json(200, {"session": {"machine": "gpu-standard", "state": "running"}})
                if p == "/agent/heartbeat":
                    action = site.actions.pop(0) if site.actions else "continue"
                    ws = site.wait_states.pop(0) if site.wait_states else ""
                    return self._json(200, {"action": action, "reason": "user" if action != "continue" else "",
                                            "balance_cents": 500, "minutes_left": 300, "wait_for_state": ws})
                if p == "/agent/stopped":
                    site.stopped = True
                    return self._json(200, {"ok": True})
                if p.startswith("/agent/jobs/") and p.endswith("/progress"):
                    site.progress.append((body.get("progress"), body.get("log", "")[-80:]))
                    return self._json(200, {"cancel": False})
                if p.startswith("/agent/jobs/") and p.endswith("/done"):
                    site.done = body
                    return self._json(200, {"ok": True})
                if p == "/files/upload/start":
                    return self._json(200, {"upload_id": "u1", "part_size": 4})
                if p == "/files/upload/complete":
                    parts = site.uploads.pop(body["upload_id"])
                    site.files[body["path"]] = b"".join(parts[k] for k in sorted(parts))
                    return self._json(200, {"ok": True})
                return self._json(404, {})

            def log_message(self, *a):
                pass

        self.srv = ThreadingHTTPServer(("127.0.0.1", 0), H)
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()
        self.base = f"http://127.0.0.1:{self.srv.server_address[1]}/api/cloud"

    def close(self):
        self.srv.shutdown()


# ---------- a fake Signal Studio command socket ------------------------

class FakeApp:
    def __init__(self, token: str, exports: Path):
        self.token = token
        self.exports = exports
        self.cmds: list[dict] = []
        self.running_polls = 0
        self.sock = socket.socket()
        self.sock.bind(("127.0.0.1", 0))
        self.sock.listen(16)
        self.port = self.sock.getsockname()[1]
        threading.Thread(target=self._serve, daemon=True).start()

    def _serve(self):
        while True:
            try:
                c, _ = self.sock.accept()
            except OSError:
                return
            with c:
                buf = b""
                while b"\n" not in buf:
                    chunk = c.recv(65536)
                    if not chunk:
                        break
                    buf += chunk
                cmd = json.loads(buf.split(b"\n")[0])
                self.cmds.append(cmd)
                c.sendall((json.dumps(self._answer(cmd)) + "\n").encode())

    def _answer(self, cmd):
        if cmd.get("token") != self.token:
            return {"error": "Unauthorized"}
        name = cmd["cmd"]
        if name == "get_state":
            running = False
            if any(x["cmd"] == "run_pipeline" for x in self.cmds) and self.running_polls < 1:
                self.running_polls += 1
                running = True
            return {"cards": [{"id": 1}, {"id": 2}], "pipeline_running": running, "import_running": False, "status": "ok"}
        if name == "run_pipeline":
            self.exports.mkdir(parents=True, exist_ok=True)
            (self.exports / "erp.csv").write_text("t,uv\n0,1\n")
            return {"ok": True}
        if name == "get_plot_json":
            return {"kind": "erp", "json": {"x": [1]}} if cmd["node_id"] == 2 else {"error": "not a plot"}
        if name == "get_console":
            return {"console": "run finished"}
        if name == "save_graph":
            Path(cmd["path"]).write_text("{}")
            return {"ok": True}
        return {"ok": True}

    def close(self):
        self.sock.close()


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.site = FakeSite()
        self.api = sc.Api(self.site.base, "sa_test")
        self._old = (sc.STATE_DIR, sc.MANIFEST_FILE, sc.READY_FILE, sc.SESSION_FILE, sc.CLOUD_DIR, sc.HOME)
        sc.STATE_DIR = self.tmp / ".ss-cloud"
        sc.MANIFEST_FILE = sc.STATE_DIR / "manifest.json"
        sc.READY_FILE = sc.STATE_DIR / "ready"
        sc.SESSION_FILE = sc.STATE_DIR / "session.json"
        sc.CLOUD_DIR = self.tmp / "Cloud"
        sc.HOME = self.tmp

    def tearDown(self):
        sc.STATE_DIR, sc.MANIFEST_FILE, sc.READY_FILE, sc.SESSION_FILE, sc.CLOUD_DIR, sc.HOME = self._old
        self.site.close()
        shutil.rmtree(self.tmp, ignore_errors=True)


class Tokens(unittest.TestCase):
    def test_connect_token(self):
        now = time.time()
        t = token_for("k", "s1", int(now) + 60)
        self.assertTrue(sc.check_connect_token(t, "k", "s1", now))
        self.assertFalse(sc.check_connect_token(t, "other", "s1", now))
        self.assertFalse(sc.check_connect_token(t, "k", "s2", now))
        self.assertFalse(sc.check_connect_token(t, "k", "s1", now + 120))
        self.assertFalse(sc.check_connect_token(t[:-1] + "0", "k", "s1", now))
        self.assertFalse(sc.check_connect_token("", "k", "s1", now))

    def test_cookie(self):
        c = sc.make_cookie("k", hours=1, now=1000)
        self.assertTrue(sc.check_cookie(c, "k", now=1000))
        self.assertFalse(sc.check_cookie(c, "k", now=1000 + 3601))
        self.assertFalse(sc.check_cookie(c, "x", now=1000))
        self.assertFalse(sc.check_cookie("123.abc", "k", now=0))

    @unittest.skipUnless(shutil.which("node"), "node not installed")
    def test_token_made_by_the_site_is_accepted(self):
        js = ("import { connectToken } from '%s';"
              "const t = await connectToken({ id: 'sid-1', connect_secret: 'sec' });"
              "console.log(t);") % (ROOT / "backend/cloud/sessions.js").as_uri()
        out = subprocess.run(["node", "--input-type=module", "-e", js], capture_output=True, text=True, timeout=60)
        self.assertEqual(out.returncode, 0, out.stderr)
        self.assertTrue(sc.check_connect_token(out.stdout.strip(), "sec", "sid-1"))


class Guard(unittest.TestCase):
    def setUp(self):
        self.srv = ThreadingHTTPServer(("127.0.0.1", 0), gd.make_handler("sec", "sid"))
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()
        self.base = f"http://127.0.0.1:{self.srv.server_address[1]}"

    def tearDown(self):
        self.srv.shutdown()

    def _get(self, path, cookie=""):
        class NoRedirect(urllib.request.HTTPRedirectHandler):
            def redirect_request(self, *a, **k):
                return None
        op = urllib.request.build_opener(NoRedirect)
        req = urllib.request.Request(self.base + path, headers={"cookie": cookie} if cookie else {})
        try:
            r = op.open(req)
            return r.status, r.headers
        except urllib.error.HTTPError as e:
            return e.code, e.headers

    def test_login_then_check(self):
        self.assertEqual(self._get("/_ss/check")[0], 401)
        code, h = self._get("/_ss/login?t=" + token_for("sec", "sid", int(time.time()) + 60))
        self.assertEqual(code, 302)
        cookie = h.get("set-cookie").split(";")[0]
        self.assertIn("HttpOnly", h.get("set-cookie"))
        self.assertEqual(self._get("/_ss/check", cookie)[0], 204)

    def test_bad_or_old_link(self):
        self.assertEqual(self._get("/_ss/login?t=" + token_for("sec", "sid", int(time.time()) - 5))[0], 401)
        self.assertEqual(self._get("/_ss/login?t=" + token_for("bad", "sid", int(time.time()) + 60))[0], 401)
        self.assertEqual(self._get("/_ss/expired")[0], 401)


class Sync(Base):
    def test_pull_then_push(self):
        self.site.files = {"Signal Studio/a.txt": b"aaa", "data/b.edf": b"bbbb", "jobs/x/in/g.json": b"{}"}
        n = sc.pull_all(self.api, sc.CLOUD_DIR, log=lambda *a: None)
        self.assertEqual(n, 2)
        self.assertEqual((sc.CLOUD_DIR / "data/b.edf").read_bytes(), b"bbbb")
        self.assertFalse((sc.CLOUD_DIR / "jobs").exists())
        # nothing changed: nothing sent
        self.assertEqual(sc.push_changes(self.api, sc.CLOUD_DIR, log=lambda *a: None), (0, 0))
        # one new, one changed, one removed
        (sc.CLOUD_DIR / "new.txt").write_text("n")
        time.sleep(1.1)
        (sc.CLOUD_DIR / "Signal Studio/a.txt").write_text("changed")
        (sc.CLOUD_DIR / "data/b.edf").unlink()
        up, rm = sc.push_changes(self.api, sc.CLOUD_DIR, log=lambda *a: None)
        self.assertEqual((up, rm), (2, 1))
        self.assertEqual(self.site.files["Signal Studio/a.txt"], b"changed")
        self.assertNotIn("data/b.edf", self.site.files)
        self.assertIn("jobs/x/in/g.json", self.site.files)  # never touched

    def test_file_added_on_the_site_meanwhile_is_kept(self):
        sc.pull_all(self.api, sc.CLOUD_DIR, log=lambda *a: None)
        self.site.files["from-web.edf"] = b"w"
        sc.push_changes(self.api, sc.CLOUD_DIR, log=lambda *a: None)
        self.assertIn("from-web.edf", self.site.files)

    def test_big_file_goes_in_parts(self):
        big = self.tmp / "big.bin"
        big.write_bytes(b"0123456789")
        self.api.single_max = 4          # the fake site answers part_size 4
        self.api.upload("big.bin", big)
        self.assertEqual(self.site.files["big.bin"], b"0123456789")
        self.assertEqual(self.site.calls.count("PUT /api/cloud/files/upload/part"), 3)


class Settings(Base):
    def test_prepare_app_settings(self):
        cfg = self.tmp / ".config" / "Signal Studio"
        (cfg / "editor_settings").mkdir(parents=True)
        (cfg / "editor_settings/runtime_settings.json").write_text(json.dumps({"mcpServerEnabled": False, "cpuThreads": 4}))
        ag.prepare_app_settings(cfg, sc.CLOUD_DIR, self.tmp)
        s = json.loads((cfg / "editor_settings/runtime_settings.json").read_text())
        self.assertTrue(s["mcpServerEnabled"])
        self.assertEqual(s["cpuThreads"], 4)
        link = self.tmp / "Documents" / "Signal Studio"
        self.assertTrue(link.is_symlink())
        self.assertEqual(link.resolve(), (sc.CLOUD_DIR / "Signal Studio").resolve())


class Lifecycle(Base):
    def test_start_wait_beat_and_stop(self):
        self.site.files = {"a.txt": b"1"}
        self.site.wait_states = ["stopping", "stopped"]
        self.site.actions = ["continue", "continue", "save_and_stop"]
        old = (ag.HEARTBEAT_S, ag.prepare_app_settings, ag.idle_seconds)
        ag.HEARTBEAT_S = 0.05
        ag.prepare_app_settings = lambda *a, **k: None
        ag.idle_seconds = lambda: 12
        try:
            a = ag.Agent(self.api, "sid", "desktop", wait_for="old")
            orig_wait = a.wait_previous
            def quick(max_s=900):
                end = time.time() + 5
                while time.time() < end:
                    hb = a.api.json("POST", "/agent/heartbeat", {"idle_seconds": 0, "busy": True})
                    if hb.get("wait_for_state") in ("stopped", "failed", ""):
                        return
                    time.sleep(0.05)
            a.wait_previous = quick
            a.start()
            self.assertTrue(sc.READY_FILE.exists())
            (sc.CLOUD_DIR / "made-in-cloud.txt").write_text("saved")
            a.loop()
        finally:
            ag.HEARTBEAT_S, ag.prepare_app_settings, ag.idle_seconds = old
        self.assertTrue(self.site.stopped)
        self.assertEqual(self.site.files.get("made-in-cloud.txt"), b"saved")
        self.assertEqual(a.status["state"], "stopped")
        self.assertEqual(self.site.calls[0], "POST /api/cloud/agent/hello")
        self.assertIsNotNone(orig_wait)

    def test_closed_session_ends_the_loop(self):
        bad = sc.Api(self.site.base, "sa_wrong")
        a = ag.Agent(bad, "sid", "desktop")
        old = ag.HEARTBEAT_S
        ag.HEARTBEAT_S = 0.01
        try:
            t = threading.Thread(target=a.loop)
            t.start(); t.join(5)
        finally:
            ag.HEARTBEAT_S = old
        self.assertFalse(t.is_alive())


class Jobs(Base):
    def test_run_job_end_to_end(self):
        cfg = self.tmp / ".config" / "Signal Studio"
        cfg.mkdir(parents=True)
        (cfg / "mcp_token.txt").write_text("tok")
        exports = self.tmp / "Documents" / "Signal Studio" / "exports"
        app = FakeApp("tok", exports)
        try:
            mcp = ag.Mcp(port=app.port, token_file=cfg / "mcp_token.txt")
            self.site.files = {"jobs/j1/in/graph.json": b"{}", "jobs/j1/in/sub-01.edf": b"edf"}
            job = {"id": "j1", "name": "ERP", "prefix": "jobs/j1/",
                   "spec": {"graph": "graph.json", "inputs": ["sub-01.edf"], "timeout_minutes": 5}}
            old_sleep = ag.time.sleep
            ag.time.sleep = lambda s: old_sleep(min(s, 0.05))
            try:
                result = ag.run_job(self.api, mcp, job, self.tmp / "work", lambda p, t: False)
            finally:
                ag.time.sleep = old_sleep
        finally:
            app.close()
        self.assertEqual(result, "jobs/j1/out/result.zip")
        names = [c["cmd"] for c in app.cmds]
        self.assertLess(names.index("import_files"), names.index("load_graph"))
        self.assertLess(names.index("load_graph"), names.index("run_pipeline"))
        imp = next(c for c in app.cmds if c["cmd"] == "import_files")
        self.assertFalse(imp["confirm"])
        self.assertTrue(imp["paths"][0].endswith("sub-01.edf"))
        z = zipfile.ZipFile(__import__("io").BytesIO(self.site.files[result]))
        listed = set(z.namelist())
        self.assertTrue({"state.json", "console.txt", "plots/node_2.json", "exports/erp.csv", "workflow_after_run.json"} <= listed, listed)

    def test_cancel_stops_the_job(self):
        self.site.files = {"jobs/j2/in/graph.json": b"{}"}
        job = {"id": "j2", "prefix": "jobs/j2/", "spec": {"graph": "graph.json", "inputs": []}}
        with self.assertRaises(ag.Cancelled):
            ag.run_job(self.api, ag.Mcp(port=1), job, self.tmp / "work", lambda p, t: True)


if __name__ == "__main__":
    unittest.main()
