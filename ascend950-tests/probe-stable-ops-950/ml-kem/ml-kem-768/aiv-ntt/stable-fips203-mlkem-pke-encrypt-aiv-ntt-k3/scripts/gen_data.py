#!/usr/bin/env python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 PKE Encrypt（FIPS 203 Alg.14） · aiv-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=3 η1=2；调用方 run.sh。
"""AE-E gen_data（ML-KEM-768）：核输入仅 ek_pke|m|r + NTT 表；权威 golden=c≡liboqs Encaps 路径。

夹具：liboqs_kem_fixture --param 768；r←G(m‖H(ek))[32:]（与 Alg.14 FO 同构），c≡fixture。
假绿防护：golden 来自 liboqs，与设备核不同源。
"""
from __future__ import annotations

import hashlib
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
EK_BYTES = 1184
CT_BYTES = 1088


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def fo_coins(ek: bytes, m: bytes) -> bytes:
    """r = G(m‖H(ek))[32:64]（与 KEM Encaps FO 一致）。"""
    h = hashlib.sha3_256(ek).digest()
    g = hashlib.sha3_512(m + h).digest()
    return g[32:64]


def main() -> None:
    # —— 步骤1：liboqs 夹具目录——
    fix = CASE / "input" / "liboqs_fixture"
    fix.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            sys.executable,
            str(REPO / "scripts" / "liboqs_kem_fixture.py"),
            "--param",
            "768",
            "--seed-d",
            str(SEED_D),
            "--out-dir",
            str(fix),
        ]
    )
    ek = (fix / "ek_kem.bin").read_bytes()
    m = (fix / "m.bin").read_bytes()
    c_liboqs = (fix / "c.bin").read_bytes()
    r = fo_coins(ek, m)
    if len(ek) != EK_BYTES or len(c_liboqs) != CT_BYTES:
        raise SystemExit(f"[AE-E] bad sizes ek={len(ek)} c={len(c_liboqs)}")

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

    (inp / "ek_pke.bin").write_bytes(ek)
    (inp / "r.bin").write_bytes(r)
    np.frombuffer(m, dtype=np.uint8).tofile(inp / "m.bin")
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    coins_legacy = inp / "coins.bin"
    if coins_legacy.is_file():
        coins_legacy.unlink()
    Path(out / "golden_c.bin").write_bytes(c_liboqs)
    print(f"[AE-E] SEED_D={SEED_D} DEVICE_FULL: ek_pke|m|r+tables; golden_c=liboqs-768")


if __name__ == "__main__":
    main()
