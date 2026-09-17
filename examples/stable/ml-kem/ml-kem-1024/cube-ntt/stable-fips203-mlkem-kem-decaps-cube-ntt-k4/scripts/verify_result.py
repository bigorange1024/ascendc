#!/usr/bin/python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/scripts/verify_result.py
# 角色：ML-KEM-1024 kem-decaps · 路线 cube-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# 【注释补强 · 2026-09-17】
# 本文件：KEM Decaps（FIPS 203 Alg.18） · 路线 cube-ntt 的 Host 对拍脚本。
# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。
# 权威：liboqs（与设备核不同源）；失败返回非 0，供 run.sh 门禁。
# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。
# coding=utf-8
"""
DP07：硬门禁 — K vs liboqs Decaps（scripts/liboqs_kem_vs_ascendc_verify.py --stage decaps）。
另断言 host_launch 已由 main 打印；本脚本只对拍字节。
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
    if not backend.is_file() or backend.read_text(encoding="utf-8").strip() != "liboqs":
        print("[FAIL] cross_backend must be liboqs", file=sys.stderr)
        return 2

    k = Path("output/K.bin")
    if not k.is_file() or k.stat().st_size != K_BYTES:
        print(f"[FAIL] K size want={K_BYTES}", file=sys.stderr)
        return 1

    fx = Path("input/decaps_fixture")
    if not (fx / "K.bin").is_file() or not (fx / "K_decaps.bin").is_file():
        print("[FAIL] missing decaps_fixture K/K_decaps", file=sys.stderr)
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
