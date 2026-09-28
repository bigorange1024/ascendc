#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
生成 Gather-INTT 根表（3-limb）与置换表；并在 Host 上仿真设备路径对拍 Dilithium。

布局策略：正向 author 的 8 个绝对布局 L0..L7（CT len=128→1）取逆序
作 INTT 的 L7..L0（GS len=1→128）；相对 Gather 由布局差生成。
末层（len=128）根表已融合 f=41978（无独立 N-pass）。
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
AUTHOR_TABLES = CASE.parent / "probe-f204-aiv-ntt-author" / "generated" / "tables.hpp"
OUT_HPP = CASE / "generated" / "tables.hpp"

Q = 8380417
N = 256
F = 41978
R = 1 << 32
RINV = pow(R % Q, -1, Q)

# 与 prove_fuse_scale / zetas.hpp 同源
ZETAS = [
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
]


def montgomery_reduce(a: int) -> int:
    a = int(a)
    a32 = a & 0xFFFFFFFF
    if a32 >= 0x80000000:
        a32 -= 0x100000000
    t = (a32 * 58728449) & 0xFFFFFFFF
    if t >= 0x80000000:
        t -= 0x100000000
    return (a - t * Q) >> 32


def caddq(a: int) -> int:
    a = int(a)
    return a + ((a >> 31) & Q)


def center_mod(v: int) -> int:
    v = ((v % Q) + Q) % Q
    if v > Q // 2:
        v -= Q
    return v


def bal_divmod(x: int, base: int = 128):
    r = x % base
    if r >= base // 2:
        r -= base
    return (x - r) // base, r


def pack3(v: int) -> tuple[int, int, int]:
    """与 author kDsaRoots 同构：中心化后 balanced base-128，MSB=d0。"""
    x = center_mod(v)
    x, d2 = bal_divmod(x, 128)
    x, d1 = bal_divmod(x, 128)
    return int(x), int(d1), int(d2)


def classic_root(zeta_mont: int) -> int:
    """mont(zeta*x) ≡ classic*x；classic = zeta * R^{-1} mod q。"""
    return (int(zeta_mont) * RINV) % Q


def load_forward_maps() -> list[list[int]]:
    text = AUTHOR_TABLES.read_text(encoding="utf-8")
    m = re.search(r"kDsaPermutations\[2048\] = \{([^}]+)\}", text, re.S)
    if not m:
        raise RuntimeError("cannot parse forward permutations")
    perm = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return [[perm[s * 256 + i] // 4 for i in range(256)] for s in range(8)]


def forward_absolute_layouts(fwd_maps: list[list[int]]) -> list[list[int]]:
    layout = list(range(256))
    layouts = [layout[:]]
    for stage in range(1, 8):
        src = fwd_maps[stage - 1]
        layout = [layout[src[i]] for i in range(256)]
        layouts.append(layout[:])
    return layouts


def rel_gather(cur: list[int], tgt: list[int]) -> list[int]:
    pos = {nat: i for i, nat in enumerate(cur)}
    return [pos[tgt[i]] for i in range(256)]


def dilithium_zeta_for_pair(length: int, left: int, right: int) -> int:
    """返回 Dilithium INTT 在该 pair 上使用的 zeta_mont（= -zetas[k]）。"""
    assert right == left + length
    start = left - (left % length)
    assert start % (2 * length) == 0
    # 重放 k 递减以定位
    k = 256
    leng = 1
    while leng < N:
        for st in range(0, N, 2 * leng):
            k -= 1
            zeta = -ZETAS[k]
            if leng == length and st == start:
                return int(zeta)
        leng <<= 1
    raise RuntimeError("pair not found")


def build_intt_roots(layouts_fwd: list[list[int]]) -> np.ndarray:
    """
    roots[digit, stage, i]：INTT stage s 使用 layouts_fwd[7-s]；
    stage7（最后）融合 f。
    布局与正向相同：digit*1024 + stage*128 + i。
    """
    roots = np.zeros(3072, dtype=np.int32)
    for stage in range(8):
        layout = layouts_fwd[7 - stage]
        length = 1 << stage  # stage0 len=1 ... stage7 len=128
        last = stage == 7
        for i in range(128):
            left = layout[i]
            right = layout[i + 128]
            zeta_mont = dilithium_zeta_for_pair(length, left, right)
            if last:
                # 低半：乘 f；高半：乘 f⊙zeta
                # classic(f) 与 classic(mont(f*zeta))
                lo = classic_root(F)
                hi = classic_root(montgomery_reduce(F * zeta_mont))
                # 低半根在「乘 a(=sum)」路径上，不经标准 GS 的 zeta 槽；
                # 设备末层单独用 lo 乘 sum、hi 乘 diff。表中仍按「每 lane 一对 (lo,hi)」
                # —— 约定：digit 平面存的是 **高半 hi**（与正向「只乘 b」槽位同构），
                # 另把 lo 广播进一根辅助：我们把 lo 也编码进同一 lane 的「对称」——
                # 实际设备末层用 rt_f[stage] 存 lo（128 份相同）+ rt 存 hi。
                # 为少改核结构：digit 表存 hi；lo 存在 stage 的「并行」——见下方 kInttScaleF。
                d0, d1, d2 = pack3(hi)
            else:
                d0, d1, d2 = pack3(classic_root(zeta_mont))
            roots[0 * 1024 + stage * 128 + i] = d0
            roots[1 * 1024 + stage * 128 + i] = d1
            roots[2 * 1024 + stage * 128 + i] = d2
    return roots


def build_scale_f_digits() -> np.ndarray:
    """末层低半乘子 f 的 3-limb（128 lane 广播）。"""
    d0, d1, d2 = pack3(classic_root(F))
    out = np.zeros(3 * 128, dtype=np.int32)
    for dig, d in enumerate((d0, d1, d2)):
        out[dig * 128 : dig * 128 + 128] = d
    return out


def build_intt_maps(layouts_fwd: list[list[int]]) -> np.ndarray:
    """8 张相对 Gather（字节偏移），INTT：G→L7, BF, G→L6, …, G→L0, BF。"""
    maps = np.zeros(8 * 256, dtype=np.uint32)
    cur = list(range(256))
    targets = list(reversed(layouts_fwd))
    for ti, tgt in enumerate(targets):
        g = rel_gather(cur, tgt)
        for i in range(256):
            maps[ti * 256 + i] = g[i] * 4  # 字节偏移
        cur = tgt[:]
    return maps


def fold23(x: int) -> int:
    k = x >> 23  # arithmetic
    return x - k * Q


def mul_fold3(b: int, d0: int, d1: int, d2: int) -> int:
    t = fold23(b * d0)
    t = fold23(t * 128 + b * d1)
    t = fold23(t * 128 + b * d2)
    # CanonicalizeSigned → [0,q)
    if t < 0:
        t += Q
    if t >= Q:
        t -= Q
    if t < 0:
        t += Q
    if t >= Q:
        t -= Q
    return t


def canonicalize_sum(x: int) -> int:
    if x < 0:
        x += Q
    if x >= Q:
        x -= Q
    if x < 0:
        x += Q
    if x >= Q:
        x -= Q
    return x


def gather_intt_sim(a_in: np.ndarray, roots: np.ndarray, maps: np.ndarray, scale_f: np.ndarray) -> np.ndarray:
    """仿真设备：每 stage Gather → GS（末层融 f）。"""
    data = a_in.astype(np.int64).copy()
    for stage in range(8):
        # Gather
        g = [int(maps[stage * 256 + i]) // 4 for i in range(256)]
        data = np.array([data[g[i]] for i in range(256)], dtype=np.int64)
        last = stage == 7
        for i in range(128):
            aa = int(data[i])
            bb = int(data[i + 128])
            sm = aa + bb
            df = aa - bb
            d0 = int(roots[0 * 1024 + stage * 128 + i])
            d1 = int(roots[1 * 1024 + stage * 128 + i])
            d2 = int(roots[2 * 1024 + stage * 128 + i])
            if last:
                s0 = int(scale_f[0 * 128 + i])
                s1 = int(scale_f[1 * 128 + i])
                s2 = int(scale_f[2 * 128 + i])
                data[i] = mul_fold3(sm, s0, s1, s2)
                data[i + 128] = mul_fold3(df, d0, d1, d2)
            else:
                data[i] = canonicalize_sum(sm)
                data[i + 128] = mul_fold3(df, d0, d1, d2)
    return data.astype(np.int32)


def invntt_classic_caddq(a_in: np.ndarray) -> np.ndarray:
    a = a_in.astype(np.int64).copy()
    k = 256
    length = 1
    while length < N:
        for start in range(0, N, 2 * length):
            zeta = -ZETAS[k - 1]
            k -= 1
            for j in range(start, start + length):
                t = int(a[j])
                u = int(a[j + length])
                a[j] = t + u
                a[j + length] = montgomery_reduce(zeta * (t - u))
        length <<= 1
    for j in range(N):
        a[j] = montgomery_reduce(F * int(a[j]))
    return np.array([caddq(int(v)) for v in a], dtype=np.int32)


def emit_hpp(roots: np.ndarray, maps: np.ndarray, scale_f: np.ndarray) -> None:
    def fmt_i32(arr, per=16):
        lines = []
        for i in range(0, len(arr), per):
            chunk = ", ".join(str(int(x)) for x in arr[i : i + per])
            lines.append("    " + chunk + ",")
        return "\n".join(lines)

    def fmt_u32(arr, per=16):
        return fmt_i32(arr, per)

    text = f"""// Gather-INTT tables: reverse of author forward layouts; last-stage f fused.
// Generated by scripts/gen_intt_tables.py — do not hand-edit.
#pragma once
#include <cstdint>
namespace single_ntt {{
// 3-limb INTT roots: digit*1024 + stage*128 + lane；stage7 = f⊙zeta（高半）
alignas(32) inline constexpr int32_t kInttRoots[3072] = {{
{fmt_i32(roots)}
}};
// 末层低半乘子 f 的 3-limb（128 广播）：digit*128 + lane
alignas(32) inline constexpr int32_t kInttScaleF[384] = {{
{fmt_i32(scale_f)}
}};
// 8×256 Gather 字节偏移（INTT：先 Gather 再蝶形）
alignas(32) inline constexpr uint32_t kInttPermutations[2048] = {{
{fmt_u32(maps)}
}};
}} // namespace single_ntt
"""
    OUT_HPP.write_text(text, encoding="utf-8")
    print(f"wrote {OUT_HPP}")


def main() -> int:
    if not AUTHOR_TABLES.is_file():
        print(f"missing author tables: {AUTHOR_TABLES}", file=sys.stderr)
        return 1
    fwd = load_forward_maps()
    layouts = forward_absolute_layouts(fwd)
    roots = build_intt_roots(layouts)
    maps = build_intt_maps(layouts)
    scale_f = build_scale_f_digits()
    emit_hpp(roots, maps, scale_f)

    # Host 仿真门禁
    rng = np.random.default_rng(7)
    for trial in range(16):
        x = rng.integers(0, Q, size=N, dtype=np.int32)
        golden = invntt_classic_caddq(x)
        got = gather_intt_sim(x, roots, maps, scale_f)
        if not np.array_equal(got, golden):
            bad = np.where(got != golden)[0]
            print(
                f"HOST SIM FAIL trial={trial} count={bad.size} "
                f"i0={bad[0]} got={got[bad[0]]} golden={golden[bad[0]]}",
                file=sys.stderr,
            )
            return 1
    print("gen_intt_tables: PASS host Gather-INTT sim ≡ Dilithium invntt_tomont∘caddq")
    return 0


if __name__ == "__main__":
    sys.exit(main())
