from __future__ import annotations

from dataclasses import dataclass


@dataclass
class EvalSample:
    stability_score: float
    quality_proxy: float
    runtime_seconds: float
    failure_rate: float


def rd_to_beta(sample: EvalSample, baseline_stability: float, baseline_quality: float) -> bool:
    return (
        sample.stability_score >= baseline_stability
        and sample.quality_proxy >= baseline_quality
        and sample.failure_rate <= 0.15
    )


def beta_to_prod(sample: EvalSample) -> bool:
    return (
        sample.stability_score >= 0.75
        and sample.quality_proxy >= 0.75
        and sample.runtime_seconds <= 120.0
        and sample.failure_rate <= 0.05
    )

