#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成 N=65536 的系数、端点 golden，以及设备核用的旋转因子表。

本脚本在流水线里的位置：只产 bin。正变换 golden 直接调用
host_math_ntt_intt.py，不把二维拆分当成另一套定义。
表的切分和 include/fhe_ntt_tables.hpp 的偏移一一对应，
设备核按这个顺序读。逆变换的 N^{-1} 只出现在 fin 表里。

与 golden 的关系：input/<q>/*.bin 是四条系数；golden/<q>/*_fwd.bin 是
host 正变换；逆变换的期望就是原来的系数，不另写一份。
每个 q 单独一个目录，后一个素数不覆盖前一个素数的 bin。
"""

from __future__ import annotations

import importlib.util
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "scripts" / "host_math_ntt_intt.py"

N = 65536
N1 = 64
N2 = 1024
COL_STAGES = 10
COL_PAIRS = 512
ROW_STAGES = 6
ROW_PAD = 64

# 与 fhe_ntt_tables.hpp 同一条偏移链。改一边必须改另一边。
OFF_PSI_W = 0
OFF_PSI_WS = OFF_PSI_W + N
OFF_COL_REV = OFF_PSI_WS + N
OFF_COL_W = OFF_COL_REV + N2
OFF_COL_WS = OFF_COL_W + COL_STAGES * COL_PAIRS
OFF_POINT_W = OFF_COL_WS + COL_STAGES * COL_PAIRS
OFF_POINT_WS = OFF_POINT_W + N
OFF_ROW_REV = OFF_POINT_WS + N
OFF_ROW_U = OFF_ROW_REV + ROW_PAD
OFF_ROW_V = OFF_ROW_U + ROW_STAGES * ROW_PAD
OFF_ROW_W = OFF_ROW_V + ROW_STAGES * ROW_PAD
OFF_ROW_WS = OFF_ROW_W + ROW_STAGES * ROW_PAD
OFF_INV_COL_W = OFF_ROW_WS + ROW_STAGES * ROW_PAD
OFF_INV_COL_WS = OFF_INV_COL_W + COL_STAGES * COL_PAIRS
OFF_INV_POINT_W = OFF_INV_COL_WS + COL_STAGES * COL_PAIRS
OFF_INV_POINT_WS = OFF_INV_POINT_W + N
OFF_INV_ROW_W = OFF_INV_POINT_WS + N
OFF_INV_ROW_WS = OFF_INV_ROW_W + ROW_STAGES * ROW_PAD
OFF_FIN_W = OFF_INV_ROW_WS + ROW_STAGES * ROW_PAD
OFF_FIN_WS = OFF_FIN_W + N
TABLE_ELEMS = OFF_FIN_WS + N


def load_host():
    """加载 Host 对照模块，拿到 q、ψ 和四条向量。"""
    spec = importlib.util.spec_from_file_location("host_math_ntt_intt", HOST)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"无法加载 {HOST}")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def bit_reverse_table(n: int) -> list[int]:
    """n 点位逆序。rev[i] 是 i 的低 log2(n) 位翻转。"""
    bits = n.bit_length() - 1
    rev = [0] * n
    for i in range(n):
        r = 0
        x = i
        for _ in range(bits):
            r = (r << 1) | (x & 1)
            x >>= 1
        rev[i] = r
    return rev


def shoup(w: int, q: int) -> int:
    """floor(w · 2^32 / q)。w < q 时结果放得进 uint32。"""
    return (w << 32) // q


def stage_twiddles(n: int, omega: int, q: int) -> tuple[list[int], list[int]]:
    """DIT 每一级、每一对的根，顺序与设备核的 start/j 循环一致。

    返回拉直后的 w 和 w_shoup。列是 10×512，行在外面再补到 64。
    """
    ws: list[int] = []
    wss: list[int] = []
    length = 2
    while length <= n:
        half = length // 2
        w_len = pow(omega, n // length, q)
        start = 0
        while start < n:
            w = 1
            for _j in range(half):
                ws.append(w)
                wss.append(shoup(w, q))
                w = w * w_len % q
            start += length
        length *= 2
    return ws, wss


def row_pairs(omega_row: int, q: int) -> tuple[list[int], list[int], list[int], list[int]]:
    """64 点 DIT 的下标和根。每一级 32 对，后面补 32 个 0，设备用 lane<32 的掩码。"""
    us: list[int] = []
    vs: list[int] = []
    ws: list[int] = []
    wss: list[int] = []
    length = 2
    while length <= N1:
        half = length // 2
        w_len = pow(omega_row, N1 // length, q)
        stage_u: list[int] = []
        stage_v: list[int] = []
        stage_w: list[int] = []
        start = 0
        while start < N1:
            w = 1
            for j in range(half):
                stage_u.append(start + j)
                stage_v.append(start + j + half)
                stage_w.append(w)
                w = w * w_len % q
            start += length
        pad = ROW_PAD - len(stage_u)
        us.extend(stage_u + [0] * pad)
        vs.extend(stage_v + [0] * pad)
        ws.extend(stage_w + [0] * pad)
        wss.extend([shoup(x, q) for x in stage_w] + [0] * pad)
        length *= 2
    return us, vs, ws, wss


def point_table(omega: int, q: int) -> list[int]:
    """下标 k2·64+j1 处放 ω^{k2·j1}。"""
    out = [0] * N
    for k2 in range(N2):
        step = pow(omega, k2, q)
        p = 1
        for j1 in range(N1):
            out[k2 * N1 + j1] = p
            p = p * step % q
    return out


def powers(base: int, q: int) -> list[int]:
    """base^j，j 从 0 到 N-1。"""
    out = [0] * N
    p = 1
    for j in range(N):
        out[j] = p
        p = p * base % q
    return out


def put(buf: list[int], offset: int, values: list[int]) -> None:
    """把 values 写进表的指定偏移。越界就失败，不默默截断。"""
    end = offset + len(values)
    if end > len(buf):
        raise RuntimeError(f"表写越界 offset={offset} n={len(values)} cap={len(buf)}")
    buf[offset:end] = values


def build_tables(hm) -> list[int]:
    """组装设备表。正变换根是 ω，逆变换根是 ω^{-1}。"""
    q = hm.Q
    if TABLE_ELEMS != 548160:
        raise RuntimeError(f"表长度 {TABLE_ELEMS} 与头文件 static_assert 不一致")
    buf = [0] * TABLE_ELEMS
    psi = powers(hm.PSI, q)
    put(buf, OFF_PSI_W, psi)
    put(buf, OFF_PSI_WS, [shoup(w, q) for w in psi])
    put(buf, OFF_COL_REV, bit_reverse_table(N2))

    wcol = pow(hm.OMEGA, N1, q)
    col_w, col_ws = stage_twiddles(N2, wcol, q)
    if len(col_w) != COL_STAGES * COL_PAIRS:
        raise RuntimeError(f"列根条数 {len(col_w)}")
    put(buf, OFF_COL_W, col_w)
    put(buf, OFF_COL_WS, col_ws)
    point = point_table(hm.OMEGA, q)
    put(buf, OFF_POINT_W, point)
    put(buf, OFF_POINT_WS, [shoup(w, q) for w in point])

    put(buf, OFF_ROW_REV, bit_reverse_table(N1))
    wrow = pow(hm.OMEGA, N2, q)
    row_u, row_v, row_w, row_ws = row_pairs(wrow, q)
    put(buf, OFF_ROW_U, row_u)
    put(buf, OFF_ROW_V, row_v)
    put(buf, OFF_ROW_W, row_w)
    put(buf, OFF_ROW_WS, row_ws)

    wcol_inv = pow(hm.OMEGA_INV, N1, q)
    inv_col_w, inv_col_ws = stage_twiddles(N2, wcol_inv, q)
    put(buf, OFF_INV_COL_W, inv_col_w)
    put(buf, OFF_INV_COL_WS, inv_col_ws)
    inv_point = point_table(hm.OMEGA_INV, q)
    put(buf, OFF_INV_POINT_W, inv_point)
    put(buf, OFF_INV_POINT_WS, [shoup(w, q) for w in inv_point])
    wrow_inv = pow(hm.OMEGA_INV, N2, q)
    _u, _v, inv_row_w, inv_row_ws = row_pairs(wrow_inv, q)
    put(buf, OFF_INV_ROW_W, inv_row_w)
    put(buf, OFF_INV_ROW_WS, inv_row_ws)

    # 逆变换写出因子：N^{-1} · ψ^{-j}。蝶形里不乘 N^{-1}。
    psi_inv = powers(hm.PSI_INV, q)
    fin = [hm.N_INV * p % q for p in psi_inv]
    put(buf, OFF_FIN_W, fin)
    put(buf, OFF_FIN_WS, [shoup(w, q) for w in fin])
    return buf


def pack(values: list[int]) -> bytes:
    """小端 uint32。调用方保证每个值都在 uint32 范围内。"""
    return struct.pack("<" + "I" * len(values), *values)


def main() -> None:
    hm = load_host()
    # N 仍是 65536。q 来自 host 模块的 FHE_Q，导入时已经核对区间、素数和 2N | (q-1)。
    # 表偏移不变，只按这个 q 重算表值。每个 q 单独目录，输出不互相覆盖。
    if hm.N != N:
        raise RuntimeError(f"Host 的 N={hm.N} 不是锁定值 {N}")
    qname = str(hm.Q)
    inp = ROOT / "input" / qname
    golden = ROOT / "golden" / qname
    inp.mkdir(parents=True, exist_ok=True)
    golden.mkdir(parents=True, exist_ok=True)

    tables = build_tables(hm)
    (inp / "tables.bin").write_bytes(pack(tables))
    print(f"tables elems={len(tables)} bytes={len(tables) * 4} q={hm.Q} psi={hm.PSI}")

    # 四条向量的形状锁在这里：全 0、下标 0 为 floor(q/2)、下标 1 为 q-1、
    # 种子 20261215 的系数在 [0,q)。换 q 只改这些值的上界，不改下标。
    cases = list(hm.make_cases())
    named = {name: coeffs for name, coeffs, _kind in cases}
    half = named["one_half"]
    edge = named["one_q_minus_one"]
    if named["all_zero"] != [0] * N:
        raise RuntimeError("all_zero 不是全 0")
    if half[0] != hm.Q // 2 or any(v != 0 for v in half[1:]):
        raise RuntimeError("one_half 不是下标 0 为 floor(q/2)")
    if edge[0] != 0 or edge[1] != hm.Q - 1 or any(v != 0 for v in edge[2:]):
        raise RuntimeError("one_q_minus_one 不是下标 1 为 q-1")
    if any(v < 0 or v >= hm.Q for v in named["random"]):
        raise RuntimeError("random 系数不在 [0,q)")

    for name, coeffs, _kind in cases:
        fwd = hm.negacyclic_forward(coeffs)
        if any(v < 0 or v >= hm.Q for v in fwd):
            raise RuntimeError(f"{name} 的 Host 正变换不在 [0,q)")
        (inp / f"{name}.bin").write_bytes(pack(coeffs))
        (golden / f"{name}_fwd.bin").write_bytes(pack(fwd))
        print(f"case {name} a0={coeffs[0]} y0={fwd[0]}")


if __name__ == "__main__":
    main()
