#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""cube multi-inst Encaps gen_data：N 份 (ek|m)+golden；共享 M4_ntt/M4_intt/gammas/tiling。"""
from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

import numpy as np

_SCRIPT = Path(__file__).resolve().parent
_CASE = _SCRIPT.parent
_REPO = _CASE.parents[5]  # examples/stable/ml-kem/<param>/<route>/<case> → repo

sys.path.insert(0, str(_SCRIPT))

import ntt_kyber  # noqa: E402
import gen_inverse_matrix as inv  # noqa: E402

PARAM = "1024"
K = 4
EK_BYTES = 1568
C_BYTES = 1568
M_BYTES = 32
K_BYTES = 32
MULTI_INST = int(os.environ.get("MULTI_INST", "1"))
BASE_SEED = int(os.environ.get("SEED_D", "20260619"))
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", str(K)))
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


def _one_fixture(seed_d: int, fix: Path) -> tuple[bytes, bytes, bytes, bytes]:
    fix.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            sys.executable,
            str(_REPO / "scripts" / "liboqs_kem_fixture.py"),
            "--param",
            PARAM,
            "--seed-d",
            str(seed_d),
            "--out-dir",
            str(fix),
        ]
    )
    ek = (fix / "ek_kem.bin").read_bytes()
    m = (fix / "m.bin").read_bytes()
    c = (fix / "c.bin").read_bytes()
    kk = (fix / "K.bin").read_bytes()
    if len(ek) != EK_BYTES or len(m) != M_BYTES or len(c) != C_BYTES or len(kk) != K_BYTES:
        raise SystemExit(
            f"bad sizes seed={seed_d} ek={len(ek)} m={len(m)} c={len(c)} K={len(kk)}"
        )
    return ek, m, c, kk


def main() -> int:
    if MULTI_INST < 1 or MULTI_INST > 28:
        raise SystemExit(f"MULTI_INST out of range: {MULTI_INST} (cube ≤28 on Ascend950PR)")
    if bench != K:
        raise SystemExit(f"NTT_BENCH={bench} must equal K={K}")

    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    ek_all = bytearray()
    m_all = bytearray()
    c_all = bytearray()
    k_all = bytearray()
    seeds: list[int] = []
    for i in range(MULTI_INST):
        seed_d = BASE_SEED + i
        seeds.append(seed_d)
        fix = inp / "liboqs_fixture" / f"i{i}"
        ek, m, c, kk = _one_fixture(seed_d, fix)
        ek_all.extend(ek)
        m_all.extend(m)
        c_all.extend(c)
        k_all.extend(kk)

    ntt_kyber.M = ntt_kyber.kyber_ntt_matrix(n=n, q=q)
    m4_ntt = pack_m4_from_dense(ntt_kyber.M)
    m_inv = inv.build_mlkem_inverse_matrix_int32()
    m4_intt = pack_m4_from_dense(m_inv)
    gammas = gen_gammas()
    b_k, b_mu = barrett_params(q)
    r28 = (1 << 28) % int(q)
    tiling = np.array([n, bench, q, b_k, b_mu, r28], dtype=np.int32)

    (inp / "ek_kem.bin").write_bytes(bytes(ek_all))
    (inp / "m.bin").write_bytes(bytes(m_all))
    m4_ntt.tofile(inp / "M4_ntt.bin")
    m4_intt.tofile(inp / "M4_intt.bin")
    gammas.tofile(inp / "gammas.bin")
    tiling.tofile(inp / "tiling.bin")
    (out / "golden_c.bin").write_bytes(bytes(c_all))
    (out / "golden_K.bin").write_bytes(bytes(k_all))
    (out / "meta.txt").write_text(
        f"MULTI_INST={MULTI_INST}\nBASE_SEED={BASE_SEED}\nseeds={seeds}\n"
        f"param={PARAM}\nroute=cube-ntt\n",
        encoding="utf-8",
    )
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_fixture MULTI_INST={MULTI_INST} BASE_SEED={BASE_SEED} "
        f"param={PARAM} cube\n",
        encoding="utf-8",
    )
    print(f"[cube-mi-enc gen] MULTI_INST={MULTI_INST} param={PARAM} seeds={seeds}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
