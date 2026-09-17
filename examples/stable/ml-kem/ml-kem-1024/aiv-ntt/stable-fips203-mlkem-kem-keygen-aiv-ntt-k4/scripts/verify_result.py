#!/usr/bin/env python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/…/scripts/verify_result.py
# 角色：ML-KEM-1024 kem-keygen · 路线 aiv-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# coding=utf-8
"""AK-K：output/ek_kem.bin|dk_kem.bin ≡ liboqs golden（max=0）。"""
from __future__ import annotations

import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """Walk up to ascendc repo root (AGENTS.md + scripts/)."""
    p = start.resolve()
    for d in [p, *p.parents]:
        if (d / "AGENTS.md").is_file() and (d / "scripts").is_dir():
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")


import numpy as np

CASE = Path(__file__).resolve().parents[1]


def _cmp(name: str, dst: Path, golden: Path, want: int) -> int:
    a = np.fromfile(dst, dtype=np.uint8)
    b = np.fromfile(golden, dtype=np.uint8)
    if a.shape != (want,) or b.shape != (want,):
        print(f"[FAIL] {name} shape dst={a.shape} golden={b.shape} want={want}")
        return 1
    diff = np.abs(a.astype(np.int16) - b.astype(np.int16))
    mx = int(diff.max())
    mism = int(np.count_nonzero(diff))
    print(f"[AK-K] {name} vs liboqs max={mx} mism_bytes={mism}")
    if mx != 0:
        i = int(np.argmax(diff))
        print(f"[FAIL] {name} first@{i} dst={a[i]} golden={b[i]}")
        return 1
    return 0


def main() -> int:
    rc = 0
    rc |= _cmp("ek_kem", CASE / "output" / "ek_kem.bin", CASE / "output" / "golden_ek_kem.bin", 1568)
    rc |= _cmp("dk_kem", CASE / "output" / "dk_kem.bin", CASE / "output" / "golden_dk_kem.bin", 3168)
    if rc == 0:
        print("[PASS] AK-K ek/dk ≡ liboqs max=0")
    return rc


if __name__ == "__main__":
    sys.exit(main())
