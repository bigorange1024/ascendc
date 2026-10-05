#!/usr/bin/env python3
"""Emit forward/inverse BAT + NttTilingData (polyCount=16) for KeyGen-44 cube stages."""
from __future__ import annotations
import os, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# 自包含：本目录 gen_pqc_data.py（一次性从 probe-f204-cube-intt-author vendor）
sys.path.insert(0, str(Path(__file__).resolve().parent))
os.environ["PQC_KERNEL"] = "mldsa-poly"
os.environ["PQC_OPERATION"] = "ntt"
os.environ["PQC_BATCH"] = "16"
os.environ["PQC_SEED"] = "1"
os.environ["NTT_DATA_DIR"] = str(ROOT)

import gen_pqc_data as g

# monkeypatch dirs
g.INPUT_DIR = ROOT / "input"
g.OUTPUT_DIR = ROOT / "output"
g.INPUT_DIR.mkdir(parents=True, exist_ok=True)
g.OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
g.write_mldsa_bat_tables()
# tiling for batch 16
N, Q, GEN = 256, 8380417, 1753
batch = 16
q_list = [Q] + [0] * 15
g_list = [GEN] + [0] * 15
tiling = [N, Q, GEN, batch, 16, 16, 1, N, 0, N, N, 1, 0, *q_list, *g_list, 1]
assert len(tiling) == 46
(g.INPUT_DIR / "input_tiling.bin").write_bytes(struct.pack("<46i", *tiling))
# phase placeholders: host will swap forward/inverse into M_phase*.bin
fwd = (g.INPUT_DIR / "M_mldsa_forward.bin").read_bytes()
inv = (g.INPUT_DIR / "M_mldsa_inverse.bin").read_bytes()
(g.INPUT_DIR / "M_phase1.bin").write_bytes(fwd)
(g.INPUT_DIR / "M_phase2.bin").write_bytes(fwd)
(g.INPUT_DIR / "twiddle_phase12.bin").write_bytes(struct.pack("<i", 1))
print(f"gen_cube_luts: fwd={len(fwd)} inv={len(inv)} tiling batch={batch}")
