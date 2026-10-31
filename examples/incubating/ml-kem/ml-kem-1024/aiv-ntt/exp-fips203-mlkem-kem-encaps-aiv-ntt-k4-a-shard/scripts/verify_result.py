#!/usr/bin/env python3
# coding=utf-8
"""多实例 verify：每实例 c/K 切片 ≡ 对应 liboqs golden。"""
from __future__ import annotations

import os
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
C_BYTES = 1568
K_BYTES = 32


def main() -> int:
    meta = CASE / "output" / "meta.txt"
    a_shard = os.environ.get("KEM_ENCAPS_A_SHARD", "") in ("1", "true", "ON", "on")
    n = 0
    if meta.is_file():
        for line in meta.read_text(encoding="utf-8").splitlines():
            if line.startswith("SLOTS="):
                n = int(line.split("=", 1)[1])
                break
    if n <= 0:
        mi = int(os.environ.get("MULTI_INST", "0") or "0")
        if mi <= 0 and meta.is_file():
            for line in meta.read_text(encoding="utf-8").splitlines():
                if line.startswith("MULTI_INST="):
                    mi = int(line.split("=", 1)[1])
                    break
        n = 1 if a_shard else mi
    if n <= 0:
        print("[FAIL] cannot resolve slots/MULTI_INST")
        return 2

    c = np.fromfile(CASE / "output" / "c.bin", dtype=np.uint8)
    k = np.fromfile(CASE / "output" / "K.bin", dtype=np.uint8)
    gc = np.fromfile(CASE / "output" / "golden_c.bin", dtype=np.uint8)
    gk = np.fromfile(CASE / "output" / "golden_K.bin", dtype=np.uint8)
    if c.shape != (C_BYTES * n,) or gc.shape != (C_BYTES * n,):
        print(f"[FAIL] c shape dst={c.shape} golden={gc.shape} want={(C_BYTES * n,)}")
        return 1
    if k.shape != (K_BYTES * n,) or gk.shape != (K_BYTES * n,):
        print(f"[FAIL] K shape dst={k.shape} golden={gk.shape} want={(K_BYTES * n,)}")
        return 1

    rc = 0
    for i in range(n):
        c0, c1 = i * C_BYTES, (i + 1) * C_BYTES
        k0, k1 = i * K_BYTES, (i + 1) * K_BYTES
        dc = np.abs(c[c0:c1].astype(np.int16) - gc[c0:c1].astype(np.int16))
        dk = np.abs(k[k0:k1].astype(np.int16) - gk[k0:k1].astype(np.int16))
        mx_c, mx_k = int(dc.max()), int(dk.max())
        print(f"[inst {i}] c max={mx_c} K max={mx_k}")
        if mx_c != 0 or mx_k != 0:
            rc = 1
    if rc == 0:
        print(f"[PASS] multi-inst N={n} all c/K ≡ liboqs max=0")
    else:
        print(f"[FAIL] multi-inst N={n} mismatch")
    return rc


if __name__ == "__main__":
    sys.exit(main())
