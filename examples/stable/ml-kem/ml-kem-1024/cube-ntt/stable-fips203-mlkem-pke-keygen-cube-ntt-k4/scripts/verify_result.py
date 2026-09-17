#!/usr/bin/env python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/scripts/verify_result.py
# 角色：ML-KEM-1024 pke-keygen · 路线 cube-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# -*- coding: utf-8 -*-
"""KG16 verify：ek_pke/dk_pke ≡ liboqs_pke_ref（max abs diff = 0）。"""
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

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "output"


def _cmp(got: Path, golden: Path, label: str) -> tuple[bool, int]:
    if not got.is_file() or not golden.is_file():
        print(f"[FAIL] missing {label}", file=sys.stderr)
        return False, -1
    a = np.fromfile(got, dtype=np.uint8)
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
    backend = "unknown"
    bp = OUT / "cross_backend.txt"
    if bp.is_file() and bp.stat().st_size:
        backend = bp.read_text(encoding="utf-8").strip().splitlines()[0]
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
