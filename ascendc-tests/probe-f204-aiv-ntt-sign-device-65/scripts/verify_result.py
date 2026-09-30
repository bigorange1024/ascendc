#!/usr/bin/env python3
"""对拍 output/sig.bin ↔ input/sig_golden.bin（ACVP）。"""
from __future__ import annotations

import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SIG_BYTES = 3309


def main() -> int:
    got_p = ROOT / "output" / "sig.bin"
    exp_p = ROOT / "input" / "sig_golden.bin"
    if not got_p.is_file() or not exp_p.is_file():
        print(f"FAIL: missing {got_p} or {exp_p}", file=sys.stderr)
        return 1
    got = got_p.read_bytes()
    exp = exp_p.read_bytes()
    if len(got) != SIG_BYTES or len(exp) != SIG_BYTES:
        print(f"FAIL: size got={len(got)} exp={len(exp)} want={SIG_BYTES}", file=sys.stderr)
        return 1
    if got != exp:
        for i, (a, b) in enumerate(zip(got, exp)):
            if a != b:
                print(f"FAIL: sig mismatch @byte {i}: got={a:02x} exp={b:02x}", file=sys.stderr)
                break
        # 额外：ctilde / z / h 分段提示
        print(f"  ctilde[0:8] got={got[:8].hex()} exp={exp[:8].hex()}", file=sys.stderr)
        return 1
    print(f"[OK] sig match {SIG_BYTES}B")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
