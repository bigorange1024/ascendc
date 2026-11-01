#!/usr/bin/env python3
# coding=utf-8
"""多实例 gen_data：N 份独立 (dk|c) + 共享 NTT 表；A_SHARD 时 SLOTS=1。"""
from __future__ import annotations

import os
import re
import subprocess
import sys
from pathlib import Path

import numpy as np

CASE = Path(__file__).resolve().parents[1]
REPO = CASE.parents[5]
MULTI_INST = int(os.environ.get("MULTI_INST", "1"))
_A_SHARD = os.environ.get("KEM_DECAPS_A_SHARD", "") in ("1", "true", "ON", "on")
SLOTS = 1 if _A_SHARD else MULTI_INST
BASE_SEED = int(os.environ.get("SEED_D", "20260619"))
DK = 3168
C = 1568
K = 32
PARAM = "1024"


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def _one_fixture(seed_d: int, fix: Path) -> tuple[bytes, bytes, bytes]:
    fix.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            sys.executable,
            str(REPO / "scripts" / "liboqs_kem_fixture.py"),
            "--param",
            PARAM,
            "--seed-d",
            str(seed_d),
            "--out-dir",
            str(fix),
        ]
    )
    dk = (fix / "dk_kem.bin").read_bytes()
    c = (fix / "c.bin").read_bytes()
    k = (fix / "K_decaps.bin").read_bytes()
    k_enc = (fix / "K.bin").read_bytes()
    if k != k_enc:
        raise SystemExit(f"[AD-P] fixture K_decaps != K seed={seed_d}")
    if len(dk) != DK or len(c) != C or len(k) != K:
        raise SystemExit(
            f"bad sizes seed={seed_d} dk={len(dk)} c={len(c)} K={len(k)} "
            f"want dk={DK} c={C} K={K}"
        )
    return dk, c, k


def main() -> None:
    if MULTI_INST < 1 or MULTI_INST > 64:
        raise SystemExit(f"MULTI_INST out of range: {MULTI_INST}")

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

    dk_all = bytearray()
    c_all = bytearray()
    k_all = bytearray()
    seeds: list[int] = []
    for i in range(SLOTS):
        seed_d = BASE_SEED + i
        seeds.append(seed_d)
        fix = inp / "liboqs_fixture" / f"i{i}"
        dk, c, k = _one_fixture(seed_d, fix)
        dk_all.extend(dk)
        c_all.extend(c)
        k_all.extend(k)

    (inp / "dk_kem.bin").write_bytes(bytes(dk_all))
    (inp / "c.bin").write_bytes(bytes(c_all))
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    (out / "golden_K.bin").write_bytes(bytes(k_all))
    (out / "meta.txt").write_text(
        f"MULTI_INST={MULTI_INST}\nSLOTS={SLOTS}\nA_SHARD={int(_A_SHARD)}\nBASE_SEED={BASE_SEED}\nseeds={seeds}\nPARAM={PARAM}\n",
        encoding="utf-8",
    )
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref Decaps MULTI_INST={MULTI_INST} A_SHARD={int(_A_SHARD)} PARAM={PARAM} BASE_SEED={BASE_SEED}\n",
        encoding="utf-8",
    )
    print(
        f"[multi-inst] slots={SLOTS} MULTI_INST={MULTI_INST} A_SHARD={int(_A_SHARD)} PARAM={PARAM} seeds={seeds} packed dk|c+tables"
    )


if __name__ == "__main__":
    main()
