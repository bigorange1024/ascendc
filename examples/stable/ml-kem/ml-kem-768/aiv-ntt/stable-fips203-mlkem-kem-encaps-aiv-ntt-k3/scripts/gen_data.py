#!/usr/bin/env python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 KEM Encaps（FIPS 203 Alg.17） · aiv-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=3 η1=2；调用方 run.sh。
"""AE-P gen_data：核输入仅 ek|m + NTT 表；权威 golden c/K≡liboqs。

设备同 launch：FO→K + CBD + SampleNTT + ByteDecode + Encrypt。
假绿防护：golden 来自 liboqs；Host FO 仅交叉校验，不写 output/K.bin。

roundtrip：EK_KEM_SRC + M_FILE 喂同字节；默认 SEED_D fixture（--param 768）。
"""
from __future__ import annotations

import hashlib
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
C_LEN = 1088
os.environ.setdefault("MLKEM_PARAM", PARAM)
REF_BIN = REPO / "scripts" / "liboqs_kem_ref"


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def host_fo(ek: bytes, m: bytes) -> tuple[bytes, bytes]:
    """交叉用：K‖coins ← G(m‖H(ek))；不写设备输出。"""
    h = hashlib.sha3_256(ek).digest()
    g = hashlib.sha3_512(m + h).digest()
    return g[:32], g[32:64]


def main() -> None:
    # —— 步骤3：准备 input/output——
    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    if os.environ.get("EK_KEM_SRC") and os.environ.get("M_FILE"):
        ek = Path(os.environ["EK_KEM_SRC"]).read_bytes()
        m = Path(os.environ["M_FILE"]).read_bytes()
        if len(ek) != EK_LEN or len(m) != 32:
            raise SystemExit(f"[BLOCKED] ek/m size ek={len(ek)} m={len(m)}")
        if not REF_BIN.is_file():
            raise SystemExit(f"[BLOCKED] missing {REF_BIN}")
        ek_tmp = out / "_rt_ek_kem.bin"
        ek_tmp.write_bytes(ek)
        c_path2 = out / "golden_c.bin"
        k_path2 = out / "golden_K.bin"
        subprocess.check_call(
            [
                str(REF_BIN),
                "--param",
                PARAM,
                "encaps",
                str(ek_tmp),
                str(c_path2),
                str(k_path2),
                m.hex(),
            ]
        )
        c_liboqs = c_path2.read_bytes()
        k_liboqs = k_path2.read_bytes()
        how = "EK_KEM_SRC+M_FILE"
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
        ek = (fix / "ek_kem.bin").read_bytes()
        m = (fix / "m.bin").read_bytes()
        c_liboqs = (fix / "c.bin").read_bytes()
        k_liboqs = (fix / "K.bin").read_bytes()
        how = f"SEED_D={SEED_D}"

    K, _coins = host_fo(ek, m)
    if K != k_liboqs:
        raise SystemExit("[AE-P] Host FO K ≠ liboqs（交叉失败）")
    if len(c_liboqs) != C_LEN:
        raise SystemExit(f"[AE-P] bad c len={len(c_liboqs)} want {C_LEN}")

    # —— 步骤2：抽出静态 NTT LUT——

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_array(tables, "kKemRoots", np.int32)
    inv_roots = _load_array(tables, "kKemInvRoots", np.int32)
    indices = _load_array(tables, "kKemPermutations", np.uint32)
    inv_indices = _load_array(tables, "kKemInvPermutations", np.uint32)
    gammas = _load_array(tables, "kGammas", np.int32)

    (inp / "ek_kem.bin").write_bytes(ek)
    np.frombuffer(m, dtype=np.uint8).tofile(inp / "m.bin")
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    Path(out / "golden_c.bin").write_bytes(c_liboqs)
    Path(out / "golden_K.bin").write_bytes(k_liboqs)
    print(f"[AE-P] {how} DEVICE_FULL: ek|m+tables; golden c/K=liboqs")


if __name__ == "__main__":
    main()
