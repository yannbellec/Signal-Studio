#!/usr/bin/env python3
"""Script called by panel.html with: signalStudio.call("hello", {"name": "Ada"}).

The app runs:  python -u hello.py <file with the payload as JSON>
The script answers by printing ONE JSON object (the last {...} line is read).
"""
import json
import platform
import sys


def main() -> None:
    payload = {}
    if len(sys.argv) > 1:
        with open(sys.argv[1], encoding="utf-8") as f:
            payload = json.load(f)

    name = str(payload.get("name") or "world").strip()
    answer = {
        "ok": True,
        "message": f"Hello {name}! This line was written by Python {platform.python_version()}.",
    }
    print(json.dumps(answer))


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:  # the panel shows this message
        print(json.dumps({"ok": False, "error": {"code": "SCRIPT", "message": str(exc)}}))
        sys.exit(1)
