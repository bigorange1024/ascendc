#!/usr/bin/env python3
"""Python 复刻 slh128::WotsPkgenLeaf0（SHAKE-128f/s）供 E2/E3 golden。"""
from __future__ import annotations

import hashlib
import struct

N = 16
LEN = 35
W1 = 15
ADRS_WOTS_HASH = 0
ADRS_WOTS_PK = 1
ADRS_WOTS_PRF = 5


def adrs_set_u32(adrs: bytearray, word: int, val: int) -> None:
    # 对齐设备 Rev8Be32 写入 LE 内存 → 字节序为大端值
    adrs[word * 4 : word * 4 + 4] = struct.pack(">I", val)


def shake_f(pk_seed: bytes, adrs: bytes, m1: bytes) -> bytes:
    return hashlib.shake_256(pk_seed + adrs + m1).digest(N)


def wots_pkgen_leaf0_chains(seed3: bytes, param: str = "128f") -> tuple[bytes, bytes]:
    """返回 (pk, chains) — chains 为 len×n 字节（每条 chain 终值）。"""
    assert len(seed3) >= 48
    sk_seed = seed3[:N]
    pk_seed = seed3[2 * N : 3 * N]
    d = 22 if param == "128f" else 7
    adrs = bytearray(32)
    adrs_set_u32(adrs, 0, d - 1)
    adrs_set_u32(adrs, 5, 0)
    tmp = bytearray()
    for k in range(LEN):
        adrs_set_u32(adrs, 4, ADRS_WOTS_PRF)
        adrs_set_u32(adrs, 6, k)
        adrs_set_u32(adrs, 7, 0)
        cur = shake_f(pk_seed, bytes(adrs), sk_seed)
        adrs_set_u32(adrs, 4, ADRS_WOTS_HASH)
        for j in range(W1):
            adrs_set_u32(adrs, 7, j)
            cur = shake_f(pk_seed, bytes(adrs), cur)
        tmp.extend(cur)
    adrs_set_u32(adrs, 4, ADRS_WOTS_PK)
    adrs_set_u32(adrs, 6, 0)
    adrs_set_u32(adrs, 7, 0)
    pk = hashlib.shake_256(pk_seed + bytes(adrs) + bytes(tmp)).digest(N)
    return pk, bytes(tmp)


def wots_pkgen_leaf0(seed3: bytes, param: str = "128f") -> bytes:
    pk, _ = wots_pkgen_leaf0_chains(seed3, param=param)
    return pk
