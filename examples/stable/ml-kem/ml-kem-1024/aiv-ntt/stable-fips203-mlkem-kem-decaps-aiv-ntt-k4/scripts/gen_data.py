#!/usr/bin/env python3
# coding=utf-8
# 【注释补强 · 2026-09-17】
# 本文件：KEM Decaps（FIPS 203 Alg.18） · 路线 aiv-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 调用方：run.sh（编译/执行前）；失败须非 0 退出。
"""AD-P gen_data：核输入仅 dk_kem|c + NTT 表；权威 golden=K≡liboqs Decaps。

roundtrip：DK_KEM_SRC + C_SRC[+K_ENC_SRC]；拒绝路径 KEM_DECAPS_REJECT=1。
"""
from __future__ import annotations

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


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    """从 generated/tables.hpp 解析命名数组字面量。"""
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def main() -> None:
    # —— 步骤3：准备 input/output 目录——
    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)
    reject = os.environ.get("KEM_DECAPS_REJECT", "0") == "1"

    if os.environ.get("DK_KEM_SRC") and os.environ.get("C_SRC"):
        dk = Path(os.environ["DK_KEM_SRC"]).read_bytes()
        c = Path(os.environ["C_SRC"]).read_bytes()
        if len(dk) != 3168 or len(c) != 1568:
            raise SystemExit(f"[BLOCKED] dk/c size dk={len(dk)} c={len(c)}")
        sys.path.insert(0, str(REPO / "library" / "shared" / "f203_kem_ref"))
        from kem_ref import kem_decaps
        k_path = out / "golden_K.bin"
        if (not reject) and os.environ.get("K_ENC_SRC"):
            k = Path(os.environ["K_ENC_SRC"]).read_bytes()
            k_path.write_bytes(k)
            how = "DK+C+K_ENC_SRC"
        else:
            kem_decaps(dk, c, k_path)
            k = k_path.read_bytes()
            how = "DK+C+liboqs_decaps" + ("/reject" if reject else "")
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
        dk = (fix / "dk_kem.bin").read_bytes()
        if reject:
            c = (fix / "c_bad.bin").read_bytes()
            k = (fix / "K_reject.bin").read_bytes()
        else:
            c = (fix / "c.bin").read_bytes()
            k = (fix / "K_decaps.bin").read_bytes()
            k_enc = (fix / "K.bin").read_bytes()
            if k != k_enc:
                raise SystemExit("[AD-P] fixture K_decaps != K")
        # —— 步骤6：落盘 liboqs golden（对拍权威）——
        (out / "golden_K.bin").write_bytes(k)
        how = f"SEED_D={SEED_D}" + ("/reject" if reject else "")

    # —— 步骤2：从 generated/tables.hpp 抽出静态 NTT LUT——

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_array(tables, "kKemRoots", np.int32)
    inv_roots = _load_array(tables, "kKemInvRoots", np.int32)
    indices = _load_array(tables, "kKemPermutations", np.uint32)
    inv_indices = _load_array(tables, "kKemInvPermutations", np.uint32)
    gammas = _load_array(tables, "kGammas", np.int32)

    (inp / "dk_kem.bin").write_bytes(dk)
    (inp / "c.bin").write_bytes(c)
    # —— 步骤5：写静态 LUT 到 input/——
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    (out / "cross_backend.txt").write_text(f"liboqs_kem_ref how={how}\n", encoding="utf-8")
    print(f"[AD-P] {how} DEVICE_FULL: dk_kem|c+tables; golden_K=liboqs")


if __name__ == "__main__":
    main()
