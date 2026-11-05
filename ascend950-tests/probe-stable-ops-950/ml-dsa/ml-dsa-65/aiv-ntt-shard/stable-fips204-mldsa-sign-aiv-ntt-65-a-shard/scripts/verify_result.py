#!/usr/bin/env python3
"""对拍 output/sig.bin ↔ input/sig_golden.bin；RUN_ITERS>1 时跳过 golden（吞吐模式）。"""
from __future__ import annotations

import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SIG_BYTES = 3309



def _flag_on(name: str) -> bool:
    v = os.environ.get(name, "")
    return v in ("1", "true", "ON", "on", "yes", "YES")


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    a_shard = _flag_on("DSA_SIGN_A_SHARD")
    slots = 1 if a_shard else n
    if a_shard:
        r = 1
    out = ROOT / "output" / "sig.bin"
    gold = ROOT / "input" / "sig_golden.bin"
    if not out.is_file():
        print("FAIL: missing output/sig.bin", file=sys.stderr)
        return 1
    got = out.read_bytes()
    want_len = SIG_BYTES * slots
    if len(got) != want_len:
        print(f"FAIL: sig len={len(got)} want={want_len}", file=sys.stderr)
        return 1
    if r > 1:
        print(
            f"[PASS] Sign throughput mode RUN_ITERS={r} slots={slots} MULTI_INST={n} "
            f"A_SHARD={int(a_shard)} total_signs={slots * r} (skip ACVP golden; last-iter sig written)"
        )
        return 0
    if not gold.is_file():
        print("FAIL: missing input/sig_golden.bin", file=sys.stderr)
        return 1
    ref = gold.read_bytes()
    if len(ref) != want_len:
        print(f"FAIL: golden len={len(ref)} want={want_len}", file=sys.stderr)
        return 1
    if got != ref:
        bad = sum(1 for a, b in zip(got, ref) if a != b)
        print(f"FAIL: sig mismatch bytes≠{bad}", file=sys.stderr)
        return 1
    print(
        f"[PASS] Sign sig slots={slots} MULTI_INST={n} A_SHARD={int(a_shard)} "
        f"RUN_ITERS=1 max=0 (ML-DSA-65 σ={SIG_BYTES})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
