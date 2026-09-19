#!/usr/bin/env python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 KEM KeyGen（FIPS 203 Alg.16） · aiv-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=3 η1=2；调用方 run.sh。
"""AK-K gen_data：核输入仅 d|z[64] + NTT 表；权威 golden=ek/dk≡liboqs KEM KeyGen。

roundtrip：KEM_KG_EXT_SEED=1 + input/kem_seed.bin（64B=d‖z）喂同字节；
默认：SEED_D 定点 fixture（--param 768）。
"""
from __future__ import annotations

import os
import re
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

CASE = Path(__file__).resolve().parents[1]
REPO = _repo_root(CASE)
SEED_D = int(os.environ.get("SEED_D", "20260619"))
PARAM = "768"
EK_LEN = 1184
DK_LEN = 2400
REF_BIN = REPO / "scripts" / "liboqs_kem_ref"


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def _load_tables():
    # —— 步骤2：抽出静态 NTT LUT——
    tables = CASE / "generated" / "tables.hpp"
    return (
        _load_array(tables, "kKemRoots", np.int32),
        _load_array(tables, "kKemInvRoots", np.int32),
        _load_array(tables, "kKemPermutations", np.uint32),
        _load_array(tables, "kKemInvPermutations", np.uint32),
        _load_array(tables, "kGammas", np.int32),
    )


def main() -> None:
    # —— 步骤3：准备 input/output——
    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    if os.environ.get("KEM_KG_EXT_SEED", "0") == "1":
        seed_p = inp / "kem_seed.bin"
        if not seed_p.is_file():
            raise SystemExit("[BLOCKED] KEM_KG_EXT_SEED=1 需要 input/kem_seed.bin")
        dz = seed_p.read_bytes()
        if len(dz) != 64:
            raise SystemExit(f"[BLOCKED] kem_seed.bin len={len(dz)}")
        if not REF_BIN.is_file():
            raise SystemExit(f"[BLOCKED] missing {REF_BIN}")
        ek_path = out / "golden_ek_kem.bin"
        dk_path = out / "golden_dk_kem.bin"
        subprocess.check_call(
            [str(REF_BIN), "--param", PARAM, "keygen", str(ek_path), str(dk_path), dz.hex()]
        )
        ek = ek_path.read_bytes()
        dk = dk_path.read_bytes()
        how = "kem_seed.bin(ext)"
    else:
        # —— 步骤1：liboqs 夹具目录——
        fix = inp / "liboqs_fixture"
        fix.mkdir(parents=True, exist_ok=True)
        subprocess.check_call(
            [
                sys.executable,
                str(REPO / "scripts" / "liboqs_kem_fixture.py"),
                "--param",
                PARAM,
                "--seed-d",
                str(SEED_D),
                "--out-dir",
                str(fix),
            ]
        )
        dz = (fix / "kem_seed.bin").read_bytes()
        ek = (fix / "ek_kem.bin").read_bytes()
        dk = (fix / "dk_kem.bin").read_bytes()
        (out / "golden_ek_kem.bin").write_bytes(ek)
        (out / "golden_dk_kem.bin").write_bytes(dk)
        how = f"SEED_D={SEED_D}"

    if len(dz) != 64 or len(ek) != EK_LEN or len(dk) != DK_LEN:
        raise SystemExit(f"[AK-K] bad sizes dz={len(dz)} ek={len(ek)} dk={len(dk)}")

    roots, inv_roots, indices, inv_indices, gammas = _load_tables()
    (inp / "dz.bin").write_bytes(dz)
    (inp / "kem_seed.bin").write_bytes(dz)
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    (out / "cross_backend.txt").write_text(f"liboqs_kem_ref how={how}\n", encoding="utf-8")
    print(f"[AK-K] {how} DEVICE_FULL: dz+tables; golden ek/dk=liboqs")


if __name__ == "__main__":
    main()
