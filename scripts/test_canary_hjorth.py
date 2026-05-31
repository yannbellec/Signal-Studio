#!/usr/bin/env python3
"""Acceptance checks for canary user.hjorth_extractor (Étape E)."""
from __future__ import annotations

import json
import subprocess
import sys
import tempfile
from pathlib import Path

_REPO = Path(__file__).resolve().parents[1]
if str(_REPO / "scripts") not in sys.path:
    sys.path.insert(0, str(_REPO / "scripts"))

CARD_DIR = _REPO / "Resources/cards/user/hjorth_extractor"
FIXTURE = _REPO / "tests/fixtures/builder/canary_hjorth.sbuilder"


def _load_card() -> dict:
    card_path = CARD_DIR / "card.json"
    assert card_path.is_file(), f"missing {card_path}"
    return json.loads(card_path.read_text(encoding="utf-8"))


def test_card_manifest() -> None:
    card = _load_card()
    assert card["id"] == "user.hjorth_extractor"
    assert card["execution"]["kind"] == "python"
    assert card["run"]["phase"] == "ml_pipeline"
    assert card["run"]["topological"] is True
    assert card["run"]["requires_epochs_bundle"] is True
    assert card["ports"]["epochs_implicit"] is True
    assert card["ports"]["data_out"]["enabled"] is True
    emits = card["artifacts"]["emits"]
    assert any(e["kind"] == "data_matrix" and e["port"] == "data_out" for e in emits)
    keys = {p["key"] for p in card["params"]}
    assert keys == {"activity", "mobility", "complexity"}


def test_run_py_no_legacy() -> None:
    run_py = (CARD_DIR / "run.py").read_text(encoding="utf-8")
    assert "legacy_ml" not in run_py
    assert "dispatch_legacy" not in run_py
    assert "ml_pipeline_run" not in run_py


def test_fixture_topology() -> None:
    graph = json.loads(FIXTURE.read_text(encoding="utf-8"))
    assert graph["format"] == "signal-studio.builder-graph"
    nodes = {n["id"]: n for n in graph["nodes"]}
    hjorth = nodes[3]
    assert hjorth["cardId"] == "user.hjorth_extractor"
    split = nodes[5]
    assert split["mlDataInputFromNodeId"] == 3
    assert split["mlTargetInputFromNodeId"] == 4
    assert nodes[7]["modelInputFromNodeId"] == 6


def test_topological_order_simulation() -> None:
    graph = json.loads(FIXTURE.read_text(encoding="utf-8"))
    nodes = {n["id"]: n for n in graph["nodes"]}
    ml_ids = [3, 4, 5, 7, 8]

    def deps(nid: int) -> list[int]:
        n = nodes[nid]
        d: list[int] = []
        for key in (
            "inputFromNodeId",
            "mlDataInputFromNodeId",
            "mlTestDataInputFromNodeId",
            "mlTargetInputFromNodeId",
            "modelInputFromNodeId",
        ):
            up = n.get(key, -2)
            if isinstance(up, int) and up in ml_ids:
                d.append(up)
        if nid == 5:
            d.append(4)
        return d

    order: list[int] = []
    pending = set(ml_ids)
    while pending:
        progressed = False
        for nid in list(pending):
            if all(up in order or up not in ml_ids for up in deps(nid)):
                order.append(nid)
                pending.remove(nid)
                progressed = True
        assert progressed, "cycle in fixture ml_pipeline deps"
    assert order.index(3) < order.index(5), "hjorth must run before split"
    assert order.index(4) < order.index(5), "label must run before split"


def test_hjorth_run_with_synthetic_epochs() -> None:
    np = __import__("numpy")
    mne = __import__("mne")

    n_epochs, n_channels, n_times = 8, 4, 128
    sfreq = 128.0
    rng = np.random.default_rng(0)
    data = rng.standard_normal((n_epochs, n_channels, n_times)) * 1e-6
    info = mne.create_info([f"Ch{i}" for i in range(n_channels)], sfreq, ch_types="eeg")
    epochs = mne.EpochsArray(data, info)

    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        pipeline = work / "pipeline"
        pipeline.mkdir()
        epochs.save(pipeline / "epochs.fif", overwrite=True)

        card_io = {
            "contract_version": 1,
            "card_id": "user.hjorth_extractor",
            "node_id": 3,
            "params": {"activity": True, "mobility": True, "complexity": True},
            "recording": {"index": 0, "pooled": False, "pool_node_id": -1},
            "paths": {
                "pipeline_dir": str(pipeline),
                "work_dir": str(work),
                "epochs_dir": str(pipeline),
            },
            "upstream": {},
            "legacy": {"step": "hjorth_extractor"},
        }
        (work / "card_io.json").write_text(json.dumps(card_io, indent=2), encoding="utf-8")

        env = dict(__import__("os").environ)
        env["PYTHONPATH"] = str(_REPO / "scripts")
        proc = subprocess.run(
            [sys.executable, str(CARD_DIR / "run.py"), str(work)],
            capture_output=True,
            text=True,
            env=env,
        )
        assert proc.returncode == 0, proc.stderr or proc.stdout

        manifest = json.loads((work / "artifact_manifest.json").read_text(encoding="utf-8"))
        assert manifest["kind"] == "data_matrix"
        assert manifest["feature_type"] == "hjorth"
        assert manifest["n_features"] == n_channels * 3
        assert manifest["n_samples"] == n_epochs

        result = json.loads((work / "result.json").read_text(encoding="utf-8"))
        assert result["ok"] is True
        assert result["n_features"] == n_channels * 3
        assert "Hjorth" in result["summary"]


def main() -> int:
    test_card_manifest()
    test_run_py_no_legacy()
    test_fixture_topology()
    test_topological_order_simulation()
    test_hjorth_run_with_synthetic_epochs()
    print("test_canary_hjorth: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
