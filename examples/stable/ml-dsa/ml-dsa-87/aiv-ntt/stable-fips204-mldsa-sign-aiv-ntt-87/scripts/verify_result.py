#!/usr/bin/env python3
"""逐实例比对 sig.bin 与 golden。"""
from __future__ import annotations

import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SIG = 4627


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    out = (ROOT / "output" / "sig.bin").read_bytes()
    gold = (ROOT / "input" / "sig_golden.bin").read_bytes()
    if len(out) != SIG * n or len(gold) != SIG * n:
        print(f"FAIL: size out={len(out)} gold={len(gold)} want {SIG * n}", file=sys.stderr)
        return 1
    for i in range(n):
        if out[i * SIG : (i + 1) * SIG] != gold[i * SIG : (i + 1) * SIG]:
            print(f"FAIL: sig inst{i}", file=sys.stderr)
            return 1
    print(f"[PASS] Sign sig MULTI_INST={n} max=0")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
