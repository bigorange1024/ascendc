#!/usr/bin/env python3
"""对拍 output/ok.bin ↔ input/expect_ok.bin（每实例 4B LE：0=accept，1=reject）。

DSA_VERIFY_A_SHARD=1：slots=1（MULTI_INST 仅分片核数）。
"""
from __future__ import annotations

import os
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]


def _flag_on(name: str) -> bool:
    v = os.environ.get(name, "")
    return v in ("1", "true", "ON", "on", "yes", "YES")


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    a_shard = _flag_on("DSA_VERIFY_A_SHARD")
    slots = 1 if a_shard else n
    if a_shard:
        r = 1
    got = (ROOT / "output/ok.bin").read_bytes()
    exp = (ROOT / "input/expect_ok.bin").read_bytes()
    if len(got) != 4 * slots or len(exp) != 4 * slots:
        print(f"FAIL: size got={len(got)} exp={len(exp)} want={4 * slots}", file=sys.stderr)
        return 1
    label = {0: "accept", 1: "reject"}
    for i in range(slots):
        got_v = struct.unpack_from("<I", got, i * 4)[0]
        exp_v = struct.unpack_from("<I", exp, i * 4)[0]
        if got_v != exp_v:
            print(f"FAIL: inst{i} ok mismatch got={got_v} exp={exp_v}", file=sys.stderr)
            return 1
    print(
        f"[PASS] Verify ok slots={slots} MULTI_INST={n} A_SHARD={int(a_shard)} "
        f"RUN_ITERS={r} total={slots * r} ({label.get(struct.unpack_from('<I', got, 0)[0], '?')})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
