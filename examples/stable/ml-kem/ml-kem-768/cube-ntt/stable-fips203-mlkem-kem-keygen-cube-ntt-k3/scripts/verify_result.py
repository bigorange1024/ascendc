#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""cube multi-inst verify：每 AIC 实例 ek/dk 切片 ≡ liboqs。"""
from __future__ import annotations

import os
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
EK = 1184
DK = 2400


def main() -> int:
    meta = CASE / "output" / "meta.txt"
    n = int(os.environ.get("MULTI_INST", "0") or "0")
    if n <= 0 and meta.is_file():
        for line in meta.read_text(encoding="utf-8").splitlines():
            if line.startswith("MULTI_INST="):
                n = int(line.split("=", 1)[1])
                break
    if n <= 0:
        print("[FAIL] cannot resolve MULTI_INST")
        return 2

    ek = np.fromfile(CASE / "output" / "ek_kem.bin", dtype=np.uint8)
    dk = np.fromfile(CASE / "output" / "dk_kem.bin", dtype=np.uint8)
    gek = np.fromfile(CASE / "output" / "golden_ek_kem.bin", dtype=np.uint8)
    gdk = np.fromfile(CASE / "output" / "golden_dk_kem.bin", dtype=np.uint8)
    if ek.shape != (EK * n,) or gek.shape != (EK * n,):
        print(f"[FAIL] ek shape dst={ek.shape} golden={gek.shape} want={(EK * n,)}")
        return 1
    if dk.shape != (DK * n,) or gdk.shape != (DK * n,):
        print(f"[FAIL] dk shape dst={dk.shape} golden={gdk.shape} want={(DK * n,)}")
        return 1

    rc = 0
    for i in range(n):
        de = np.abs(ek[i * EK : (i + 1) * EK].astype(np.int16) - gek[i * EK : (i + 1) * EK].astype(np.int16))
        dd = np.abs(dk[i * DK : (i + 1) * DK].astype(np.int16) - gdk[i * DK : (i + 1) * DK].astype(np.int16))
        mx_e, mx_d = int(de.max()), int(dd.max())
        print(f"[inst {i}] ek max={mx_e} dk max={mx_d}")
        if mx_e != 0 or mx_d != 0:
            rc = 1
    if rc == 0:
        print(f"[PASS] cube multi-inst N={n} all ek/dk ≡ liboqs max=0")
    else:
        print(f"[FAIL] cube multi-inst N={n}")
    return rc


if __name__ == "__main__":
    sys.exit(main())
