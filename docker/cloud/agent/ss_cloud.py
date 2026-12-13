"""
ss_cloud.py - code shared by the agent and the guard of a cloud machine.

Only the Python standard library is used, so the agent works on the
plain system Python of the image, whatever the app's own Python holds.
"""
from __future__ import annotations

import base64
import hashlib
import hmac
import json
import os
import time
import urllib.error
import urllib.request
from pathlib import Path

HOME = Path(os.environ.get("HOME", "/config"))
CLOUD_DIR = HOME / "Cloud"
STATE_DIR = HOME / ".ss-cloud"
READY_FILE = STATE_DIR / "ready"
SESSION_FILE = STATE_DIR / "session.json"
MANIFEST_FILE = STATE_DIR / "manifest.json"
LOCAL_PORT = int(os.environ.get("SS_AGENT_PORT", "8091"))


def env(name: str, default: str = "") -> str:
    return os.environ.get(name, default).strip()


# ---------- connect tokens --------------------------------------------
# The site signs  base64url({"sid":..,"exp":..}) + "." + HMAC-SHA256(secret, payload)
# (backend/cloud/sessions.js, connectToken). The guard checks it here,
# without calling the site.

def _b64url_decode(s: str) -> bytes:
    return base64.urlsafe_b64decode(s + "=" * (-len(s) % 4))


def sign(secret: str, message: str) -> str:
    return hmac.new(secret.encode(), message.encode(), hashlib.sha256).hexdigest()


def check_connect_token(token: str, secret: str, session_id: str, now: float | None = None) -> bool:
    if not token or not secret or "." not in token:
        return False
    payload, mac = token.rsplit(".", 1)
    if not hmac.compare_digest(sign(secret, payload), mac):
        return False
    try:
        data = json.loads(_b64url_decode(payload))
    except (ValueError, json.JSONDecodeError):
        return False
    now = time.time() if now is None else now
    return data.get("sid") == session_id and int(data.get("exp", 0)) >= now


def make_cookie(secret: str, hours: int = 12, now: float | None = None) -> str:
    exp = int((time.time() if now is None else now) + hours * 3600)
    return f"{exp}.{sign(secret, 'cookie:' + str(exp))}"


def check_cookie(value: str, secret: str, now: float | None = None) -> bool:
    if not value or "." not in value or not secret:
        return False
    exp, mac = value.split(".", 1)
    if not exp.isdigit() or not hmac.compare_digest(sign(secret, "cookie:" + exp), mac):
        return False
    return int(exp) >= (time.time() if now is None else now)


# ---------- the site API --------------------------------------------

class ApiError(Exception):
    def __init__(self, status: int, message: str):
        super().__init__(f"{status}: {message}")
        self.status = status


class Api:
    """Calls /api/cloud/... with the token of this machine."""

    def __init__(self, base: str, token: str, timeout: float = 60):
        self.base = base.rstrip("/")
        self.token = token
        self.timeout = timeout
        self.single_max = 90 * 1024 * 1024   # larger files go in parts

    def _req(self, method: str, path: str, body=None, raw: bytes | None = None,
             headers: dict | None = None, timeout: float | None = None):
        h = {"authorization": "Bearer " + self.token}
        data = None
        if raw is not None:
            data = raw
            h["content-type"] = "application/octet-stream"
        elif body is not None:
            data = json.dumps(body).encode()
            h["content-type"] = "application/json"
        h.update(headers or {})
        req = urllib.request.Request(self.base + path, data=data, method=method, headers=h)
        try:
            with urllib.request.urlopen(req, timeout=timeout or self.timeout) as r:
                return r.status, r.read(), dict(r.headers)
        except urllib.error.HTTPError as e:
            text = e.read().decode("utf-8", "replace")
            try:
                msg = json.loads(text).get("error", text)
            except json.JSONDecodeError:
                msg = text
            raise ApiError(e.code, str(msg)[:300]) from None

    def json(self, method: str, path: str, body=None):
        _, data, _ = self._req(method, path, body=body if body is not None else ({} if method == "POST" else None))
        return json.loads(data or b"{}")

    # files
    def list_files(self, prefix: str = "") -> list[dict]:
        q = urllib.request.quote(prefix)
        return self.json("GET", "/files?prefix=" + q).get("items", [])

    def download(self, path: str, dest: Path, chunk: int = 32 * 1024 * 1024) -> int:
        dest.parent.mkdir(parents=True, exist_ok=True)
        tmp = dest.with_name(dest.name + ".ss-part")
        q = urllib.request.quote(path)
        req = urllib.request.Request(self.base + "/files/get?path=" + q,
                                     headers={"authorization": "Bearer " + self.token})
        n = 0
        with urllib.request.urlopen(req, timeout=600) as r, open(tmp, "wb") as f:
            while True:
                b = r.read(chunk)
                if not b:
                    break
                f.write(b)
                n += len(b)
        os.replace(tmp, dest)
        return n

    def upload(self, path: str, src: Path, part_size: int = 32 * 1024 * 1024) -> int:
        size = src.stat().st_size
        q = urllib.request.quote(path)
        if size <= self.single_max:
            self._req("PUT", "/files/put?path=" + q, raw=src.read_bytes(), timeout=600)
            return size
        st = self.json("POST", "/files/upload/start", {"path": path, "size": size})
        uid = st["upload_id"]
        part_size = int(st.get("part_size") or part_size)
        parts = []
        try:
            with open(src, "rb") as f:
                n = 1
                while True:
                    b = f.read(part_size)
                    if not b:
                        break
                    _, data, _ = self._req("PUT", f"/files/upload/part?path={q}&upload_id={urllib.request.quote(uid)}&n={n}",
                                           raw=b, timeout=600)
                    parts.append(json.loads(data)["part"])
                    n += 1
            self.json("POST", "/files/upload/complete", {"path": path, "upload_id": uid, "parts": parts})
        except Exception:
            try:
                self.json("POST", "/files/upload/abort", {"path": path, "upload_id": uid})
            except Exception:
                pass
            raise
        return size

    def delete(self, path: str):
        self._req("DELETE", "/files?path=" + urllib.request.quote(path))


# ---------- file sync ----------------------------------------------
# The cloud storage of the user is copied into ~/Cloud when the machine
# starts. What changes in ~/Cloud is sent back every few minutes and
# before the machine stops. A file removed locally is removed in the
# cloud only if it was there at the last sync, so a file uploaded from
# the website in the meantime is never lost.

SKIP_PREFIXES = ("jobs/",)
SKIP_SUFFIXES = (".ss-part", ".tmp", "~")


def local_files(root: Path) -> dict[str, tuple[int, int]]:
    out: dict[str, tuple[int, int]] = {}
    if not root.exists():
        return out
    for p in root.rglob("*"):
        if not p.is_file() or p.is_symlink():
            continue
        rel = p.relative_to(root).as_posix()
        if rel.startswith(SKIP_PREFIXES) or rel.endswith(SKIP_SUFFIXES):
            continue
        st = p.stat()
        out[rel] = (st.st_size, int(st.st_mtime))
    return out


def load_manifest() -> dict[str, list[int]]:
    try:
        return json.loads(MANIFEST_FILE.read_text())
    except (OSError, json.JSONDecodeError):
        return {}


def save_manifest(m: dict) -> None:
    STATE_DIR.mkdir(parents=True, exist_ok=True)
    tmp = MANIFEST_FILE.with_suffix(".tmp")
    tmp.write_text(json.dumps(m))
    os.replace(tmp, MANIFEST_FILE)


def plan_push(current: dict[str, tuple[int, int]], manifest: dict[str, list[int]]):
    """Files to upload (new or changed) and files to delete (gone since last sync)."""
    upload = [p for p, v in current.items() if list(v) != list(manifest.get(p, []))]
    delete = [p for p in manifest if p not in current]
    return sorted(upload), sorted(delete)


def pull_all(api: Api, root: Path | None = None, log=print) -> int:
    root = root or CLOUD_DIR
    root.mkdir(parents=True, exist_ok=True)
    manifest: dict[str, list[int]] = {}
    n = 0
    for f in api.list_files(""):
        path = f["path"]
        if path.startswith(SKIP_PREFIXES) or path.endswith("/"):
            continue
        dest = root / path
        if not dest.resolve().is_relative_to(root.resolve()):
            continue
        api.download(path, dest)
        st = dest.stat()
        manifest[path] = [st.st_size, int(st.st_mtime)]
        n += 1
    save_manifest(manifest)
    log(f"pulled {n} files")
    return n


def push_changes(api: Api, root: Path | None = None, log=print) -> tuple[int, int]:
    root = root or CLOUD_DIR
    manifest = load_manifest()
    current = local_files(root)
    up, rm = plan_push(current, manifest)
    for p in up:
        api.upload(p, root / p)
        manifest[p] = list(current[p])
    for p in rm:
        try:
            api.delete(p)
        except ApiError as e:
            if e.status != 404:
                raise
        manifest.pop(p, None)
    save_manifest(manifest)
    if up or rm:
        log(f"pushed {len(up)} files, removed {len(rm)}")
    return len(up), len(rm)
