#!/usr/bin/python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/scripts/verify_result.py
# 角色：ML-KEM-1024 pke-encrypt · 路线 cube-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# coding=utf-8
"""EN16：硬门禁仅 c vs liboqs max=0（中间态不得作为工程输入/软对拍依赖）。"""
from __future__ import annotations
import subprocess, sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """Walk up to ascendc repo root (AGENTS.md + scripts/)."""
    p = start.resolve()
    for d in [p, *p.parents]:
        if (d / "AGENTS.md").is_file() and (d / "scripts").is_dir():
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")

import numpy as np
_REPO = _repo_root(Path(__file__).resolve())
def verify_c_hard() -> bool:
    asc_c = Path("output/c.bin")
    if not asc_c.is_file():
        print("[c] FAIL missing output/c.bin")
        return False
    fixture = Path("input/liboqs_fixture")
    cmd = [sys.executable, str(_REPO / "scripts" / "liboqs_pke_vs_ascendc_verify.py"),
           "--stage", "encrypt", "--fixture", str(fixture), "--ascendc", "output"]
    print("[c] running", " ".join(cmd))
    rc = subprocess.call(cmd)
    if rc != 0:
        got = np.fromfile("output/c.bin", dtype=np.uint8)
        ref = np.fromfile(fixture / "c.bin", dtype=np.uint8)
        mx = int(np.abs(got.astype(np.int16) - ref.astype(np.int16)).max()) if got.size else -1
        print(f"[c] HARD FAIL max={mx}")
        return False
    print("[c] HARD PASS max=0")
    return True

if __name__ == "__main__":
    if not verify_c_hard():
        print("test FAIL: Encrypt c vs liboqs")
        sys.exit(1)
    print("test pass (EN16 Encrypt 1-launch c ≡ liboqs)")
    sys.exit(0)
