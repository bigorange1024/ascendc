#!/usr/bin/env python3
"""Generate ML-DSA arith-vec inputs + Dilithium-formula golden (same REPEATS as kernel)."""
from __future__ import annotations

import os
import struct
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
Q = 8380417
QINV = 58728449  # int32 view of -q^{-1} mod 2^32
N = 256
SEED = int(os.environ.get("F204_ARITH_SEED", "1"))
OP = os.environ.get("ARITH_OP", "reduce32")
REPEATS = int(os.environ.get("ARITH_REPEATS", "64"))


def reduce32(a: np.ndarray) -> np.ndarray:
    a = a.astype(np.int64)
    t = (a + (1 << 22)) >> 23
    return (a - t * Q).astype(np.int32)


def caddq(a: np.ndarray) -> np.ndarray:
    a = a.astype(np.int32)
    return (a + ((a >> 31) & Q)).astype(np.int32)


def montgomery_reduce_i64(a: int) -> int:
    """Dilithium montgomery_reduce(int64) → int32，与设备标量逐位一致。"""
    a = int(a)
    lo = a & 0xFFFFFFFF
    if lo >= 0x80000000:
        lo -= 0x100000000
    t = (lo * QINV) & 0xFFFFFFFF
    if t >= 0x80000000:
        t -= 0x100000000
    return (a - t * Q) >> 32


def main() -> None:
    rng = np.random.default_rng(SEED)
    if OP == "reduce32":
        # Wider than q so Reduce32 does real work ( Dilithium post-add range-ish ).
        src = rng.integers(-(1 << 30), (1 << 30), size=N, dtype=np.int32)
        src_b = np.zeros(N, dtype=np.int32)
        out = src.copy()
        for _ in range(REPEATS):
            out = reduce32(out)
    elif OP == "caddq":
        # Mix negative / positive centered-ish residues.
        src = rng.integers(-Q, Q, size=N, dtype=np.int32)
        src_b = np.zeros(N, dtype=np.int32)
        out = src.copy()
        for _ in range(REPEATS):
            out = caddq(out)
    elif OP == "pointwise":
        src = rng.integers(0, Q, size=N, dtype=np.int32)
        src_b = rng.integers(0, Q, size=N, dtype=np.int32)
        a = [int(x) for x in src]
        b = [int(x) for x in src_b]
        for _ in range(REPEATS):
            for i in range(N):
                a[i] = montgomery_reduce_i64(a[i] * b[i])
            a_arr = reduce32(np.asarray(a, dtype=np.int32))
            a = [int(x) for x in a_arr]
        out = np.asarray(a, dtype=np.int32)
    else:
        raise SystemExit(f"unknown ARITH_OP={OP}")

    inp = CASE / "input"
    outp = CASE / "output"
    inp.mkdir(exist_ok=True)
    outp.mkdir(exist_ok=True)
    (inp / "src.bin").write_bytes(src.tobytes())
    (inp / "src_b.bin").write_bytes(src_b.tobytes())
    (outp / "golden.bin").write_bytes(out.astype(np.int32).tobytes())
    meta = outp / "meta.txt"
    meta.write_text(f"op={OP}\nrepeats={REPEATS}\nseed={SEED}\nq={Q}\n")
    print(f"gen_data: op={OP} repeats={REPEATS} seed={SEED}")


if __name__ == "__main__":
    main()
