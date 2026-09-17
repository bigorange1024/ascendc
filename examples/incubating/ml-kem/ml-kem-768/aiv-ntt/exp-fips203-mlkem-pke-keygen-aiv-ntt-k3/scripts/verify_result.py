#!/usr/bin/env python3
# coding=utf-8
"""AK-G：output/ek_pke.bin|dk_pke.bin ≡ liboqs golden（max=0）。"""
from __future__ import annotations

import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """Walk up to ascendc repo root (AGENTS.md + scripts/)."""
    p = start.resolve()
    for d in [p, *p.parents]:
        if (d / "AGENTS.md").is_file() and (d / "scripts").is_dir():
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")


import numpy as np

CASE = Path(__file__).resolve().parents[1]


def _cmp(name: str, dst: Path, golden: Path, want: int) -> int:
    a = np.fromfile(dst, dtype=np.uint8)
    b = np.fromfile(golden, dtype=np.uint8)
    if a.shape != (want,) or b.shape != (want,):
        print(f"[FAIL] {name} shape dst={a.shape} golden={b.shape} want={want}")
        return 1
    diff = np.abs(a.astype(np.int16) - b.astype(np.int16))
    mx = int(diff.max())
    mism = int(np.count_nonzero(diff))
    print(f"[AK-G] {name} vs liboqs max={mx} mism_bytes={mism}")
    if mx != 0:
        i = int(np.argmax(diff))
        print(f"[FAIL] {name} first@{i} dst={a[i]} golden={b[i]}")
        return 1
    return 0


def main() -> int:
    rc = 0
    rc |= _cmp("ek_pke", CASE / "output" / "ek_pke.bin", CASE / "output" / "golden_ek_pke.bin", 1184)
    rc |= _cmp("dk_pke", CASE / "output" / "dk_pke.bin", CASE / "output" / "golden_dk_pke.bin", 1152)
    if rc == 0:
        print("[PASS] AK-G ek/dk ≡ liboqs max=0")
    return rc


if __name__ == "__main__":
    sys.exit(main())
