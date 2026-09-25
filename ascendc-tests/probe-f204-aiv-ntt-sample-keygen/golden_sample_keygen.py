#!/usr/bin/env python3
"""C-DSA-SAMPLE-KEYGEN golden：ML-DSA-87 ExpandS（η=2）· route=aiv-ntt。

与 pqcrystals-dilithium mldsa-87_ref poly_uniform_eta / rej_eta 对齐；
SHAKE256 用标准库 hashlib（不依赖 liboqs 运行时）。
"""
from __future__ import annotations

import hashlib
import struct
import sys

N = 256
ETA = 2
K = 8
L = 7
CRHBYTES = 64
SHAKE256_RATE = 136
POLY_UNIFORM_ETA_NBLOCKS = 1


def rej_eta2(buf: bytes) -> list[int]:
    out: list[int] = []
    pos = 0
    while pos < len(buf):
        t0 = buf[pos] & 0x0F
        t1 = buf[pos] >> 4
        pos += 1
        if t0 < 15:
            t0 = t0 - ((205 * t0) >> 10) * 5
            out.append(2 - t0)
        if t1 < 15:
            t1 = t1 - ((205 * t1) >> 10) * 5
            out.append(2 - t1)
    return out


def shake256_prefix(seed: bytes, nonce: int, nbytes: int) -> bytes:
    assert len(seed) == CRHBYTES
    h = hashlib.shake_256()
    h.update(seed)
    h.update(struct.pack("<H", nonce))
    return h.digest(nbytes)


def poly_uniform_eta2(seed: bytes, nonce: int) -> list[int]:
    coeffs: list[int] = []
    offset = 0
    # 首轮 NBLOCKS 块
    need = POLY_UNIFORM_ETA_NBLOCKS * SHAKE256_RATE
    stream = shake256_prefix(seed, nonce, need)
    offset = need
    coeffs.extend(rej_eta2(stream))
    while len(coeffs) < N:
        stream = shake256_prefix(seed, nonce, offset + SHAKE256_RATE)
        block = stream[offset : offset + SHAKE256_RATE]
        offset += SHAKE256_RATE
        coeffs.extend(rej_eta2(block))
    return coeffs[:N]


def expand_s1(rhoprime: bytes) -> list[list[int]]:
    return [poly_uniform_eta2(rhoprime, i) for i in range(L)]


def expand_s2(rhoprime: bytes) -> list[list[int]]:
    return [poly_uniform_eta2(rhoprime, L + i) for i in range(K)]


def check_bounds(polys: list[list[int]]) -> None:
    for p in polys:
        assert len(p) == N
        for c in p:
            if c < -ETA or c > ETA:
                raise AssertionError(f"coeff out of [-{ETA},{ETA}]: {c}")


def main() -> int:
    # 固定 ρ'：可复现；与 C++ 探针同一种子
    rhoprime = bytes((i * 17 + 3) & 0xFF for i in range(CRHBYTES))
    s1 = expand_s1(rhoprime)
    s2 = expand_s2(rhoprime)
    check_bounds(s1)
    check_bounds(s2)

    # 确定性指纹（首多项式前 8 系数）便于日志
    fp = ",".join(str(x) for x in s1[0][:8])
    # 多种子冒烟
    for seed_tag in range(5):
        seed = bytes((seed_tag * 31 + j) & 0xFF for j in range(CRHBYTES))
        check_bounds(expand_s1(seed))
        check_bounds(expand_s2(seed))

    # 已知：nonce=0 在本种子下至少产出 256 个合法系数
    assert len(s1) == L and len(s2) == K
    print(f"golden_sample_keygen: PASS (ML-DSA-87 ExpandS η=2, aiv-ntt route; s1[0][:8]={fp})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
