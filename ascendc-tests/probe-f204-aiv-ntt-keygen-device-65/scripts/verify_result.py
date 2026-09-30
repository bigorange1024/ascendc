#!/usr/bin/env python3
"""对拍 output/pk.bin sk.bin ↔ ACVP golden。"""
from __future__ import annotations

import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main() -> int:
    pairs = [
        ("pk", ROOT / "output" / "pk.bin", ROOT / "input" / "pk_golden.bin", 1952),
        ("sk", ROOT / "output" / "sk.bin", ROOT / "input" / "sk_golden.bin", 4032),
    ]
    ok = True
    for name, got_p, exp_p, n in pairs:
        if not got_p.is_file() or not exp_p.is_file():
            print(f"FAIL: missing {got_p} or {exp_p}", file=sys.stderr)
            return 1
        got = got_p.read_bytes()
        exp = exp_p.read_bytes()
        if len(got) != n or len(exp) != n:
            print(f"FAIL: {name} size got={len(got)} exp={len(exp)} want={n}", file=sys.stderr)
            ok = False
            continue
        if got != exp:
            # 找首差
            for i, (a, b) in enumerate(zip(got, exp)):
                if a != b:
                    print(f"FAIL: {name} mismatch @byte {i}: got={a:02x} exp={b:02x}", file=sys.stderr)
                    break
            ok = False
        else:
            print(f"[OK] {name} match {n}B")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
