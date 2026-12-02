#!/usr/bin/env python3
"""Fails if a tracked text file contains typography or attribution the project does not allow.

Not allowed anywhere in the repository:
  em dash, en dash, horizontal ellipsis, curly quotes, guillemets, arrows used as text,
  and AI tool attribution lines (co-author trailers, "generated with" notices).
Units and mathematical signs (micro, plus-minus, superscripts, less or equal) are allowed.
"""
import re
import subprocess
import sys

BANNED = {chr(c): n for c, n in (
    (0x2014, "em dash"), (0x2013, "en dash"), (0x2026, "ellipsis"),
    (0x201C, "curly quote"), (0x201D, "curly quote"), (0x2018, "curly quote"), (0x2019, "curly quote"),
    (0x00AB, "guillemet"), (0x00BB, "guillemet"), (0x2192, "arrow"), (0x2190, "arrow"), (0x2194, "arrow"),
)}
ATTRIBUTION = re.compile(r"co-authored-by:\s*claude|generated (with|by) claude|claude code|noreply@anthropic", re.I)
SKIP = re.compile(r"\.(png|jpg|jpeg|webp|avif|zip|woff2?|ico|pdf|gif|mp4|webm|svg|ttf|otf)$"
                  r"|gears/gears\.|vendor/|\.min\.|package-lock|docs/_data/about/components\.json|docs/about-components/")

problems = []
for f in subprocess.run(["git", "ls-files"], capture_output=True, text=True).stdout.splitlines():
    if SKIP.search(f) or f == "tools/check_text.py":
        continue
    try:
        lines = open(f, encoding="utf-8").read().splitlines()
    except (UnicodeDecodeError, OSError):
        continue
    for i, line in enumerate(lines, 1):
        for ch, name in BANNED.items():
            if ch in line:
                problems.append(f"{f}:{i}: {name}")
        if ATTRIBUTION.search(line):
            problems.append(f"{f}:{i}: AI tool attribution")

for p in problems[:200]:
    print(p)
if problems:
    print(f"\n{len(problems)} problem(s). Use ASCII: commas, colons, parentheses, 'to' for ranges, '...' and straight quotes.")
    sys.exit(1)
print("text check: no banned typography, no AI tool attribution")
