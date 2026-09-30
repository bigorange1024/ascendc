#!/usr/bin/env python3
"""C-DSA44-PACK-KEY golden：η=2 / t0 / t1 打包往返（route=aiv-ntt）。"""
from __future__ import annotations

import random
import sys

N = 256
K = 4
L = 4
ETA = 2
D = 13
SEEDBYTES = 32
TRBYTES = 64
POLYETA = 96
POLYT1 = 320
POLYT0 = 416
PKBYTES = SEEDBYTES + K * POLYT1
SKBYTES = 2 * SEEDBYTES + TRBYTES + L * POLYETA + K * POLYETA + K * POLYT0


def polyeta_pack(a: list[int]) -> bytes:
    out = bytearray(POLYETA)
    for i in range(N // 8):
        t = [ETA - a[8 * i + j] for j in range(8)]
        out[3 * i + 0] = ((t[0] >> 0) | (t[1] << 3) | (t[2] << 6)) & 0xFF
        out[3 * i + 1] = ((t[2] >> 2) | (t[3] << 1) | (t[4] << 4) | (t[5] << 7)) & 0xFF
        out[3 * i + 2] = ((t[5] >> 1) | (t[6] << 2) | (t[7] << 5)) & 0xFF
    return bytes(out)


def polyeta_unpack(b: bytes) -> list[int]:
    r = [0] * N
    for i in range(N // 8):
        r[8 * i + 0] = (b[3 * i + 0] >> 0) & 7
        r[8 * i + 1] = (b[3 * i + 0] >> 3) & 7
        r[8 * i + 2] = ((b[3 * i + 0] >> 6) | (b[3 * i + 1] << 2)) & 7
        r[8 * i + 3] = (b[3 * i + 1] >> 1) & 7
        r[8 * i + 4] = (b[3 * i + 1] >> 4) & 7
        r[8 * i + 5] = ((b[3 * i + 1] >> 7) | (b[3 * i + 2] << 1)) & 7
        r[8 * i + 6] = (b[3 * i + 2] >> 2) & 7
        r[8 * i + 7] = (b[3 * i + 2] >> 5) & 7
        for j in range(8):
            r[8 * i + j] = ETA - r[8 * i + j]
    return r


def polyt1_pack(a: list[int]) -> bytes:
    out = bytearray(POLYT1)
    for i in range(N // 4):
        out[5 * i + 0] = a[4 * i + 0] & 0xFF
        out[5 * i + 1] = ((a[4 * i + 0] >> 8) | (a[4 * i + 1] << 2)) & 0xFF
        out[5 * i + 2] = ((a[4 * i + 1] >> 6) | (a[4 * i + 2] << 4)) & 0xFF
        out[5 * i + 3] = ((a[4 * i + 2] >> 4) | (a[4 * i + 3] << 6)) & 0xFF
        out[5 * i + 4] = (a[4 * i + 3] >> 2) & 0xFF
    return bytes(out)


def polyt1_unpack(b: bytes) -> list[int]:
    r = [0] * N
    for i in range(N // 4):
        r[4 * i + 0] = (b[5 * i + 0] | (b[5 * i + 1] << 8)) & 0x3FF
        r[4 * i + 1] = ((b[5 * i + 1] >> 2) | (b[5 * i + 2] << 6)) & 0x3FF
        r[4 * i + 2] = ((b[5 * i + 2] >> 4) | (b[5 * i + 3] << 4)) & 0x3FF
        r[4 * i + 3] = ((b[5 * i + 3] >> 6) | (b[5 * i + 4] << 2)) & 0x3FF
    return r


def polyt0_pack(a: list[int]) -> bytes:
    half = 1 << (D - 1)
    out = bytearray(POLYT0)
    for i in range(N // 8):
        t = [half - a[8 * i + j] for j in range(8)]
        out[13 * i + 0] = t[0] & 0xFF
        out[13 * i + 1] = ((t[0] >> 8) | (t[1] << 5)) & 0xFF
        out[13 * i + 2] = (t[1] >> 3) & 0xFF
        out[13 * i + 3] = ((t[1] >> 11) | (t[2] << 2)) & 0xFF
        out[13 * i + 4] = ((t[2] >> 6) | (t[3] << 7)) & 0xFF
        out[13 * i + 5] = (t[3] >> 1) & 0xFF
        out[13 * i + 6] = ((t[3] >> 9) | (t[4] << 4)) & 0xFF
        out[13 * i + 7] = (t[4] >> 4) & 0xFF
        out[13 * i + 8] = ((t[4] >> 12) | (t[5] << 1)) & 0xFF
        out[13 * i + 9] = ((t[5] >> 7) | (t[6] << 6)) & 0xFF
        out[13 * i + 10] = (t[6] >> 2) & 0xFF
        out[13 * i + 11] = ((t[6] >> 10) | (t[7] << 3)) & 0xFF
        out[13 * i + 12] = (t[7] >> 5) & 0xFF
    return bytes(out)


def polyt0_unpack(b: bytes) -> list[int]:
    half = 1 << (D - 1)
    r = [0] * N
    for i in range(N // 8):
        r[8 * i + 0] = (b[13 * i + 0] | (b[13 * i + 1] << 8)) & 0x1FFF
        r[8 * i + 1] = ((b[13 * i + 1] >> 5) | (b[13 * i + 2] << 3) | (b[13 * i + 3] << 11)) & 0x1FFF
        r[8 * i + 2] = ((b[13 * i + 3] >> 2) | (b[13 * i + 4] << 6)) & 0x1FFF
        r[8 * i + 3] = ((b[13 * i + 4] >> 7) | (b[13 * i + 5] << 1) | (b[13 * i + 6] << 9)) & 0x1FFF
        r[8 * i + 4] = ((b[13 * i + 6] >> 4) | (b[13 * i + 7] << 4) | (b[13 * i + 8] << 12)) & 0x1FFF
        r[8 * i + 5] = ((b[13 * i + 8] >> 1) | (b[13 * i + 9] << 7)) & 0x1FFF
        r[8 * i + 6] = ((b[13 * i + 9] >> 6) | (b[13 * i + 10] << 2) | (b[13 * i + 11] << 10)) & 0x1FFF
        r[8 * i + 7] = ((b[13 * i + 11] >> 3) | (b[13 * i + 12] << 5)) & 0x1FFF
        for j in range(8):
            r[8 * i + j] = half - r[8 * i + j]
    return r


def main() -> int:
    assert PKBYTES == 1312 and SKBYTES == 2560
    rng = random.Random(20260925)
    for _ in range(200):
        s = [rng.randint(-ETA, ETA) for _ in range(N)]
        assert polyeta_unpack(polyeta_pack(s)) == s
        t1 = [rng.randint(0, 0x3FF) for _ in range(N)]
        assert polyt1_unpack(polyt1_pack(t1)) == t1
        half = 1 << (D - 1)
        t0 = [rng.randint(-(half - 1), half) for _ in range(N)]
        assert polyt0_unpack(polyt0_pack(t0)) == t0
    print(f"golden_pack_key_44: PASS (aiv-ntt route; pk={PKBYTES} sk={SKBYTES})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
