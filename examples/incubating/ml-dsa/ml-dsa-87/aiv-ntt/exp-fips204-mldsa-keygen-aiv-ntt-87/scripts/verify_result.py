#!/usr/bin/env python3
"""逐实例比对 pk/sk 与 ACVP golden（MULTI_INST 切段）。"""
from __future__ import annotations

import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
PK = 2592
SK = 4896


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    out = ROOT / "output"
    gold = ROOT / "input"
    pk = (out / "pk.bin").read_bytes()
    sk = (out / "sk.bin").read_bytes()
    gpk = (gold / "pk_golden.bin").read_bytes()
    gsk = (gold / "sk_golden.bin").read_bytes()
    if len(pk) != PK * n or len(sk) != SK * n:
        print(f"FAIL: size pk={len(pk)} sk={len(sk)} want {PK*n}/{SK*n}", file=sys.stderr)
        return 1
    if len(gpk) != PK * n or len(gsk) != SK * n:
        print(f"FAIL: golden size", file=sys.stderr)
        return 1
    bad = 0
    for i in range(n):
        if pk[i * PK : (i + 1) * PK] != gpk[i * PK : (i + 1) * PK]:
            print(f"FAIL: pk inst{i}", file=sys.stderr)
            bad += 1
        if sk[i * SK : (i + 1) * SK] != gsk[i * SK : (i + 1) * SK]:
            print(f"FAIL: sk inst{i}", file=sys.stderr)
            bad += 1
    if bad:
        return 1
    print(f"[PASS] KeyGen pk/sk MULTI_INST={n} max=0")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
