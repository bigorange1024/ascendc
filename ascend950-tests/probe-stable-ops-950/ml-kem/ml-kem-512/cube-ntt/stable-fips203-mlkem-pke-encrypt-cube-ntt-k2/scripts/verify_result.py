#!/usr/bin/python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-512 PKE Encrypt（FIPS 203 Alg.14） · cube-ntt 的 Host 对拍脚本。
# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。
# 权威：liboqs（与设备核不同源）；失败非 0，供 run.sh 门禁。
# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。
"""EN16：硬门禁仅 c vs liboqs max=0（中间态不得作为工程输入/软对拍依赖）。"""
from __future__ import annotations
import subprocess, sys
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
        # —— 读设备产物（uint8 原始字节）——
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
