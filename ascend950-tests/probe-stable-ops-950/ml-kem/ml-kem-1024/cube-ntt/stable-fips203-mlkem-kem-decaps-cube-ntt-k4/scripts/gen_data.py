#!/usr/bin/env python3
# coding=utf-8
"""cube multi-inst Decaps gen_data：N 份 (dk|c) + 共享 LUT；每实例 golden_K≡liboqs。"""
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
sys.path.insert(0, str(_REPO / "library" / "shared" / "f203_kem_ref"))
sys.path.insert(0, str(_REPO / "scripts"))

import ntt_kyber  # noqa: E402
import gen_inverse_matrix as inv  # noqa: E402

K = 4
PARAM = "1024"
DK = 3168
C = 1568
K_BYTES = 32
MULTI_INST = int(os.environ.get("MULTI_INST", "1"))
BASE_SEED = int(os.environ.get("SEED_D", "20260619"))
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "4"))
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


def _one_fixture(seed_d: int, fix: Path) -> tuple[bytes, bytes, bytes]:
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
    dk = (fix / "dk_kem.bin").read_bytes()
    c = (fix / "c.bin").read_bytes()
    k = (fix / "K_decaps.bin").read_bytes()
    k_enc = (fix / "K.bin").read_bytes()
    if k != k_enc:
        raise SystemExit(f"[AD-P] fixture K_decaps != K seed={seed_d}")
    if len(dk) != DK or len(c) != C or len(k) != K_BYTES:
        raise SystemExit(
            f"bad sizes seed={seed_d} dk={len(dk)} c={len(c)} K={len(k)} "
            f"want dk={DK} c={C} K={K_BYTES}"
        )
    return dk, c, k


def main() -> int:
    if MULTI_INST < 1 or MULTI_INST > 28:
        raise SystemExit(f"MULTI_INST out of range: {MULTI_INST} (cube ≤28 on Ascend950PR)")
    if bench != K:
        raise SystemExit(f"NTT_BENCH must be {K}, got {bench}")

    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    # Shared LUT（Encrypt + Decrypt）
    b_k, b_mu = barrett_params(q)
    r28 = (1 << 28) % int(q)
    np.array([n, bench, q, b_k, b_mu, r28], dtype=np.int32).tofile(inp / "tiling.bin")
    ntt_kyber.M = ntt_kyber.kyber_ntt_matrix(n=n, q=q)
    pack_m4_from_dense(ntt_kyber.M).tofile(inp / "M4_ntt.bin")
    pack_m4_from_dense(inv.build_mlkem_inverse_matrix_int32()).tofile(inp / "M4_intt.bin")
    gen_gammas().tofile(inp / "gammas.bin")
    zetas = [pow(ZETA, bitrev7(i), q) for i in range(n // 2)]
    np.asarray(zetas, dtype=np.int32).tofile(inp / "dec_zetas.bin")
    gen_gammas().tofile(inp / "dec_gammas.bin")
    rng = np.random.default_rng(BASE_SEED + 17)
    rng.integers(-8, 9, size=(16, 32), dtype=np.int8).tofile(inp / "dec_mat_a.bin")
    rng.integers(-8, 9, size=(32, 32), dtype=np.int8).tofile(inp / "dec_mat_b.bin")

    dk_all = bytearray()
    c_all = bytearray()
    k_all = bytearray()
    seeds: list[int] = []
    for i in range(MULTI_INST):
        seed_d = BASE_SEED + i
        seeds.append(seed_d)
        fix = inp / "liboqs_fixture" / f"i{i}"
        dk, c, k = _one_fixture(seed_d, fix)
        dk_all.extend(dk)
        c_all.extend(c)
        k_all.extend(k)

    (inp / "dk_kem.bin").write_bytes(bytes(dk_all))
    (inp / "c.bin").write_bytes(bytes(c_all))
    (out / "golden_K.bin").write_bytes(bytes(k_all))
    (out / "meta.txt").write_text(
        f"MULTI_INST={MULTI_INST}\nBASE_SEED={BASE_SEED}\nseeds={seeds}\nPARAM={PARAM}\n",
        encoding="utf-8",
    )
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref Decaps MULTI_INST={MULTI_INST} PARAM={PARAM} BASE_SEED={BASE_SEED}\n",
        encoding="utf-8",
    )
    print(
        f"[cube-mi-dec] MULTI_INST={MULTI_INST} PARAM={PARAM} seeds={seeds} "
        f"packed dk={DK}*N c={C}*N"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
