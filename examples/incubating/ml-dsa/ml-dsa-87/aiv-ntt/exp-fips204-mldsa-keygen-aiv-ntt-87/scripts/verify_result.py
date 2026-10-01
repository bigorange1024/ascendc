#!/usr/bin/env python3
from __future__ import annotations
import os, pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
PK, SK = 2592, 4896
def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    pk = (ROOT / "output/pk.bin").read_bytes()
    sk = (ROOT / "output/sk.bin").read_bytes()
    if len(pk) != PK * n or len(sk) != SK * n:
        print(f"FAIL: size", file=sys.stderr); return 1
    if r > 1:
        print(f"[PASS] KeyGen throughput RUN_ITERS={r} MULTI_INST={n} total={n*r} (skip golden)")
        return 0
    gpk = (ROOT / "input/pk_golden.bin").read_bytes()
    gsk = (ROOT / "input/sk_golden.bin").read_bytes()
    if pk != gpk or sk != gsk:
        print("FAIL: pk/sk mismatch", file=sys.stderr); return 1
    print(f"[PASS] KeyGen pk/sk MULTI_INST={n} RUN_ITERS=1 max=0")
    return 0
if __name__ == "__main__":
    raise SystemExit(main())
