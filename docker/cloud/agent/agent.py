"""
agent.py - the program that runs inside every Signal Studio Cloud machine.

What it does, in order:
  1. Says hello to eeg.studio. Billing starts here, not before.
  2. If this machine replaces another one (switch of machine), waits
     until the other one has saved the files.
  3. Copies the user's cloud files into ~/Cloud.
  4. Lets the desktop start Signal Studio (writes the "ready" file).
  5. Every 30 seconds: reports whether someone used the machine, gets
     back what to do (continue, or save and stop).
  6. Every 5 minutes, and before stopping: sends changed files back.
  7. In job mode: takes the workflows sent from the desktop app, runs
     them in Signal Studio through its local command socket, and
     uploads the results.

It also answers the Signal Studio app on this machine at
http://127.0.0.1:8091 (status, stop), so the app can show the cost and
a Stop button.
"""
from __future__ import annotations

import json
import os
import shutil
import socket
import subprocess
import sys
import threading
import time
import traceback
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ss_cloud as sc  # noqa: E402

HEARTBEAT_S = 30
PUSH_EVERY_S = 300
JOB_POLL_S = 10

APP_CONFIG = sc.HOME / ".config" / "Signal Studio"
MCP_PORT = int(os.environ.get("SIGNALSTUDIO_MCP_PORT", "9877"))


def log(*a):
    print("[ss-agent]", *a, flush=True)


# ---------- the app ------------------------------------------------

def prepare_app_settings(config_dir: Path = APP_CONFIG, cloud_dir: Path = sc.CLOUD_DIR, home: Path = sc.HOME) -> None:
    """Makes sure the command socket of the app is on, and that the
    app's documents folder is inside ~/Cloud, so what the user saves
    is kept."""
    settings = config_dir / "editor_settings" / "runtime_settings.json"
    settings.parent.mkdir(parents=True, exist_ok=True)
    try:
        data = json.loads(settings.read_text())
    except (OSError, json.JSONDecodeError):
        data = {}
    data["mcpServerEnabled"] = True
    data["autoCheckUpdates"] = False
    settings.write_text(json.dumps(data, indent=2))

    docs = home / "Documents"
    docs.mkdir(parents=True, exist_ok=True)
    target = cloud_dir / "Signal Studio"
    target.mkdir(parents=True, exist_ok=True)
    link = docs / "Signal Studio"
    if link.is_symlink() or not link.exists():
        if link.is_symlink():
            link.unlink()
        link.symlink_to(target, target_is_directory=True)


def idle_seconds() -> int:
    """Seconds since the last key or mouse event on the desktop (X11)."""
    try:
        out = subprocess.run(["xprintidle"], capture_output=True, text=True, timeout=5,
                             env={**os.environ, "DISPLAY": os.environ.get("DISPLAY", ":1")})
        return int(int(out.stdout.strip()) / 1000)
    except Exception:
        return 0


class Mcp:
    """Newline JSON commands to Signal Studio (Source/MCP/SignalStudioMCPSocket.cpp)."""

    def __init__(self, port: int = MCP_PORT, token_file: Path | None = None):
        self.port = port
        name = "mcp_token.txt" if port == 9877 else f"mcp_token_{port}.txt"
        self.token_file = token_file or (APP_CONFIG / name)

    def call(self, cmd: str, timeout: float = 300, **args):
        token = self.token_file.read_text().strip() if self.token_file.exists() else ""
        payload = json.dumps({"token": token, "cmd": cmd, **args}) + "\n"
        with socket.create_connection(("127.0.0.1", self.port), timeout=timeout) as s:
            s.sendall(payload.encode())
            buf = b""
            while b"\n" not in buf:
                chunk = s.recv(65536)
                if not chunk:
                    break
                buf += chunk
        line = buf.split(b"\n", 1)[0].strip()
        if not line:
            raise RuntimeError(f"{cmd}: no answer from Signal Studio")
        out = json.loads(line)
        if isinstance(out, dict) and out.get("error"):
            raise RuntimeError(f"{cmd}: {out['error']}")
        return out

    def wait_ready(self, timeout: float = 300) -> None:
        end = time.time() + timeout
        last = None
        while time.time() < end:
            try:
                self.call("get_state", timeout=10)
                return
            except Exception as e:  # app still starting
                last = e
                time.sleep(3)
        raise RuntimeError(f"Signal Studio did not start: {last}")


# ---------- jobs ----------------------------------------------------

class Cancelled(Exception):
    pass


def run_job(api: sc.Api, mcp: Mcp, job: dict, work: Path, report) -> str:
    """Runs one job. Returns the cloud path of the result zip.
    report(progress, log_text) returns True when the user cancelled."""
    jid = job["id"]
    spec = job.get("spec") or {}
    prefix = job.get("prefix") or f"jobs/{jid}/"
    inbox = work / jid / "in"
    outbox = work / jid / "out"
    shutil.rmtree(work / jid, ignore_errors=True)
    inbox.mkdir(parents=True)
    outbox.mkdir(parents=True)
    lines: list[str] = []

    def say(p: float, text: str):
        lines.append(time.strftime("%H:%M:%S ") + text)
        if report(p, "\n".join(lines[-200:])):
            raise Cancelled()

    say(0.02, "Downloading inputs")
    names = [spec.get("graph", "graph.json"), *spec.get("files", spec.get("inputs", []))]
    for i, name in enumerate(names):
        api.download(prefix + "in/" + name, inbox / name)
        say(0.02 + 0.18 * (i + 1) / len(names), "Downloaded " + name)

    mcp.wait_ready()
    exports_dir = sc.HOME / "Documents" / "Signal Studio" / "exports"
    before = set(p for p in exports_dir.rglob("*") if p.is_file()) if exports_dir.exists() else set()

    inputs = [str(inbox / n) for n in spec.get("inputs", [])]
    if inputs:
        say(0.22, f"Importing {len(inputs)} recording(s)")
        mcp.call("import_files", paths=inputs, confirm=False)
        _wait(mcp, "import_running", say, 0.22, 0.35, spec)
    say(0.36, "Loading the workflow")
    mcp.call("load_graph", path=str(inbox / spec.get("graph", "graph.json")))
    say(0.38, "Running")
    mcp.call("run_pipeline")
    time.sleep(2)
    _wait(mcp, "pipeline_running", say, 0.38, 0.85, spec)

    say(0.86, "Collecting results")
    state = mcp.call("get_state")
    (outbox / "state.json").write_text(json.dumps(state, indent=2))
    try:
        (outbox / "console.txt").write_text(str(mcp.call("get_console").get("console", "")))
    except Exception as e:
        (outbox / "console.txt").write_text(f"console unavailable: {e}")
    if spec.get("plots", True):
        plots = outbox / "plots"
        plots.mkdir()
        for card in state.get("cards", []) if isinstance(state, dict) else []:
            nid = card.get("id", card.get("node_id"))
            if nid is None:
                continue
            try:
                p = mcp.call("get_plot_json", node_id=nid, timeout=120)
                if p.get("json"):
                    (plots / f"node_{nid}.json").write_text(json.dumps(p, indent=1))
            except Exception:
                pass  # not a plot card
    try:
        mcp.call("save_graph", path=str(outbox / "workflow_after_run.json"))
    except Exception:
        pass
    if spec.get("exports", True) and exports_dir.exists():
        for p in exports_dir.rglob("*"):
            if p.is_file() and p not in before:
                dest = outbox / "exports" / p.relative_to(exports_dir)
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(p, dest)

    say(0.92, "Uploading results")
    zpath = work / jid / "result.zip"
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED) as z:
        for p in outbox.rglob("*"):
            if p.is_file():
                z.write(p, p.relative_to(outbox).as_posix())
    result = prefix + "out/result.zip"
    api.upload(result, zpath)
    say(0.99, "Done")
    return result


def _wait(mcp: Mcp, flag: str, say, p0: float, p1: float, spec: dict) -> None:
    limit = time.time() + 60 * float(spec.get("timeout_minutes", 360))
    t0 = time.time()
    while True:
        st = mcp.call("get_state", timeout=60)
        if not st.get(flag):
            return
        if time.time() > limit:
            try:
                mcp.call("stop_pipeline")
            finally:
                raise RuntimeError("The job took longer than its time limit.")
        frac = min(0.95, (time.time() - t0) / 600)
        say(p0 + (p1 - p0) * frac, st.get("status") or "Working")
        time.sleep(5)


# ---------- the agent --------------------------------------------

class Agent:
    def __init__(self, api: sc.Api, session_id: str, mode: str, wait_for: str = "", mcp: Mcp | None = None):
        self.api = api
        self.session_id = session_id
        self.mode = mode
        self.wait_for = wait_for
        self.mcp = mcp or Mcp()
        self.busy = False
        self.stop_now = threading.Event()
        self.status: dict = {"state": "starting"}
        self.last_push = time.time()
        self.lock = threading.Lock()

    # -- start
    def hello(self) -> dict:
        out = self.api.json("POST", "/agent/hello", {"version": 1})
        self.status.update(state="running", machine=out["session"]["machine"], mode=self.mode)
        return out

    def wait_previous(self, max_s: int = 900) -> None:
        if not self.wait_for:
            return
        log("waiting for the previous machine to save the files")
        end = time.time() + max_s
        while time.time() < end:
            hb = self.api.json("POST", "/agent/heartbeat", {"idle_seconds": 0, "busy": True})
            if hb.get("wait_for_state") in ("stopped", "failed", ""):
                return
            if hb.get("action") == "save_and_stop":
                raise SystemExit("asked to stop while waiting")
            time.sleep(5)
        log("previous machine did not finish saving in time; continuing")

    def start(self) -> None:
        self.hello()
        self.wait_previous()
        sc.pull_all(self.api, log=log)
        prepare_app_settings()
        sc.STATE_DIR.mkdir(parents=True, exist_ok=True)
        sc.SESSION_FILE.write_text(json.dumps({"session_id": self.session_id, "mode": self.mode,
                                               "local": f"http://127.0.0.1:{sc.LOCAL_PORT}"}))
        sc.READY_FILE.write_text(str(time.time()))
        log("ready")

    # -- loop
    def beat(self) -> dict:
        idle = 0 if self.busy else idle_seconds()
        hb = self.api.json("POST", "/agent/heartbeat", {"idle_seconds": idle, "busy": self.busy})
        with self.lock:
            self.status.update(balance_cents=hb.get("balance_cents"), minutes_left=hb.get("minutes_left"),
                               low_balance=hb.get("low_balance"), billed_cents=hb.get("billed_cents"),
                               action=hb.get("action"), reason=hb.get("reason"))
        return hb

    def save_and_stop(self, reason: str) -> None:
        log("saving files before stop:", reason)
        self.status.update(state="stopping", reason=reason)
        for attempt in range(3):
            try:
                sc.push_changes(self.api, log=log)
                break
            except Exception as e:
                log("save failed, retrying:", e)
                time.sleep(5)
        try:
            self.api.json("POST", "/agent/stopped", {"saved": True})
        except Exception as e:
            log("could not report the stop:", e)
        self.status.update(state="stopped")

    def loop(self) -> None:
        if self.mode == "job":
            threading.Thread(target=self.job_loop, daemon=True).start()
        while True:
            try:
                hb = self.beat()
                if hb.get("action") == "save_and_stop" or self.stop_now.is_set():
                    self.save_and_stop(hb.get("reason") or "user")
                    return
                if time.time() - self.last_push > PUSH_EVERY_S:
                    sc.push_changes(self.api, log=log)
                    self.last_push = time.time()
            except sc.ApiError as e:
                if e.status == 401:  # the session was closed on the site
                    log("session closed by the site")
                    return
                log("heartbeat failed:", e)
            except Exception as e:
                log("heartbeat failed:", e)
            self.stop_now.wait(HEARTBEAT_S)

    def job_loop(self) -> None:
        work = sc.HOME / ".ss-cloud" / "jobs"
        while not self.stop_now.is_set():
            try:
                job = self.api.json("GET", "/agent/jobs/next").get("job")
            except Exception as e:
                log("job poll failed:", e)
                job = None
            if not job:
                self.stop_now.wait(JOB_POLL_S)
                continue
            self.busy = True
            jid = job["id"]
            log("job", jid, job.get("name"))

            def report(p, text):
                try:
                    return bool(self.api.json("POST", f"/agent/jobs/{jid}/progress", {"progress": p, "log": text}).get("cancel"))
                except Exception:
                    return False

            try:
                result = run_job(self.api, self.mcp, job, work, report)
                self.api.json("POST", f"/agent/jobs/{jid}/done", {"ok": True, "result_path": result})
            except Cancelled:
                try:
                    self.mcp.call("stop_pipeline")
                except Exception:
                    pass
                self.api.json("POST", f"/agent/jobs/{jid}/done", {"ok": False, "error": "Cancelled."})
            except Exception as e:
                log("job failed:", traceback.format_exc())
                try:
                    self.api.json("POST", f"/agent/jobs/{jid}/done", {"ok": False, "error": str(e)[:1500]})
                except Exception:
                    pass
            finally:
                self.busy = False
                shutil.rmtree(work / jid, ignore_errors=True)


# ---------- local answers for the app on this machine --------------

def serve_local(agent: Agent, port: int = sc.LOCAL_PORT) -> ThreadingHTTPServer:
    class H(BaseHTTPRequestHandler):
        def _send(self, code, obj):
            data = json.dumps(obj).encode()
            self.send_response(code)
            self.send_header("content-type", "application/json")
            self.send_header("content-length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def do_GET(self):
            if self.path == "/status":
                with agent.lock:
                    self._send(200, {"ok": True, "session_id": agent.session_id, **agent.status})
            else:
                self._send(404, {"ok": False})

        def do_POST(self):
            if self.path == "/stop":
                agent.stop_now.set()
                self._send(200, {"ok": True})
            elif self.path == "/sync":
                try:
                    up, rm = sc.push_changes(agent.api, log=log)
                    self._send(200, {"ok": True, "uploaded": up, "removed": rm})
                except Exception as e:
                    self._send(500, {"ok": False, "error": str(e)})
            else:
                self._send(404, {"ok": False})

        def log_message(self, *a):
            pass

    srv = ThreadingHTTPServer(("127.0.0.1", port), H)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv


def main() -> int:
    base, token, sid = sc.env("SS_API_BASE"), sc.env("SS_AGENT_TOKEN"), sc.env("SS_SESSION_ID")
    if not (base and token and sid):
        log("not a cloud machine: SS_API_BASE, SS_AGENT_TOKEN and SS_SESSION_ID are required")
        # Sleep instead of exiting, so the service manager does not loop.
        while True:
            time.sleep(3600)
    agent = Agent(sc.Api(base, token), sid, sc.env("SS_MODE", "desktop"), sc.env("SS_WAIT_FOR"))
    serve_local(agent)
    for attempt in range(20):
        try:
            agent.start()
            break
        except SystemExit:
            return 0
        except Exception as e:
            log("start failed, retrying:", e)
            time.sleep(min(30, 3 * (attempt + 1)))
    else:
        return 1
    agent.loop()
    log("stopped; waiting to be removed")
    while True:
        time.sleep(3600)


if __name__ == "__main__":
    sys.exit(main())
