#!/usr/bin/env python3
# coding=utf-8
"""多实例 verify：每实例 ek/dk 切片 ≡ 对应 liboqs golden。"""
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
    a_shard = os.environ.get("KEM_KEYGEN_A_SHARD", "") in ("1", "true", "ON", "on")
    n = 0
    if meta.is_file():
        for line in meta.read_text(encoding="utf-8").splitlines():
            if line.startswith("SLOTS="):
                n = int(line.split("=", 1)[1])
                break
            if line.startswith("A_SHARD=") and line.split("=", 1)[1].strip() in ("1", "true"):
                a_shard = True
    if n <= 0:
        if a_shard:
            n = 1
        else:
            n = int(os.environ.get("MULTI_INST", "0") or "0")
            if n <= 0 and meta.is_file():
                for line in meta.read_text(encoding="utf-8").splitlines():
                    if line.startswith("MULTI_INST="):
                        n = int(line.split("=", 1)[1])
                        break
    if n <= 0:
        print("[FAIL] cannot resolve slots/MULTI_INST")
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
        e0, e1 = i * EK, (i + 1) * EK
        d0, d1 = i * DK, (i + 1) * DK
        de = np.abs(ek[e0:e1].astype(np.int16) - gek[e0:e1].astype(np.int16))
        dd = np.abs(dk[d0:d1].astype(np.int16) - gdk[d0:d1].astype(np.int16))
        mx_e, mx_d = int(de.max()), int(dd.max())
        print(f"[inst {i}] ek max={mx_e} dk max={mx_d}")
        if mx_e != 0 or mx_d != 0:
            rc = 1
    if rc == 0:
        print(f"[PASS] multi-inst N={n} all ek/dk ≡ liboqs max=0")
    else:
        print(f"[FAIL] multi-inst N={n} mismatch")
    return rc


if __name__ == "__main__":
    sys.exit(main())
