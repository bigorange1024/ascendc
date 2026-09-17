#!/usr/bin/python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/scripts/verify_result.py
# 角色：ML-KEM-1024 kem-encaps · 路线 cube-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# 【注释补强 · 2026-09-17】
# 本文件：KEM Encaps（FIPS 203 Alg.17） · 路线 cube-ntt 的 Host 对拍脚本。
# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。
# 权威：liboqs（与设备核不同源）；失败返回非 0，供 run.sh 门禁。
# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。
# coding=utf-8
"""
EP07：硬门禁 — c/K vs liboqs Encaps（scripts/liboqs_kem_vs_ascendc_verify.py）。
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """自本脚本向上定位仓库根（须含 AGENTS.md 与 scripts/）。"""
    p = start.resolve()
    for d in [p, *p.parents]:
        if (d / "AGENTS.md").is_file() and (d / "scripts").is_dir():
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")


import numpy as np

_REPO = _repo_root(Path(__file__).resolve())
C_BYTES = 1568
K_BYTES = 32


def main() -> int:
    c = Path("output/c.bin")
    k = Path("output/K.bin")
    if not c.is_file() or c.stat().st_size != C_BYTES:
        print(f"[FAIL] c size want={C_BYTES}")
        return 1
    if not k.is_file() or k.stat().st_size != K_BYTES:
        print(f"[FAIL] K size want={K_BYTES}")
        return 1

    fx = Path("input/encaps_fixture")
    if not (fx / "c.bin").is_file() or not (fx / "K.bin").is_file():
        print("[FAIL] missing encaps_fixture c/K")
        return 1

    cmd = [
        sys.executable,
        str(_REPO / "scripts" / "liboqs_kem_vs_ascendc_verify.py"),
        "--stage",
        "encaps",
        "--fixture-dir",
        str(fx),
        "--ascendc-out",
        "output",
    ]
    print("[EP07] running", " ".join(cmd))
    rc = subprocess.call(cmd)
    if rc != 0:
        got_c = np.fromfile(c, dtype=np.uint8)
        ref_c = np.fromfile(fx / "c.bin", dtype=np.uint8)
        got_k = np.fromfile(k, dtype=np.uint8)
        ref_k = np.fromfile(fx / "K.bin", dtype=np.uint8)
        mx_c = int(np.abs(got_c.astype(np.int16) - ref_c.astype(np.int16)).max())
        mx_k = int(np.abs(got_k.astype(np.int16) - ref_k.astype(np.int16)).max())
        print(f"[EP07] HARD FAIL c_max={mx_c} K_max={mx_k}")
        return 1
    print("[EP07] HARD PASS c/K vs liboqs Encaps max=0")
    print("test pass (EP07 Encaps × liboqs)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
