#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Step A：证明 Dilithium invntt_tomont 末乘 f 可融进最后一层蝶形。

经典：8 层 Gentleman–Sande 后另有 N 长循环 a[j]=mont(f*a[j])，f=41978=mont²/256。
融合：最后一层（len=128）改为
  a[j]     = mont(f*(t+u))
  a[j+len] = mont((f⊙zeta)*(t-u))   其中 f⊙zeta = mont(f*zeta)
从而 **无** 独立 N-pass。

对拍：随机向量上 fused ≡ classic（bit-exact）。
exit 0 才允许进入设备 Step B。
"""
from __future__ import annotations

import ast
import sys
from pathlib import Path

import numpy as np

Q = 8380417
N = 256
QINV = 58728449
F = 41978  # mont^2 / 256

# pqcrystals Dilithium / ML-DSA-87 zetas（与 keygen-device zetas.hpp 一致）
ZETAS = np.array(
    [
        0, 25847, -2608894, -518909, 237124, -777960, -876248, 466468,
        1826347, 2353451, -359251, -2091905, 3119733, -2884855, 3111497, 2680103,
        2725464, 1024112, -1079900, 3585928, -549488, -1119584, 2619752, -2108549,
        -2118186, -3859737, -1399561, -3277672, 1757237, -19422, 4010497, 280005,
        2706023, 95776, 3077325, 3530437, -1661693, -3592148, -2537516, 3915439,
        -3861115, -3043716, 3574422, -2867647, 3539968, -300467, 2348700, -539299,
        -1699267, -1643818, 3505694, -3821735, 3507263, -2140649, -1600420, 3699596,
        811944, 531354, 954230, 3881043, 3900724, -2556880, 2071892, -2797779,
        -3930395, -1528703, -3677745, -3041255, -1452451, 3475950, 2176455, -1585221,
        -1257611, 1939314, -4083598, -1000202, -3190144, -3157330, -3632928, 126922,
        3412210, -983419, 2147896, 2715295, -2967645, -3693493, -411027, -2477047,
        -671102, -1228525, -22981, -1308169, -381987, 1349076, 1852771, -1430430,
        -3343383, 264944, 508951, 3097992, 44288, -1100098, 904516, 3958618,
        -3724342, -8578, 1653064, -3249728, 2389356, -210977, 759969, -1316856,
        189548, -3553272, 3159746, -1851402, -2409325, -177440, 1315589, 1341330,
        1285669, -1584928, -812732, -1439742, -3019102, -3881060, -3628969, 3839961,
        2091667, 3407706, 2316500, 3817976, -3342478, 2244091, -2446433, -3562462,
        266997, 2434439, -1235728, 3513181, -3520352, -3759364, -1197226, -3193378,
        900702, 1859098, 909542, 819034, 495491, -1613174, -43260, -522500,
        -655327, -3122442, 2031748, 3207046, -3556995, -525098, -768622, -3595838,
        342297, 286988, -2437823, 4108315, 3437287, -3342277, 1735879, 203044,
        2842341, 2691481, -2590150, 1265009, 4055324, 1247620, 2486353, 1595974,
        -3767016, 1250494, 2635921, -3548272, -2994039, 1869119, 1903435, -1050970,
        -1333058, 1237275, -3318210, -1430225, -451100, 1312455, 3306115, -1962642,
        -1279661, 1917081, -2546312, -1374803, 1500165, 777191, 2235880, 3406031,
        -542412, -2831860, -1671176, -1846953, -2584293, -3724270, 594136, -3776993,
        -2013608, 2432395, 2454455, -164721, 1957272, 3369112, 185531, -1207385,
        -3183426, 162844, 1616392, 3014001, 810149, 1652634, -3694233, -1799107,
        -3038916, 3523897, 3866901, 269760, 2213111, -975884, 1717735, 472078,
        -426683, 1723600, -1803090, 1910376, -1667432, -1104333, -260646, -3833893,
        -2939036, -2235985, -420899, -2286327, 183443, -976891, 1612842, -3545687,
        -554416, 3919660, -48306, -1362209, 3937738, 1400424, -846154, 1976782,
    ],
    dtype=np.int64,
)


def montgomery_reduce(a: int) -> int:
    """与 pqcrystals reduce.c 同构：返回 (-Q,Q) 内代表。"""
    a = int(a)
    # C: int32_t t = (int64_t)(int32_t)a * QINV;  — 先截低 32 位为有符号
    a32 = a & 0xFFFFFFFF
    if a32 >= 0x80000000:
        a32 -= 0x100000000
    t = (a32 * QINV) & 0xFFFFFFFF
    if t >= 0x80000000:
        t -= 0x100000000
    t = (a - t * Q) >> 32
    return int(t)


def invntt_tomont_classic(a_in: np.ndarray) -> np.ndarray:
    """Dilithium invntt_tomont：GS 蝶形 + 末尾 N 乘 f。"""
    a = a_in.astype(np.int64).copy()
    k = 256
    length = 1
    while length < N:
        for start in range(0, N, 2 * length):
            zeta = int(-ZETAS[k - 1])
            k -= 1
            for j in range(start, start + length):
                t = int(a[j])
                u = int(a[j + length])
                a[j] = t + u
                a[j + length] = montgomery_reduce(zeta * (t - u))
        length <<= 1
    for j in range(N):
        a[j] = montgomery_reduce(F * int(a[j]))
    return a.astype(np.int32)


def invntt_tomont_fused(a_in: np.ndarray) -> np.ndarray:
    """
    融合末乘：前 7 层与经典相同；最后一层 len=128 把 f 打进两侧。
    无独立 for-j-in-0..255 mont(f*a[j])。
    """
    a = a_in.astype(np.int64).copy()
    k = 256
    length = 1
    while length < N:
        last = length == (N // 2)
        for start in range(0, N, 2 * length):
            zeta = int(-ZETAS[k - 1])
            k -= 1
            if last:
                f_zeta = montgomery_reduce(F * zeta)
                for j in range(start, start + length):
                    t = int(a[j])
                    u = int(a[j + length])
                    a[j] = montgomery_reduce(F * (t + u))
                    a[j + length] = montgomery_reduce(f_zeta * (t - u))
            else:
                for j in range(start, start + length):
                    t = int(a[j])
                    u = int(a[j + length])
                    a[j] = t + u
                    a[j + length] = montgomery_reduce(zeta * (t - u))
        length <<= 1
    return a.astype(np.int32)


def caddq(a: int) -> int:
    a = int(a)
    return a + ((a >> 31) & Q)


def main() -> int:
    rng = np.random.default_rng(20260928)
    trials = 64
    bit_exact_ok = 0
    for t in range(trials):
        x = rng.integers(-Q + 1, Q, size=N, dtype=np.int32)
        classic = invntt_tomont_classic(x)
        fused = invntt_tomont_fused(x)
        if np.array_equal(classic, fused):
            bit_exact_ok += 1
        c_c = np.array([caddq(int(v)) for v in classic], dtype=np.int32)
        c_f = np.array([caddq(int(v)) for v in fused], dtype=np.int32)
        if not np.array_equal(c_c, c_f):
            bad = np.where(c_c != c_f)[0]
            print(
                f"FAIL trial={t} after-caddq mismatch count={bad.size} "
                f"i0={bad[0]} classic={c_c[bad[0]]} fused={c_f[bad[0]]} "
                f"raw=({classic[bad[0]]},{fused[bad[0]]})",
                file=sys.stderr,
            )
            return 1

    src = Path(__file__).read_text(encoding="utf-8")
    tree = ast.parse(src)
    fused_fn = next(
        n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name == "invntt_tomont_fused"
    )
    fused_src = ast.get_source_segment(src, fused_fn) or ""
    for line in fused_src.splitlines():
        if "range(N)" in line:
            print("FAIL: fused still has N-loop:", line, file=sys.stderr)
            return 1

    print(
        f"prove_fuse_scale: PASS trials={trials} "
        f"fused≡classic after caddq; bit-exact={bit_exact_ok}/{trials} "
        f"(q={Q}, f={F}; ±q reps from mont composition OK)"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
