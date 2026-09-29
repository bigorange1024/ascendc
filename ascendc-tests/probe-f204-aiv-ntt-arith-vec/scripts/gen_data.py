#!/usr/bin/env python3
"""Generate ML-DSA arith-vec inputs + Dilithium-formula golden (same REPEATS as kernel)."""
from __future__ import annotations

import os
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
Q = 8380417
QINV = 58728449
GAMMA2 = (Q - 1) // 32
ALPHA = 2 * GAMMA2
MID = (Q - 1) // 2
N = 256
W1_PACKED = N // 2
SEED = int(os.environ.get("F204_ARITH_SEED", "1"))
OP = os.environ.get("ARITH_OP", "reduce32")
REPEATS = int(os.environ.get("ARITH_REPEATS", "64"))
CHKNORM_B = int(os.environ.get("ARITH_CHKNORM_B", "1000"))


def reduce32(a: np.ndarray) -> np.ndarray:
    a = a.astype(np.int64)
    t = (a + (1 << 22)) >> 23
    return (a - t * Q).astype(np.int32)


def caddq(a: np.ndarray) -> np.ndarray:
    a = a.astype(np.int32)
    return (a + ((a >> 31) & Q)).astype(np.int32)


def montgomery_reduce_i64(a: int) -> int:
    a = int(a)
    lo = a & 0xFFFFFFFF
    if lo >= 0x80000000:
        lo -= 0x100000000
    t = (lo * QINV) & 0xFFFFFFFF
    if t >= 0x80000000:
        t -= 0x100000000
    return (a - t * Q) >> 32


def decompose(a: int) -> tuple[int, int]:
    a1 = (a + 127) >> 7
    a1 = (a1 * 1025 + (1 << 21)) >> 22
    a1 = a1 - ((a1 >> 4) << 4)
    a0 = a - a1 * ALPHA
    t = np.int32(MID - a0) >> np.int32(31)
    a0 = int(np.int32(a0 + int(t) * Q))
    return a0, a1


def make_hint(a0: int, a1: int) -> int:
    if a0 > GAMMA2 or a0 < -GAMMA2 or (a0 == -GAMMA2 and a1 != 0):
        return 1
    return 0


def poly_chk_norm(a: np.ndarray, B: int) -> int:
    if B > (Q - 1) // 8:
        return 1
    for x in a.tolist():
        t = x >> 31
        t = x - (t & (2 * x))
        if t >= B:
            return 1
    return 0


def poly_w1_pack(a: np.ndarray) -> np.ndarray:
    out = np.zeros(N, dtype=np.int32)
    for i in range(W1_PACKED):
        out[i] = int(a[2 * i] + (int(a[2 * i + 1]) << 4)) & 0xFF
    return out


def main() -> None:
    rng = np.random.default_rng(SEED)
    src_b = np.zeros(N, dtype=np.int32)
    golden_a0 = None

    if OP == "reduce32":
        src = rng.integers(-(1 << 30), (1 << 30), size=N, dtype=np.int32)
        out = src.copy()
        for _ in range(REPEATS):
            out = reduce32(out)
    elif OP == "caddq":
        src = rng.integers(-Q, Q, size=N, dtype=np.int32)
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
    elif OP == "decompose":
        src = rng.integers(0, Q, size=N, dtype=np.int32)
        a = [int(x) for x in src]
        a0s = [0] * N
        for _ in range(REPEATS):
            for i in range(N):
                a0s[i], a[i] = decompose(a[i])
        out = np.asarray(a, dtype=np.int32)
        golden_a0 = np.asarray(a0s, dtype=np.int32)
    elif OP == "makehint":
        src = rng.integers(-GAMMA2 - 8, GAMMA2 + 9, size=N, dtype=np.int32)
        src_b = rng.integers(0, 16, size=N, dtype=np.int32)
        # reload each repeat → final == single MakeHint
        out = np.asarray(
            [make_hint(int(src[i]), int(src_b[i])) for i in range(N)], dtype=np.int32
        )
    elif OP == "chknorm":
        src = rng.integers(-2 * CHKNORM_B, 2 * CHKNORM_B + 1, size=N, dtype=np.int32)
        if SEED % 2 == 1:
            src[0] = CHKNORM_B + 5
        hit = poly_chk_norm(src, CHKNORM_B)
        out = np.zeros(N, dtype=np.int32)
        out[0] = hit
    elif OP == "pack_w1":
        src = rng.integers(0, 16, size=N, dtype=np.int32)
        out = poly_w1_pack(src)  # reload each repeat → single pack result
    else:
        raise SystemExit(f"unknown ARITH_OP={OP}")

    inp = CASE / "input"
    outp = CASE / "output"
    inp.mkdir(exist_ok=True)
    outp.mkdir(exist_ok=True)
    (inp / "src.bin").write_bytes(src.tobytes())
    (inp / "src_b.bin").write_bytes(src_b.tobytes())
    (outp / "golden.bin").write_bytes(out.astype(np.int32).tobytes())
    if golden_a0 is not None:
        (outp / "golden_a0.bin").write_bytes(golden_a0.tobytes())
    (outp / "meta.txt").write_text(
        f"op={OP}\nrepeats={REPEATS}\nseed={SEED}\nq={Q}\ngamma2={GAMMA2}\nchknorm_b={CHKNORM_B}\n"
    )
    print(f"gen_data: op={OP} repeats={REPEATS} seed={SEED}")


if __name__ == "__main__":
    main()
