#!/usr/bin/env python3
"""逐实例比对 sig.bin 与 golden；RUN_ITERS>1 时跳过 golden（吞吐模式）。"""
from __future__ import annotations

import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SIG = 4627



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
    out_path = ROOT / "output" / "sig.bin"
    gold_path = ROOT / "input" / "sig_golden.bin"
    if not out_path.is_file():
        print("FAIL: missing output/sig.bin", file=sys.stderr)
        return 1
    out = out_path.read_bytes()
    want = SIG * slots
    if len(out) != want:
        print(f"FAIL: size out={len(out)} want={want}", file=sys.stderr)
        return 1
    if r > 1:
        print(
            f"[PASS] Sign throughput mode RUN_ITERS={r} slots={slots} MULTI_INST={n} "
            f"A_SHARD={int(a_shard)} total_signs={slots * r} (skip ACVP golden; last-iter sig written)"
        )
        return 0
    gold = gold_path.read_bytes()
    if len(gold) != want:
        print(f"FAIL: size gold={len(gold)} want={want}", file=sys.stderr)
        return 1
    for i in range(slots):
        if out[i * SIG : (i + 1) * SIG] != gold[i * SIG : (i + 1) * SIG]:
            print(f"FAIL: sig inst{i}", file=sys.stderr)
            return 1
    print(
        f"[PASS] Sign sig slots={slots} MULTI_INST={n} A_SHARD={int(a_shard)} "
        f"RUN_ITERS=1 max=0 (ML-DSA-87 σ={SIG})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
