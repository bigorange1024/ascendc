#!/usr/bin/env python3
# coding=utf-8
# 【注释补强 · 2026-09-17】
# 本文件：KEM Encaps（FIPS 203 Alg.17） · 路线 aiv-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 调用方：run.sh（编译/执行前）；失败须非 0 退出。
"""AE-P gen_data：核输入仅 ek|m + NTT 表；权威 golden c/K≡liboqs。

roundtrip：EK_KEM_SRC + M_FILE 喂同字节；默认 SEED_D fixture。
"""
from __future__ import annotations

import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    p = start.resolve()
    for d in [p, *p.parents]:
        if (d / "AGENTS.md").is_file() and (d / "scripts").is_dir():
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")

import numpy as np

CASE = Path(__file__).resolve().parents[1]
REPO = _repo_root(CASE)
SEED_D = int(os.environ.get("SEED_D", "20260619"))
REF_BIN = REPO / "scripts" / "liboqs_kem_ref"


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    """从 generated/tables.hpp 解析命名数组字面量。"""
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def host_fo(ek: bytes, m: bytes) -> tuple[bytes, bytes]:
    h = hashlib.sha3_256(ek).digest()
    g = hashlib.sha3_512(m + h).digest()
    return g[:32], g[32:64]


def main() -> None:
    # —— 步骤3：准备 input/output 目录——
    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    if os.environ.get("EK_KEM_SRC") and os.environ.get("M_FILE"):
        ek = Path(os.environ["EK_KEM_SRC"]).read_bytes()
        m = Path(os.environ["M_FILE"]).read_bytes()
        if len(ek) != 1568 or len(m) != 32:
            raise SystemExit(f"[BLOCKED] ek/m size ek={len(ek)} m={len(m)}")
        sys.path.insert(0, str(REPO / "library" / "shared" / "f203_kem_ref"))
        from kem_ref import kem_encaps
        c_path2 = out / "golden_c.bin"
        k_path2 = out / "golden_K.bin"
        kem_encaps(ek, m, c_path2, k_path2)
        c_liboqs = c_path2.read_bytes()
        k_liboqs = k_path2.read_bytes()
        how = "EK_KEM_SRC+M_FILE"
    else:
        # —— 步骤1：liboqs 夹具目录（权威种子/密钥材料）——
        fix = inp / "liboqs_fixture"
        fix.mkdir(parents=True, exist_ok=True)
        subprocess.check_call(
            [
                sys.executable,
                str(REPO / "scripts" / "liboqs_kem_fixture.py"),
                "--param", "1024", "--seed-d", str(SEED_D), "--out-dir", str(fix),
            ]
        )
        ek = (fix / "ek_kem.bin").read_bytes()
        m = (fix / "m.bin").read_bytes()
        c_liboqs = (fix / "c.bin").read_bytes()
        k_liboqs = (fix / "K.bin").read_bytes()
        how = f"SEED_D={SEED_D}"

    K, _coins = host_fo(ek, m)
    if K != k_liboqs:
        raise SystemExit("[AE-P] Host FO K ≠ liboqs（交叉失败）")

    # —— 步骤2：从 generated/tables.hpp 抽出静态 NTT LUT——

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_array(tables, "kKemRoots", np.int32)
    inv_roots = _load_array(tables, "kKemInvRoots", np.int32)
    indices = _load_array(tables, "kKemPermutations", np.uint32)
    inv_indices = _load_array(tables, "kKemInvPermutations", np.uint32)
    gammas = _load_array(tables, "kGammas", np.int32)

    (inp / "ek_kem.bin").write_bytes(ek)
    # —— 步骤5：写静态 LUT 到 input/——
    np.frombuffer(m, dtype=np.uint8).tofile(inp / "m.bin")
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    # —— 步骤6：落盘 liboqs golden（对拍权威）——
    Path(out / "golden_c.bin").write_bytes(c_liboqs)
    Path(out / "golden_K.bin").write_bytes(k_liboqs)
    print(f"[AE-P] {how} DEVICE_FULL: ek|m+tables; golden c/K=liboqs")


if __name__ == "__main__":
    main()
