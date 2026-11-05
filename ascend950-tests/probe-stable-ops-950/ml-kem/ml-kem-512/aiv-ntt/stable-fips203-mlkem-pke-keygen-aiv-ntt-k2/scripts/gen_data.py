#!/usr/bin/env python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-512 PKE KeyGen（FIPS 203 Alg.13） · aiv-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=2 η1=3；调用方 run.sh。
"""AK-G gen_data（ML-KEM-512）：核输入仅 d + NTT 表；golden=ek/dk 自 liboqs KEM fixture 拆 PKE。

设备完成 G/SampleNTT/CBD_η1=3/NTT/matvec/ByteEncode；Host 不写 Â/s/e/ŝ 作核输入。
说明：仓内 liboqs_pke_ref 仅 1024；512 PKE golden 由 KEM KeyGen 拆件（ek_kem≡ek_pke，dk_pke=dk_kem[:768]）。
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
    # KEM seed 前 32B = PKE d；ek_kem≡ek_pke；dk_pke = dk_kem 前 768B
    kem_seed = (fix / "kem_seed.bin").read_bytes()
    d = kem_seed[:32]
    ek = (fix / "ek_kem.bin").read_bytes()
    dk_kem = (fix / "dk_kem.bin").read_bytes()
    dk = dk_kem[:768]
    if len(d) != 32 or len(ek) != 800 or len(dk) != 768:
        raise SystemExit(f"[AK-G] bad fixture sizes d={len(d)} ek={len(ek)} dk={len(dk)}")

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

    (inp / "d.bin").write_bytes(d)
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    Path(out / "golden_ek_pke.bin").write_bytes(ek)
    Path(out / "golden_dk_pke.bin").write_bytes(dk)
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref --param 512 SEED_D={SEED_D} (PKE split)\n", encoding="utf-8"
    )
    print(f"[AK-G] SEED_D={SEED_D} DEVICE_FULL: d+tables; golden ek/dk=liboqs-512 split")


if __name__ == "__main__":
    main()
