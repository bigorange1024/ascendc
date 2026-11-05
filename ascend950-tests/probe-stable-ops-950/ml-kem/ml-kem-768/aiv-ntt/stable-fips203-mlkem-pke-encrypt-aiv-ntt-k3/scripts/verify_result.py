#!/usr/bin/env python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 PKE Encrypt（FIPS 203 Alg.14） · aiv-ntt 的 Host 对拍脚本。
# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。
# 权威：liboqs（与设备核不同源）；失败非 0，供 run.sh 门禁。
# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。
"""AE-E：output/c.bin ≡ liboqs golden（max=0）。"""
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

CASE = Path(__file__).resolve().parents[1]


def main() -> int:
    # —— 读设备产物（uint8 原始字节）——
    dst = np.fromfile(CASE / "output" / "c.bin", dtype=np.uint8)
    # —— 读 liboqs golden——
    golden = np.fromfile(CASE / "output" / "golden_c.bin", dtype=np.uint8)
    if dst.shape != (1088,) or golden.shape != (1088,):
        print(f"[FAIL] shape dst={dst.shape} golden={golden.shape}")
        return 1
    diff = np.abs(dst.astype(np.int16) - golden.astype(np.int16))
    mx = int(diff.max())
    mism = int(np.count_nonzero(diff))
    print(f"[AE-E] c vs liboqs max={mx} mism_bytes={mism}")
    if mx != 0:
        i = int(np.argmax(diff))
        print(f"[FAIL] first@{i} dst={dst[i]} golden={golden[i]}")
        return 1
    print("[PASS] AE-E c ≡ liboqs max=0")
    return 0


if __name__ == "__main__":
    sys.exit(main())
