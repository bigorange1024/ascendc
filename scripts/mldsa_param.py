#!/usr/bin/env python3
"""ML-DSA 参数组常量（44/65/87）。"""
from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True)
class MldsaParam:
    tag: str  # "44" / "65" / "87"
    name: str  # "ML-DSA-44"
    pk: int
    sk: int
    sig: int
    seed: int = 32
    rnd: int = 32


PARAMS: dict[str, MldsaParam] = {
    "44": MldsaParam("44", "ML-DSA-44", pk=1312, sk=2560, sig=2420),
    "65": MldsaParam("65", "ML-DSA-65", pk=1952, sk=4032, sig=3309),
    "87": MldsaParam("87", "ML-DSA-87", pk=2592, sk=4896, sig=4627),
}


def resolve_param(raw: str | None) -> MldsaParam:
    s = (raw or "87").strip().lower().replace("_", "-")
    for prefix in ("ml-dsa-", "mldsa-", "ml_dsa_"):
        if s.startswith(prefix):
            s = s[len(prefix) :]
            break
    if s not in PARAMS:
        raise SystemExit(f"[mldsa_param] invalid MLDSA_PARAM={raw!r} (want 44|65|87)")
    return PARAMS[s]
