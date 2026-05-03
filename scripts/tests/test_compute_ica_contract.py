from __future__ import annotations

import json
from pathlib import Path


def validate_contract_payload(payload: dict) -> None:
    required = [
        "ok",
        "backend_family",
        "algorithm_id",
        "fit_mode",
        "contract_version",
        "ica_unmixing_mode",
    ]
    for key in required:
        assert key in payload, f"missing key: {key}"
    if payload["ok"]:
        assert int(payload["n_ica_components"]) >= 2
        assert int(payload["n_pca_components"]) >= 1


def test_result_json_contract_smoke() -> None:
    # This test validates schema only; runtime data generation is handled by integration runs.
    sample = {
        "ok": True,
        "backend_family": "classic",
        "algorithm_id": "fastica",
        "fit_mode": "single",
        "contract_version": 2,
        "ica_unmixing_mode": "direct",
        "n_ica_components": 8,
        "n_pca_components": 16,
    }
    validate_contract_payload(sample)

