#!/usr/bin/env python3
"""对拍 output/sig.bin ↔ input/sig_golden.bin（ACVP ML-DSA-87 · σ=4627×MULTI_INST）。

Host 已将设备对齐槽 trim 为紧凑 kSigBytes×N；逐实例对拍前 kSigBytes。
"""
from __future__ import annotations

import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SIG_BYTES = 4627


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    got_p = ROOT / "output" / "sig.bin"
    exp_p = ROOT / "input" / "sig_golden.bin"
    if not got_p.is_file() or not exp_p.is_file():
        print(f"FAIL: missing {got_p} or {exp_p}", file=sys.stderr)
        return 1
    got = got_p.read_bytes()
    exp = exp_p.read_bytes()
    want = SIG_BYTES * n
    if len(got) != want or len(exp) != want:
        print(f"FAIL: size got={len(got)} exp={len(exp)} want={want}", file=sys.stderr)
        return 1
    for i in range(n):
        g = got[i * SIG_BYTES : (i + 1) * SIG_BYTES]
        e = exp[i * SIG_BYTES : (i + 1) * SIG_BYTES]
        if g != e:
            for j, (a, b) in enumerate(zip(g, e)):
                if a != b:
                    print(
                        f"FAIL: inst{i} sig mismatch @byte {j}: got={a:02x} exp={b:02x}",
                        file=sys.stderr,
                    )
                    break
            print(f"  ctilde[0:8] got={g[:8].hex()} exp={e[:8].hex()}", file=sys.stderr)
            return 1
    print(f"[OK] sig match {SIG_BYTES}B × MULTI_INST={n}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
