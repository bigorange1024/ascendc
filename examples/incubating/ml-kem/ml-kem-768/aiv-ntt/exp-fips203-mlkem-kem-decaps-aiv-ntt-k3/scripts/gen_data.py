#!/usr/bin/env python3
# coding=utf-8
"""AD-P gen_data：核输入仅 dk_kem|c + NTT 表；权威 golden=K≡liboqs Decaps。

roundtrip：DK_KEM_SRC + C_SRC[+K_ENC_SRC]；拒绝路径 KEM_DECAPS_REJECT=1。
默认：SEED_D fixture（--param 768）。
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
PARAM = "768"
DK_LEN = 2400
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


def main() -> None:
    inp = CASE / "input"
    out = CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)
    reject = os.environ.get("KEM_DECAPS_REJECT", "0") == "1"

    if os.environ.get("DK_KEM_SRC") and os.environ.get("C_SRC"):
        dk = Path(os.environ["DK_KEM_SRC"]).read_bytes()
        c = Path(os.environ["C_SRC"]).read_bytes()
        if len(dk) != DK_LEN or len(c) != C_LEN:
            raise SystemExit(f"[BLOCKED] dk/c size dk={len(dk)} c={len(c)}")
        k_path = out / "golden_K.bin"
        if (not reject) and os.environ.get("K_ENC_SRC"):
            k = Path(os.environ["K_ENC_SRC"]).read_bytes()
            k_path.write_bytes(k)
            how = "DK+C+K_ENC_SRC"
        else:
            if not REF_BIN.is_file():
                raise SystemExit(f"[BLOCKED] missing {REF_BIN}")
            dk_tmp = out / "_rt_dk_kem.bin"
            c_tmp = out / "_rt_c.bin"
            dk_tmp.write_bytes(dk)
            c_tmp.write_bytes(c)
            subprocess.check_call(
                [str(REF_BIN), "--param", PARAM, "decaps", str(dk_tmp), str(c_tmp), str(k_path)]
            )
            k = k_path.read_bytes()
            how = "DK+C+liboqs_decaps" + ("/reject" if reject else "")
    else:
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
        (out / "golden_K.bin").write_bytes(k)
        how = f"SEED_D={SEED_D}" + ("/reject" if reject else "")

    tables = CASE / "generated" / "tables.hpp"
    roots = _load_array(tables, "kKemRoots", np.int32)
    inv_roots = _load_array(tables, "kKemInvRoots", np.int32)
    indices = _load_array(tables, "kKemPermutations", np.uint32)
    inv_indices = _load_array(tables, "kKemInvPermutations", np.uint32)
    gammas = _load_array(tables, "kGammas", np.int32)

    (inp / "dk_kem.bin").write_bytes(dk)
    (inp / "c.bin").write_bytes(c)
    roots.tofile(inp / "roots.bin")
    indices.tofile(inp / "indices.bin")
    inv_roots.tofile(inp / "inv_roots.bin")
    inv_indices.tofile(inp / "inv_indices.bin")
    gammas.tofile(inp / "gammas.bin")
    (out / "cross_backend.txt").write_text(f"liboqs_kem_ref how={how}\n", encoding="utf-8")
    print(f"[AD-P] {how} DEVICE_FULL: dk_kem|c+tables; golden_K=liboqs")


if __name__ == "__main__":
    main()
