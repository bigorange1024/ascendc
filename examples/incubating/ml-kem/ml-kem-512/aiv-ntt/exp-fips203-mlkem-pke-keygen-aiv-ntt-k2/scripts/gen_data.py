#!/usr/bin/env python3
# coding=utf-8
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


def _load_array(path: Path, name: str, dtype) -> np.ndarray:
    text = path.read_text()
    m = re.search(rf"{name}\[\d+\] = \{{([^}}]+)\}}", text, re.S)
    if not m:
        raise RuntimeError(f"cannot find {name}")
    vals = [int(v.strip()) for v in m.group(1).split(",") if v.strip()]
    return np.asarray(vals, dtype=dtype)


def main() -> None:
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
