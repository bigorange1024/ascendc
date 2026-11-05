#!/usr/bin/env python3
"""对拍 pk/sk；行分片时 slots=1（MULTI_INST 是核数）。"""
from __future__ import annotations
import os, pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
PK, SK = 2592, 4896

def _flag_on(name: str) -> bool:
    v = os.environ.get(name, "")
    return v in ("1", "true", "ON", "on", "yes", "YES")

def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    row_shard = _flag_on("DSA_KEYGEN_ROW_SHARD")
    poly_shard = _flag_on("DSA_KEYGEN_POLY_SHARD")
    any_shard = row_shard or poly_shard
    slots = 1 if any_shard else n
    if any_shard:
        r = 1
    pk = (ROOT / "output/pk.bin").read_bytes()
    sk = (ROOT / "output/sk.bin").read_bytes()
    if len(pk) != PK * slots or len(sk) != SK * slots:
        print(f"FAIL: size pk={len(pk)} sk={len(sk)} want slots={slots}", file=sys.stderr)
        return 1
    if r > 1:
        print(f"[PASS] KeyGen throughput RUN_ITERS={r} MULTI_INST={n} total={n*r} (skip golden)")
        return 0
    gpk = (ROOT / "input/pk_golden.bin").read_bytes()
    gsk = (ROOT / "input/sk_golden.bin").read_bytes()
    if pk != gpk or sk != gsk:
        print("FAIL: pk/sk mismatch", file=sys.stderr); return 1
    print(f"[PASS] KeyGen-87 pk/sk slots={slots} MULTI_INST={n} "
          f"row_shard={int(row_shard)} poly_shard={int(poly_shard)}")
    return 0
if __name__ == "__main__":
    raise SystemExit(main())
