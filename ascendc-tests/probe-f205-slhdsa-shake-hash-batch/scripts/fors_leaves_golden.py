#!/usr/bin/env python3
"""FORS k 路叶子公钥（PRF+F）标量 golden · 对齐 slh128::ForsHash(..., 1)。"""
from __future__ import annotations

import hashlib
import struct

N = 16
ADRS_FORS_TREE = 3
ADRS_FORS_PRF = 6
# 128f
K_F = 33
A_F = 6
# 128s
K_S = 14
A_S = 12


def adrs_set_u32(adrs: bytearray, word: int, val: int) -> None:
    adrs[word * 4 : word * 4 + 4] = struct.pack(">I", val)


def shake_f(pk_seed: bytes, adrs: bytes, m1: bytes) -> bytes:
    return hashlib.shake_256(pk_seed + adrs + m1).digest(N)


def fors_leaf_pks(seed3: bytes, param: str = "128f") -> bytes:
    """对 k 棵树各取 leaf index = i<<a（vi=0），算公开叶子（PRF→F）。"""
    sk_seed = seed3[:N]
    pk_seed = seed3[2 * N : 3 * N]
    k, a = (K_F, A_F) if param == "128f" else (K_S, A_S)
    out = bytearray()
    for i in range(k):
        adrs = bytearray(32)
        # layer=0, tree_addr=0, keypair=0
        adrs_set_u32(adrs, 5, 0)  # keypair
        idx = i << a
        adrs_set_u32(adrs, 7, idx)  # tree_index
        # PRF
        adrs_set_u32(adrs, 4, ADRS_FORS_PRF)
        adrs_set_u32(adrs, 6, 0)  # tree_height
        cur = shake_f(pk_seed, bytes(adrs), sk_seed)
        # F → leaf PK
        adrs_set_u32(adrs, 4, ADRS_FORS_TREE)
        cur = shake_f(pk_seed, bytes(adrs), cur)
        out.extend(cur)
    return bytes(out)


def fors_params(param: str) -> tuple[int, int]:
    return (K_F, A_F) if param == "128f" else (K_S, A_S)
