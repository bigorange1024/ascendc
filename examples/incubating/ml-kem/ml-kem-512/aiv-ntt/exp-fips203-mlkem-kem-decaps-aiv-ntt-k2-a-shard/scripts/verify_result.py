#!/usr/bin/env python3
# coding=utf-8
"""多实例 / A_SHARD verify：slots 份 K ≡ liboqs golden_K。"""
from __future__ import annotations

import os
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
K = 32


def main() -> int:
    meta = CASE / "output" / "meta.txt"
    a_shard = os.environ.get("KEM_DECAPS_A_SHARD", "") in ("1", "true", "ON", "on")
    slots = 0
    if meta.is_file():
        for line in meta.read_text(encoding="utf-8").splitlines():
            if line.startswith("SLOTS="):
                slots = int(line.split("=", 1)[1])
                break
    if slots <= 0:
        mi = int(os.environ.get("MULTI_INST", "0") or "0")
        if mi <= 0 and meta.is_file():
            for line in meta.read_text(encoding="utf-8").splitlines():
                if line.startswith("MULTI_INST="):
                    mi = int(line.split("=", 1)[1])
                    break
        slots = 1 if a_shard else mi
    if slots <= 0:
        print("[FAIL] cannot resolve slots/MULTI_INST")
        return 2

    dst = np.fromfile(CASE / "output" / "K.bin", dtype=np.uint8)
    golden = np.fromfile(CASE / "output" / "golden_K.bin", dtype=np.uint8)
    if dst.shape != (K * slots,) or golden.shape != (K * slots,):
        print(f"[FAIL] K shape dst={dst.shape} golden={golden.shape} want={(K * slots,)}")
        return 1

    rc = 0
    for i in range(slots):
        a, b = i * K, (i + 1) * K
        diff = np.abs(dst[a:b].astype(np.int16) - golden[a:b].astype(np.int16))
        mx = int(diff.max())
        print(f"[inst {i}] K max={mx}")
        if mx != 0:
            rc = 1
    if rc == 0:
        print(f"[PASS] slots={slots} A_SHARD={int(a_shard)} all K ≡ liboqs max=0")
    else:
        print(f"[FAIL] slots={slots} mismatch")
    return rc


if __name__ == "__main__":
    sys.exit(main())
