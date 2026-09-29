#!/usr/bin/env python3
"""Compare output/dst.bin to output/golden.bin."""
from __future__ import annotations

import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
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
meta = CASE / "output" / "meta.txt"
extra = f" ({meta.read_text().strip()})" if meta.exists() else ""
print(f"verify_result: PASS (dst ≡ golden, n=256){extra}")
