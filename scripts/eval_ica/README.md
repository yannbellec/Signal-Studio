# ICA Evaluation Bench

This folder contains lightweight evaluation utilities for advanced ICA backends.

## Metrics tracked
- `stability_score`: run-to-run component consistency proxy.
- `quality_proxy`: downstream heuristic based on residual ratio and ICLabel readiness.
- `runtime_seconds`: wall-clock fit time.
- `memory_mb`: approximate memory footprint.

## Gates
- `rd_to_beta`: stability and quality above baseline.
- `beta_to_prod`: runtime and failure rate within thresholds.

