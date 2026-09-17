#!/usr/bin/env python3
# coding=utf-8
"""AD-D gen_data（ML-KEM-768）：核输入仅 dk_pke|c + NTT 表；权威 golden=m≡liboqs Encaps m。

夹具：liboqs_kem_fixture --param 768；dk_pke=dk_kem[:1152]；c/m 来自 fixture。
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
DK_PKE_BYTES = 1152
CT_BYTES = 1088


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
            "768",
            "--seed-d",
            str(SEED_D),
            "--out-dir",
            str(fix),
        ]
    )
    dk = (fix / "dk_kem.bin").read_bytes()[:DK_PKE_BYTES]
    c = (fix / "c.bin").read_bytes()
    m = (fix / "m.bin").read_bytes()
    if len(dk) != DK_PKE_BYTES or len(c) != CT_BYTES:
        raise SystemExit(f"[AD-D] bad sizes dk={len(dk)} c={len(c)}")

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

    (inp / "dk_pke.bin").write_bytes(dk)
    (inp / "c.bin").write_bytes(c)
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    Path(out / "golden_m.bin").write_bytes(m)
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref --param 768 SEED_D={SEED_D}\n", encoding="utf-8"
    )
    print(f"[AD-D] SEED_D={SEED_D} DEVICE_FULL: dk|c+tables; golden_m=liboqs-768")


if __name__ == "__main__":
    main()
