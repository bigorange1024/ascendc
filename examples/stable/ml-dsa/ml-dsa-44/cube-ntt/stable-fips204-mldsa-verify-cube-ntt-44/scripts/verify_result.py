#!/usr/bin/env python3
"""对拍 output/ok.bin ↔ input/expect_ok.bin（每实例 4B LE：0=accept，1=reject；MULTI_INST 槽位）。"""
from __future__ import annotations

import os
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    got_p = ROOT / "output" / "ok.bin"
    exp_p = ROOT / "input" / "expect_ok.bin"
    if not got_p.is_file() or not exp_p.is_file():
        print(f"FAIL: missing {got_p} or {exp_p}", file=sys.stderr)
        return 1
    got = got_p.read_bytes()
    exp = exp_p.read_bytes()
    want = 4 * n
    if len(got) != want or len(exp) != want:
        print(f"FAIL: size got={len(got)} exp={len(exp)} want={want}", file=sys.stderr)
        return 1
    label = {0: "accept", 1: "reject"}
    for i in range(n):
        got_v = struct.unpack_from("<I", got, i * 4)[0]
        exp_v = struct.unpack_from("<I", exp, i * 4)[0]
        if got_v != exp_v:
            print(
                f"FAIL: inst{i} ok mismatch got={got_v}({label.get(got_v, '?')}) "
                f"exp={exp_v}({label.get(exp_v, '?')})",
                file=sys.stderr,
            )
            return 1
    got0 = struct.unpack_from("<I", got, 0)[0]
    print(f"[OK] ok.bin MULTI_INST={n} ({label.get(got0, '?')})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
