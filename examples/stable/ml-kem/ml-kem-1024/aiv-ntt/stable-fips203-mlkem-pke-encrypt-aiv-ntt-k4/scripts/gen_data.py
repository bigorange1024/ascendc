#!/usr/bin/env python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/aiv-ntt/…/scripts/gen_data.py
# 角色：ML-KEM-1024 pke-encrypt · 路线 aiv-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# coding=utf-8
"""AE-E gen_data：核输入仅 ek_pke|m|r + NTT 表；权威 golden=c≡liboqs。

FIPS 203 Alg.14：随机性文件名为 r.bin（禁生产路径 coins.bin）。
设备完成 CBD/SampleNTT/ByteDecode/Encrypt；Host 不写 ahat/that/y/e 作核输入。
假绿防护：golden 来自 liboqs_pke_ref，与设备核不同源。
"""
from __future__ import annotations

import os
import re
import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """Walk up to ascendc repo root (AGENTS.md + scripts/)."""
    p = start.resolve()
    for d in [p, *p.parents]:
        if (d / "AGENTS.md").is_file() and (d / "scripts").is_dir():
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")


import numpy as np

CASE = Path(__file__).resolve().parents[1]
REPO = _repo_root(CASE)
SEED_D = int(os.environ.get("SEED_D", "20260619"))

sys.path.insert(0, str(REPO / "scripts"))
from liboqs_pke_fixture import generate_fixture  # noqa: E402



def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def main() -> None:
    fix = CASE / "input" / "liboqs_fixture"
    generate_fixture(fix, SEED_D)
    ek = (fix / "ek_pke.bin").read_bytes()
    m = (fix / "m.bin").read_bytes()
    r = (fix / "r.bin").read_bytes()
    c_liboqs = (fix / "c.bin").read_bytes()
    # 权威 golden=liboqs；本目录自包含，不引用 examples/stable host_golden

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_array(tables, "kKemRoots", np.int32)
    inv_roots = _load_array(tables, "kKemInvRoots", np.int32)
    indices = _load_array(tables, "kKemPermutations", np.uint32)
    inv_indices = _load_array(tables, "kKemInvPermutations", np.uint32)
    gammas = _load_array(tables, "kGammas", np.int32)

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
    # 生产路径禁 coins.bin：若旧产物残留则删掉
    coins_legacy = inp / "coins.bin"
    if coins_legacy.is_file():
        coins_legacy.unlink()
    Path(out / "golden_c.bin").write_bytes(c_liboqs)
    print(f"[AE-E] SEED_D={SEED_D} DEVICE_FULL: ek_pke|m|r+tables; golden_c=liboqs")


if __name__ == "__main__":
    main()
