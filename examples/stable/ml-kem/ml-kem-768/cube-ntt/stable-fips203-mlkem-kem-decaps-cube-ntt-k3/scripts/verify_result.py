#!/usr/bin/python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 KEM Decaps（FIPS 203 Alg.18） · cube-ntt 的 Host 对拍脚本。
# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。
# 权威：liboqs（与设备核不同源）；失败非 0，供 run.sh 门禁。
# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。
"""
DP07：硬门禁 — K vs liboqs Decaps（scripts/liboqs_kem_vs_ascendc_verify.py --stage decaps）。

fixture 目录：input/liboqs_fixture（liboqs_kem_fixture --param 768）；
兼容旧路径 input/decaps_fixture。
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
K_BYTES = 32


def main() -> int:
    # —— 读交叉后端标记（防假绿）——
    backend = Path("output/cross_backend.txt")
    if not backend.is_file():
        print("[FAIL] missing cross_backend.txt", file=sys.stderr)
        return 2
    backend_line = backend.read_text(encoding="utf-8").strip().splitlines()[0]
    if backend_line != "liboqs":
        print(f"[FAIL] cross_backend must start with liboqs, got {backend_line!r}", file=sys.stderr)
        return 2

    k = Path("output/K.bin")
    if not k.is_file() or k.stat().st_size != K_BYTES:
        print(f"[FAIL] K size want={K_BYTES}", file=sys.stderr)
        return 1

    fx = Path("input/liboqs_fixture")
    if not (fx / "K.bin").is_file() or not (fx / "K_decaps.bin").is_file():
        fx = Path("input/decaps_fixture")
    if not (fx / "K.bin").is_file() or not (fx / "K_decaps.bin").is_file():
        print("[FAIL] missing liboqs_fixture/decaps_fixture K/K_decaps", file=sys.stderr)
        return 1

    cmd = [
        sys.executable,
        str(_REPO / "scripts" / "liboqs_kem_vs_ascendc_verify.py"),
        "--stage",
        "decaps",
        "--fixture-dir",
        str(fx),
        "--ascendc-out",
        "output",
    ]
    print("[DP07] running", " ".join(cmd))
    rc = subprocess.call(cmd)
    if rc != 0:
        # —— 读设备产物（uint8 原始字节）——
        got = np.fromfile(k, dtype=np.uint8)
        ref = np.fromfile(fx / "K_decaps.bin", dtype=np.uint8)
        mx = int(np.abs(got.astype(np.int16) - ref.astype(np.int16)).max())
        print(f"[DP07] HARD FAIL K_max={mx}", file=sys.stderr)
        return 1
    print("[DP07] HARD PASS K vs liboqs Decaps max=0")
    print("test pass (DP07 Decaps × liboqs)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
