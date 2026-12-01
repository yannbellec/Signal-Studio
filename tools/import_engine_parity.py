#!/usr/bin/env python3
"""
Imports the reports written by the application's engine parity harness
into docs/_data/validation.json and docs/_data/benchmarks.json.

The harness lives in the application repository
(Source/Tools/EngineParity.cpp). It runs each card twice with the same
settings, once with the C++ engine and once with the MNE-Python engine
bundled in the app, and writes engine_parity.json. Run it once on the
simulated cap and once per real recording, then:

    python3 tools/import_engine_parity.py REPORT.json [REPORT.json ...] [--suite test_suite.json]
    python3 tools/build_science.py

Nothing is edited by hand: every number on /validation/ and /benchmarks/
comes from those reports.
"""

import json
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
DATA = ROOT / "docs" / "_data"

REPLAY = [
    "python3 -I tools/validation/export_recording.py --recording eegbci --out rec/eegbci_s001r01",
    '"Signal Studio" --engine-parity out/recording --input rec/eegbci_s001r01.json',
    '"Signal Studio" --engine-parity out/simulated',
    "python3 tools/validation/run_test_suite.py --build build --out out/test_suite.json",
    "python3 tools/validation/make_reports.py --parity out/recording out/simulated --suite out/test_suite.json --out reports/",
]


def suite_summary(path):
    """Name, purpose and result of every automated test; the full output stays in the PDF report."""
    d = json.loads(pathlib.Path(path).read_text(encoding="utf-8"))
    vt = d.get("vitest") or {"files": []}
    tests = [t for f in vt["files"] for t in f["tests"]]
    return {
        "generated_at": d["generated_at"],
        "git_commit": d["git_commit"],
        "machine": d["machine"],
        "self_checks": [{k: x.get(k) for k in ("name", "checks", "status", "reason")} for x in d["self_checks"]],
        "catch2": [{"name": x["name"], "status": x["status"], "test_cases": len(x.get("test_cases", []))}
                   for x in d["catch2"]],
        "vitest": {"tests": len(tests), "passed": sum(1 for t in tests if t["status"] == "passed"),
                   "failed": [{"file": f["file"], "test": t["name"]} for f in vt["files"] for t in f["tests"]
                              if t["status"] != "passed"]},
    }


def main(paths):
    suite = None
    if "--suite" in paths:
        i = paths.index("--suite")
        suite = paths[i + 1]
        paths = paths[:i] + paths[i + 2:]
    if not paths:
        print(__doc__)
        return 2
    reports = [json.loads(pathlib.Path(p).read_text(encoding="utf-8")) for p in paths]
    # Real recordings first: they are what a reader came for.
    reports.sort(key=lambda r: r["recording"]["kind"] != "recording")

    newest = max(reports, key=lambda r: r["generated_at"])
    validation = {
        "generated_at": newest["generated_at"],
        "app_version": newest["app_version"],
        "harness": newest["harness"],
        "comparison": newest["comparison"],
        "machine": newest["machine"],
        "replay": REPLAY,
        "runs": [
            {
                "generated_at": r["generated_at"],
                "app_version": r["app_version"],
                "recording": r["recording"],
                "failures": r["failures"],
                "cases": [
                    {k: c[k] for k in ("card", "label", "rel_err", "rel_err_middle_half", "max_abs_diff_uV",
                                       "max_abs_cpp_uV", "correlation", "tolerance", "mne_ran",
                                       "card_changed_signal", "pass", "verdict", "mne_call")}
                    for c in r["cases"]
                ],
            }
            for r in reports
        ],
    }
    benchmarks = {
        "generated_at": newest["generated_at"],
        "app_version": newest["app_version"],
        "machine": newest["machine"],
        "recordings": [r["recording"] for r in reports],
        "cases": [],
    }
    # The harness builds its cases in the same order for every recording; only the
    # mains frequency, the reference pair and the bad channels change the label.
    by_pos = []
    for i, r in enumerate(reports):
        for k, c in enumerate(r["cases"]):
            if k == len(by_pos):
                by_pos.append({"labels": [], "card": c["card"], "cpp_ms": {}, "mne_ms": {}})
            e = by_pos[k]
            if c["label"] not in e["labels"]:
                e["labels"].append(c["label"])
            e["cpp_ms"][str(i)] = round(c["cpp_ms"], 2)
            e["mne_ms"][str(i)] = round(c["mne_ms"], 1)
    for e in by_pos:
        e["label"] = " / ".join(e.pop("labels"))
    by_label = by_pos
    benchmarks["cases"] = by_pos

    if suite:
        validation["test_suite"] = suite_summary(suite)
    (DATA / "validation.json").write_text(json.dumps(validation, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    (DATA / "benchmarks.json").write_text(json.dumps(benchmarks, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    total = sum(len(r["cases"]) for r in reports)
    failed = sum(r["failures"] for r in reports)
    print(f"validation.json: {len(reports)} run(s), {total - failed}/{total} cases pass")
    print(f"benchmarks.json: {len(by_label)} cases")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
