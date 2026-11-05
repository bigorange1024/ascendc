#!/usr/bin/env python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/…/scripts/verify_result.py
# 角色：ML-KEM-1024 pke-keygen · 路线 aiv-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# 【注释补强 · 2026-09-17】
# 本文件：PKE KeyGen（FIPS 203 Alg.13） · 路线 aiv-ntt 的 Host 对拍脚本。
# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。
# 权威：liboqs（与设备核不同源）；失败返回非 0，供 run.sh 门禁。
# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。
# coding=utf-8
"""AK-G：output/ek_pke.bin|dk_pke.bin ≡ liboqs golden（max=0）。"""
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


def _cmp(name: str, dst: Path, golden: Path, want: int) -> int:
    # —— 读设备产物（uint8 原始字节）——
    a = np.fromfile(dst, dtype=np.uint8)
    # —— 读 liboqs golden——
    b = np.fromfile(golden, dtype=np.uint8)
    if a.shape != (want,) or b.shape != (want,):
        print(f"[FAIL] {name} shape dst={a.shape} golden={b.shape} want={want}")
        return 1
    diff = np.abs(a.astype(np.int16) - b.astype(np.int16))
    mx = int(diff.max())
    mism = int(np.count_nonzero(diff))
    print(f"[AK-G] {name} vs liboqs max={mx} mism_bytes={mism}")
    if mx != 0:
        i = int(np.argmax(diff))
        print(f"[FAIL] {name} first@{i} dst={a[i]} golden={b[i]}")
        return 1
    return 0


def main() -> int:
    # —— 开始逐项对拍——
    rc = 0
    rc |= _cmp("ek_pke", CASE / "output" / "ek_pke.bin", CASE / "output" / "golden_ek_pke.bin", 1568)
    rc |= _cmp("dk_pke", CASE / "output" / "dk_pke.bin", CASE / "output" / "golden_dk_pke.bin", 1536)
    if rc == 0:
        print("[PASS] AK-G ek/dk ≡ liboqs max=0")
    return rc


if __name__ == "__main__":
    sys.exit(main())
