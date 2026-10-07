#!/usr/bin/env python3
"""对拍 output/pk.bin sk.bin ↔ ACVP golden（MULTI_INST 槽位）。"""
from __future__ import annotations

import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
PK, SK = 1312, 2560


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    pairs = [
        ("pk", ROOT / "output" / "pk.bin", ROOT / "input" / "pk_golden.bin", PK * n),
        ("sk", ROOT / "output" / "sk.bin", ROOT / "input" / "sk_golden.bin", SK * n),
    ]
    ok = True
    for name, got_p, exp_p, want in pairs:
        if not got_p.is_file() or not exp_p.is_file():
            print(f"FAIL: missing {got_p} or {exp_p}", file=sys.stderr)
            return 1
        got = got_p.read_bytes()
        exp = exp_p.read_bytes()
        if len(got) != want or len(exp) != want:
            print(f"FAIL: {name} size got={len(got)} exp={len(exp)} want={want}", file=sys.stderr)
            ok = False
            continue
        if got != exp:
            for i, (a, b) in enumerate(zip(got, exp)):
                if a != b:
                    slot = i // (PK if name == "pk" else SK)
                    print(
                        f"FAIL: {name} mismatch @byte {i} (slot {slot}): got={a:02x} exp={b:02x}",
                        file=sys.stderr,
                    )
                    break
            ok = False
        else:
            print(f"[OK] {name} match {want}B MULTI_INST={n}")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
