#!/usr/bin/env python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/scripts/topology_math.py
# 角色：ML-KEM-1024 pke-decrypt · 路线 cube-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# -*- coding: utf-8 -*-
"""Host NTT/INTT/MultiplyNTTs oracle for decrypt gen_data (self-contained).

ζ/γ computed from FIPS 203 Appendix A (ζ=17, q=3329); no thirdparty/graph-tests deps.
"""
from __future__ import annotations

from typing import List, Sequence

import numpy as np

Q = 3329
N = 256
K = 4
INTT_SCALE = 3303  # 128^{-1} mod q
ZETA = 17


def _bitrev7(i: int) -> int:
    r = 0
    for b in range(7):
        r = (r << 1) | ((i >> b) & 1)
    return r


def load_zetas_gammas() -> tuple[List[int], List[int]]:
    zetas = [pow(ZETA, _bitrev7(i), Q) for i in range(128)]
    gammas = [pow(ZETA, 2 * _bitrev7(i) + 1, Q) for i in range(128)]
    return zetas, gammas


_ZETAS, _GAMMAS = load_zetas_gammas()


def mod_q(x: int) -> int:
    r = int(x) % Q
    return r + Q if r < 0 else r


def mlkem_ntt(coeffs: Sequence[int]) -> List[int]:
    f = [mod_q(c) for c in coeffs]
    i = 1
    for length in (128, 64, 32, 16, 8, 4, 2):
        for start in range(0, N, 2 * length):
            zeta = _ZETAS[i]
            i += 1
            for j in range(start, start + length):
                t = mod_q(zeta * f[j + length])
                f[j + length] = mod_q(f[j] - t)
                f[j] = mod_q(f[j] + t)
    return f


def mlkem_intt(coeffs: Sequence[int]) -> List[int]:
    f = [mod_q(c) for c in coeffs]
    i = 127
    for length in (2, 4, 8, 16, 32, 64, 128):
        for start in range(0, N, 2 * length):
            zeta = mod_q(-_ZETAS[i])
            i -= 1
            for j in range(start, start + length):
                t = f[j]
                f[j] = mod_q(t + f[j + length])
                f[j + length] = mod_q(zeta * (t - f[j + length]))
    return [mod_q(x * INTT_SCALE) for x in f]


def multiply_ntts(f: Sequence[int], g: Sequence[int]) -> List[int]:
    h = [0] * N
    for i in range(N // 2):
        a0, a1 = int(f[2 * i]), int(f[2 * i + 1])
        b0, b1 = int(g[2 * i]), int(g[2 * i + 1])
        gamma = _GAMMAS[i]
        a1b1 = mod_q(a1 * b1)
        h[2 * i] = mod_q(a0 * b0 + a1b1 * gamma)
        h[2 * i + 1] = mod_q(a0 * b1 + a1 * b0)
    return h
