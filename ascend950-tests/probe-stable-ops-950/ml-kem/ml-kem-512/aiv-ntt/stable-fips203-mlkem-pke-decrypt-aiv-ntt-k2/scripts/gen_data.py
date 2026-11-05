#!/usr/bin/env python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-512 PKE Decrypt（FIPS 203 Alg.15） · aiv-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=2 η1=3；调用方 run.sh。
"""AD-D gen_data（ML-KEM-512）：核输入 dk_pke|c + NTT 表；golden=m 来自 liboqs KEM fixture。

说明：无 512 liboqs_pke_ref。用 kem_fixture：dk_pke=dk_kem[:768]；c/m 同 Encaps 向量。
"""
from __future__ import annotations

import os
import re
import subprocess
import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """自本脚本向上定位仓库根（HiDevLab 精简同步可能无 AGENTS.md）。"""
    p = start.resolve()
    for d in [p, *p.parents]:
        scripts = d / "scripts"
        if not scripts.is_dir():
            continue
        # any of these is enough; AGENTS.md is optional on slim remotes
        if (
            (d / "AGENTS.md").is_file()
            or (scripts / "liboqs_kem_fixture.py").is_file()
            or (scripts / "ascend950" / "use-cann91.sh").is_file()
        ):
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")


import numpy as np

CASE = Path(__file__).resolve().parents[1]
REPO = _repo_root(CASE)
SEED_D = int(os.environ.get("SEED_D", "20260619"))


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def main() -> None:
    # —— 步骤1：liboqs 夹具目录——
    fix = CASE / "input" / "liboqs_fixture"
    fix.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            sys.executable,
            str(REPO / "scripts" / "liboqs_kem_fixture.py"),
            "--param",
            "512",
            "--seed-d",
            str(SEED_D),
            "--out-dir",
            str(fix),
        ]
    )
    dk = (fix / "dk_kem.bin").read_bytes()[:768]
    c = (fix / "c.bin").read_bytes()
    m = (fix / "m.bin").read_bytes()
    if len(dk) != 768 or len(c) != 768 or len(m) != 32:
        raise SystemExit(f"[AD-D] bad sizes dk={len(dk)} c={len(c)} m={len(m)}")

    # —— 步骤2：抽出静态 NTT LUT——

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_array(tables, "kKemRoots", np.int32)
    inv_roots = _load_array(tables, "kKemInvRoots", np.int32)
    indices = _load_array(tables, "kKemPermutations", np.uint32)
    inv_indices = _load_array(tables, "kKemInvPermutations", np.uint32)
    gammas = _load_array(tables, "kGammas", np.int32)

    # —— 步骤3：准备 input/output——

    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(exist_ok=True)
    out.mkdir(exist_ok=True)

    (inp / "dk_pke.bin").write_bytes(dk)
    (inp / "c.bin").write_bytes(c)
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    Path(out / "golden_m.bin").write_bytes(m)
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref --param 512 PKE-decrypt-split SEED_D={SEED_D}\n",
        encoding="utf-8",
    )
    print(f"[AD-D] SEED_D={SEED_D} DEVICE_FULL: dk_pke|c+tables; golden_m=liboqs-512")


if __name__ == "__main__":
    main()
