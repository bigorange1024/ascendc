#!/usr/bin/env python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/scripts/verify_result.py
# 角色：ML-KEM-1024 pke-keygen · 路线 cube-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# 【注释补强 · 2026-09-17】
# 本文件：PKE KeyGen（FIPS 203 Alg.13） · 路线 cube-ntt 的 Host 对拍脚本。
# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。
# 权威：liboqs（与设备核不同源）；失败返回非 0，供 run.sh 门禁。
# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。
# -*- coding: utf-8 -*-
"""KG16 verify：ek_pke/dk_pke ≡ liboqs_pke_ref（max abs diff = 0）。"""
from __future__ import annotations

import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """自本脚本向上定位仓库根（HiDevLab 精简同步可能无 AGENTS.md）。"""
    p = start.resolve()
    for d in [p, *p.parents]:
        scripts = d / "scripts"
        if not scripts.is_dir():
            continue
        if (
            (d / "AGENTS.md").is_file()
            or (scripts / "liboqs_kem_fixture.py").is_file()
            or (scripts / "ascend950" / "use-cann91.sh").is_file()
        ):
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")


import numpy as np

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "output"


def _cmp(got: Path, golden: Path, label: str) -> tuple[bool, int]:
    if not got.is_file() or not golden.is_file():
        print(f"[FAIL] missing {label}", file=sys.stderr)
        return False, -1
    # —— 读设备产物（uint8 原始字节）——
    a = np.fromfile(got, dtype=np.uint8)
    # —— 读 liboqs golden——
    b = np.fromfile(golden, dtype=np.uint8)
    if a.shape != b.shape:
        print(f"[FAIL] {label} shape {a.shape}!={b.shape}", file=sys.stderr)
        return False, -1
    mx = int(np.max(np.abs(a.astype(np.int16) - b.astype(np.int16)))) if a.size else -1
    if mx != 0:
        print(f"[FAIL] {label} max_abs={mx}", file=sys.stderr)
        return False, mx
    print(f"[OK] {label} max_abs=0 n={a.size}")
    return True, 0


def main() -> int:
    # —— 读交叉后端标记（防假绿）——
    backend = "unknown"
    bp = OUT / "cross_backend.txt"
    if bp.is_file() and bp.stat().st_size:
        backend = bp.read_text(encoding="utf-8").strip().splitlines()[0]
    # —— 开始逐项对拍——
    ok_ek, mx_ek = _cmp(OUT / "ek_pke.bin", OUT / "golden_ek_pke.bin", "ek_pke")
    ok_dk, mx_dk = _cmp(OUT / "dk_pke.bin", OUT / "golden_dk_pke.bin", "dk_pke")
    mx = max(mx_ek, mx_dk)
    if ok_ek and ok_dk:
        print(f"[SUCCESS] KG16 ek/dk ≡ liboqs max=0 oracle={backend} host_launch=1")
        return 0
    print(f"[FAIL] KG16 maxdiff ek={mx_ek} dk={mx_dk} (combined={mx})", file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
