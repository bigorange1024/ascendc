#!/usr/bin/env python3
"""Compare output/dst.bin to output/golden.bin (+ optional golden_a0 for decompose)."""
from __future__ import annotations

import os
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
OP = os.environ.get("ARITH_OP", "")
dst = np.frombuffer((CASE / "output" / "dst.bin").read_bytes(), dtype=np.int32)
golden = np.frombuffer((CASE / "output" / "golden.bin").read_bytes(), dtype=np.int32)
if dst.shape != golden.shape or dst.shape != (256,):
    print(f"shape mismatch dst={dst.shape} golden={golden.shape}", file=sys.stderr)
    sys.exit(1)
if not np.array_equal(dst, golden):
    bad = np.where(dst != golden)[0]
    print(
        f"MISMATCH count={bad.size} first_i={bad[0]} dst={dst[bad[0]]} golden={golden[bad[0]]}",
        file=sys.stderr,
    )
    sys.exit(1)

a0_path = CASE / "output" / "golden_a0.bin"
if a0_path.exists() or OP == "decompose":
    ga0 = np.frombuffer(a0_path.read_bytes(), dtype=np.int32)
    da0 = np.frombuffer((CASE / "output" / "dst_a0.bin").read_bytes(), dtype=np.int32)
    if da0.shape != ga0.shape or da0.shape != (256,):
        print(f"a0 shape mismatch dst={da0.shape} golden={ga0.shape}", file=sys.stderr)
        sys.exit(1)
    if not np.array_equal(da0, ga0):
        bad = np.where(da0 != ga0)[0]
        print(
            f"A0 MISMATCH count={bad.size} first_i={bad[0]} dst={da0[bad[0]]} golden={ga0[bad[0]]}",
            file=sys.stderr,
        )
        sys.exit(1)

meta = CASE / "output" / "meta.txt"
extra = f" ({meta.read_text().strip()})" if meta.exists() else ""
print(f"verify_result: PASS (dst ≡ golden, n=256){extra}")
