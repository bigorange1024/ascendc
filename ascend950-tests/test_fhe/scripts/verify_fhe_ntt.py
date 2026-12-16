#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""对照设备输出和 Host 数学端点。

正变换比 golden/*_fwd.bin，必须逐项相等且落在 [0,q)。
逆变换比 input/*.bin，也就是原来的系数。
不一致时打印前几个下标，退出码 1。
"""

from __future__ import annotations

import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
N = 65536
CASES = ("all_zero", "one_half", "one_q_minus_one", "random")


def read_q() -> int:
    """与 host_math_ntt_intt.py 同一条 FHE_Q。缺省 134348801。

    范围检查用这个 q。bin 也从 input/<q>、golden/<q>、output/<q> 读，
    避免后一个素数盖住前一个素数的输出。
    """
    raw = os.environ.get("FHE_Q", "").strip()
    if raw == "":
        return 134348801
    try:
        return int(raw, 10)
    except ValueError as exc:
        raise RuntimeError(f"FHE_Q={raw!r} 不是十进制整数") from exc


Q = read_q()


def load(path: Path) -> list[int]:
    """读小端 uint32。长度必须是 N。"""
    blob = path.read_bytes()
    if len(blob) != N * 4:
        raise RuntimeError(f"{path} 长度 {len(blob)} 不是 {N * 4}")
    return list(struct.unpack("<" + "I" * N, blob))


def preview(got: list[int], exp: list[int], limit: int = 5) -> tuple[int, list[tuple[int, int, int]]]:
    """数不一致，并留下前几个 (下标, 设备, 期望)。"""
    bad = 0
    head: list[tuple[int, int, int]] = []
    for i, (g, e) in enumerate(zip(got, exp)):
        if g != e:
            bad += 1
            if len(head) < limit:
                head.append((i, g, e))
    return bad, head


def main() -> int:
    failed = False
    qdir = str(Q)
    for name in CASES:
        fwd = load(ROOT / "output" / qdir / f"{name}_fwd.bin")
        inv = load(ROOT / "output" / qdir / f"{name}_inv.bin")
        exp = load(ROOT / "golden" / qdir / f"{name}_fwd.bin")
        src = load(ROOT / "input" / qdir / f"{name}.bin")
        fwd_range = all(0 <= v < Q for v in fwd)
        inv_range = all(0 <= v < Q for v in inv)
        fwd_bad, fwd_head = preview(fwd, exp)
        inv_bad, inv_head = preview(inv, src)
        ok = fwd_range and inv_range and fwd_bad == 0 and inv_bad == 0
        if ok:
            print(f"[PASS] q={Q} {name} 正变换=[0,q) 与 Host 相同 逆变换回到原系数")
            continue
        failed = True
        print(
            f"[FAIL] q={Q} {name} 正变换范围={fwd_range} 逆变换范围={inv_range} "
            f"正变换不一致={fwd_bad} 逆变换不一致={inv_bad}"
        )
        if fwd_head:
            print(f"    正变换(下标, 设备, Host)={fwd_head}")
        if inv_head:
            print(f"    逆变换(下标, 设备, 原系数)={inv_head}")
    if failed:
        return 1
    print(f"q={Q} 四条向量的设备端点与 Host 相同")
    return 0


if __name__ == "__main__":
    sys.exit(main())
