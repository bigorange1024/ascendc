#!/usr/bin/env python3
"""SampleInBall ML-DSA-65 τ=49 · ĉ=48 · hashlib SHAKE256。"""
from __future__ import annotations
import hashlib, sys
N, TAU, CTILDE, RATE = 256, 49, 48, 136

def shake_stream(seed: bytes, nbytes: int) -> bytes:
    return hashlib.shake_256(seed).digest(nbytes)

def sample_in_ball(seed: bytes) -> list[int]:
    assert len(seed) == CTILDE
    offset = 0
    buf = bytearray(shake_stream(seed, RATE)); offset = RATE
    signs = int.from_bytes(buf[:8], "little")
    pos = 8
    c = [0] * N
    for i in range(N - TAU, N):
        while True:
            if pos >= RATE:
                # next block at [offset, offset+RATE)
                block = shake_stream(seed, offset + RATE)[offset : offset + RATE]
                buf = bytearray(block)
                offset += RATE
                pos = 0
            b = buf[pos]
            pos += 1
            if b <= i:
                break
        c[i] = c[b]
        c[b] = 1 - 2 * (signs & 1)
        signs >>= 1
    return c

def main() -> int:
    for t in range(30):
        seed = bytes((t * 17 + j) & 0xFF for j in range(CTILDE))
        c = sample_in_ball(seed)
        assert sum(1 for x in c if x != 0) == TAU
        assert all(x in (-1, 0, 1) for x in c)
        assert sum(abs(x) for x in c) == TAU
    print(f"golden_sample_in_ball_65: PASS (τ={TAU} ĉ={CTILDE})")
    return 0

if __name__ == "__main__":
    sys.exit(main())
