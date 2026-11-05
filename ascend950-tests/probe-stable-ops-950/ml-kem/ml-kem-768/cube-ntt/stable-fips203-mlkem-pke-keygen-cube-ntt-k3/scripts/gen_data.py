#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 PKE KeyGen（FIPS 203 Alg.13） · cube-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=3 η1=2；调用方 run.sh。
"""
KG16-pke-keygen-1launch · Host 输入 + liboqs KEM golden（Alg.13 PKE slice）

权威：liboqs_kem_fixture --param 768 → ek_pke[1184]=ek_kem / dk_pke[1152]=dk_kem[:1152]
设备输入仅：d[32] + M4_ntt + gammas + tiling（禁预喂 ρ/Â/ŝ/ê/t̂；禁 SEED_D uint32 入核）
"""
from __future__ import annotations

import os
import subprocess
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

_SCRIPT = Path(__file__).resolve().parent
_CASE = _SCRIPT.parent
_REPO = _repo_root(_CASE)
sys.path.insert(0, str(_SCRIPT))

import ntt_kyber  # noqa: E402

K = 3
SEED_D_DEFAULT = 20260619
EK_LEN = 1184
DK_LEN = 1152
D_LEN = 32
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "3"))
q = int(os.environ.get("NTT_Q", "3329"))
ZETA = 17


def barrett_params(modulus: int):
    b_k = 0
    temp_q = int(modulus)
    while temp_q > 0:
        temp_q >>= 1
        b_k += 1
    b_mu = (1 << (2 * b_k)) // int(modulus)
    return b_k, b_mu


def pack_m4_from_dense(m: np.ndarray) -> np.ndarray:
    m = m.astype(np.int32)
    m0 = ((m >> 0) & 0x7F).astype(np.int8).reshape(-1)
    m1 = ((m >> 7) & 0x7F).astype(np.int8).reshape(-1)
    m2 = ((m >> 14) & 0x7F).astype(np.int8).reshape(-1)
    m3 = ((m >> 21) & 0x7F).astype(np.int8).reshape(-1)
    return np.concatenate((m0, m1, m2, m3), dtype=np.int8)


def bitrev7(i: int) -> int:
    r = 0
    for b in range(7):
        r = (r << 1) | ((i >> b) & 1)
    return r


def gen_gammas() -> np.ndarray:
    out = np.zeros(n // 2, dtype=np.int32)
    for i in range(n // 2):
        out[i] = pow(ZETA, 2 * bitrev7(i) + 1, q)
    return out


def main() -> int:
    if bench != K:
        raise SystemExit(f"[FAIL] NTT_BENCH must be {K}, got {bench}")

    seed_d = int(os.environ.get("SEED_D", str(SEED_D_DEFAULT)))
    # —— 步骤1：liboqs 夹具目录——
    fix = _CASE / "input" / "liboqs_fixture"
    fix.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            sys.executable,
            str(_REPO / "scripts" / "liboqs_kem_fixture.py"),
            "--param",
            "768",
            "--seed-d",
            str(seed_d),
            "--out-dir",
            str(fix),
        ]
    )
    d = (fix / "d.bin").read_bytes()
    ek = (fix / "ek_kem.bin").read_bytes()
    dk = (fix / "dk_kem.bin").read_bytes()[:DK_LEN]
    if len(d) != D_LEN or len(ek) != EK_LEN or len(dk) != DK_LEN:
        raise SystemExit(
            f"[FAIL] fixture sizes d={len(d)} ek={len(ek)} dk={len(dk)} "
            f"want d={D_LEN} ek={EK_LEN} dk={DK_LEN}"
        )

    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    (out / "golden_ek_pke.bin").write_bytes(ek)
    (out / "golden_dk_pke.bin").write_bytes(dk)

    ntt_kyber.M = ntt_kyber.kyber_ntt_matrix(n=n, q=q)
    m4 = pack_m4_from_dense(ntt_kyber.M)
    gammas = gen_gammas()
    b_k, b_mu = barrett_params(q)
    tiling = np.zeros(6, dtype=np.int32)
    tiling[0] = n
    tiling[1] = bench
    tiling[2] = q
    tiling[3] = b_k
    tiling[4] = b_mu
    tiling[5] = 0

    (inp / "d.bin").write_bytes(d)
    old_seed = inp / "seed_d.bin"
    if old_seed.exists():
        old_seed.unlink()
    m4.tofile(inp / "M4_ntt.bin")
    gammas.tofile(inp / "gammas.bin")
    tiling.tofile(inp / "tiling.bin")

    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_fixture --param 768\nSEED_D={seed_d} (host-fixture-only)\n"
        f"hex_d={d.hex()}\nhost_launch=1\nalg=13\nin=d[32]+LUT\nout=ek_pke|dk_pke\n",
        encoding="utf-8",
    )
    print(
        f"[gen_data] Alg.13 d[32] (fixture SEED_D={seed_d}) oracle=liboqs_kem_fixture "
        f"ek={EK_LEN} dk={DK_LEN} NTT_BENCH={bench} (no mid-state / no device derand)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
