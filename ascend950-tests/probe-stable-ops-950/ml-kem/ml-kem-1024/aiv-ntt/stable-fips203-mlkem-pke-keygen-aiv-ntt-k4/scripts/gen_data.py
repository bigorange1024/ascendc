#!/usr/bin/env python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/…/scripts/gen_data.py
# 角色：ML-KEM-1024 pke-keygen · 路线 aiv-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# 【注释补强 · 2026-09-17】
# 本文件：PKE KeyGen（FIPS 203 Alg.13） · 路线 aiv-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 调用方：run.sh（编译/执行前）；失败须非 0 退出。
# coding=utf-8
"""AK-G gen_data：核输入仅 d + NTT 表；权威 golden=ek/dk≡liboqs PKE KeyGen。

设备完成 G/SampleNTT/CBD/NTT/matvec/ByteEncode；Host 不写 Â/s/e/ŝ 作核输入。
假绿防护：golden 来自 liboqs_pke_ref，与设备核不同源。
"""
from __future__ import annotations

import os
import re
import shutil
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

sys.path.insert(0, str(REPO / "scripts"))
from liboqs_pke_fixture import generate_fixture  # noqa: E402


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    """从 generated/tables.hpp 解析命名数组字面量。"""
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def main() -> None:
    # —— 步骤1：liboqs 夹具目录（权威种子/密钥材料）——
    fix = CASE / "input" / "liboqs_fixture"
    # —— 步骤1：生成 liboqs fixture——
    generate_fixture(fix, SEED_D)
    d = (fix / "d.bin").read_bytes()
    ek = (fix / "ek_pke.bin").read_bytes()
    dk = (fix / "dk_pke.bin").read_bytes()
    if len(d) != 32 or len(ek) != 1568 or len(dk) != 1536:
        raise SystemExit(f"[AK-G] bad fixture sizes d={len(d)} ek={len(ek)} dk={len(dk)}")

    # —— 步骤2：从 generated/tables.hpp 抽出静态 NTT LUT——

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_array(tables, "kKemRoots", np.int32)
    inv_roots = _load_array(tables, "kKemInvRoots", np.int32)
    indices = _load_array(tables, "kKemPermutations", np.uint32)
    inv_indices = _load_array(tables, "kKemInvPermutations", np.uint32)
    gammas = _load_array(tables, "kGammas", np.int32)

    # —— 步骤3：准备 input/output 目录——

    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(exist_ok=True)
    out.mkdir(exist_ok=True)

    # —— 步骤4：写生产输入 d[32]（禁写中间态）——

    (inp / "d.bin").write_bytes(d)
    # —— 步骤5：写静态 LUT 到 input/——
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    # —— 步骤6：落盘 liboqs golden（对拍权威）——
    Path(out / "golden_ek_pke.bin").write_bytes(ek)
    Path(out / "golden_dk_pke.bin").write_bytes(dk)
    shutil.copyfile(fix / "cross_backend.txt", out / "cross_backend.txt") if (
        fix / "cross_backend.txt"
    ).exists() else (out / "cross_backend.txt").write_text(
        f"liboqs_pke_ref SEED_D={SEED_D}\n", encoding="utf-8"
    )
    print(f"[AK-G] SEED_D={SEED_D} DEVICE_FULL: d+tables; golden ek/dk=liboqs")


if __name__ == "__main__":
    main()
