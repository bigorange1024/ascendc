#!/usr/bin/env python3
"""liboqs_mldsa_vs_ascendc_verify.py — liboqs fixture vs AscendC ML-DSA 逐级对拍。

--stage:
  keygen ：output/pk.bin,sk.bin vs fixture
  sign   ：output/sig.bin vs fixture
  verify ：output/ok.bin vs fixture expect_ok.bin（accept）
  reject ：output/ok.bin vs fixture expect_ok_reject.bin
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

import numpy as np


def _max_diff(got: Path, ref: Path) -> tuple[int, int, int]:
    g = np.fromfile(got, dtype=np.uint8)
    r = np.fromfile(ref, dtype=np.uint8)
    if g.shape != r.shape:
        return 256, g.size, r.size
    if g.size == 0:
        return 0, 0, 0
    return int(np.max(np.abs(g.astype(np.int16) - r.astype(np.int16)))), g.size, r.size


def _cmp(label: str, got: Path, ref: Path) -> int:
    mx, gs, rs = _max_diff(got, ref)
    if mx != 0:
        print(f"[liboqs_mldsa_vs] FAIL {label} max={mx} (got {gs}B vs ref {rs}B)")
        return 1
    print(f"[liboqs_mldsa_vs] PASS {label} max=0 ({gs} bytes)")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--stage", required=True, choices=["keygen", "sign", "verify", "reject"])
    ap.add_argument("--fixture-dir", type=Path, required=True)
    ap.add_argument("--ascendc-out", type=Path, required=True)
    args = ap.parse_args()

    fx = args.fixture_dir
    ao = args.ascendc_out
    rc = 0

    if args.stage == "keygen":
        rc |= _cmp("pk", ao / "pk.bin", fx / "pk.bin")
        rc |= _cmp("sk", ao / "sk.bin", fx / "sk.bin")
    elif args.stage == "sign":
        rc |= _cmp("sig", ao / "sig.bin", fx / "sig.bin")
    elif args.stage == "verify":
        rc |= _cmp("ok(accept)", ao / "ok.bin", fx / "expect_ok.bin")
    elif args.stage == "reject":
        rc |= _cmp("ok(reject)", ao / "ok.bin", fx / "expect_ok_reject.bin")

    return rc


if __name__ == "__main__":
    sys.exit(main())
