#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""cube multi-inst gen_data：N 份 dz + 共享 LUT；每实例 golden≡liboqs。"""
from __future__ import annotations

import hashlib
import os
import subprocess
import sys
from pathlib import Path

import numpy as np

_SCRIPT = Path(__file__).resolve().parent
_CASE = _SCRIPT.parent
_REPO = _CASE.parents[5]  # examples/stable/ml-kem/<param>/<route>/<case> → repo

SE_SHARED = _REPO / "library" / "shared" / "fips203_se_sample"
sys.path.insert(0, str(SE_SHARED))
sys.path.insert(0, str(_SCRIPT))

from golden_se_sampling import derand_bytes_from_seed  # noqa: E402
import ntt_kyber  # noqa: E402

K = 3
SEED_D_DEFAULT = 20260619
EK_LEN = 1184
DK_KEM_LEN = 2400
DZ_LEN = 64
MULTI_INST = int(os.environ.get("MULTI_INST", "1"))
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "3"))
q = int(os.environ.get("NTT_Q", "3329"))
ZETA = 17

REF_BIN = _REPO / "scripts" / "liboqs_kem_ref"
BUILD_REF = _REPO / "scripts" / "build_liboqs_kem_ref.sh"


def derand_z_from_seed(seed_d: int) -> bytes:
    msg = f"exp-mlkem-f203-kem-k3:SEED_Z={seed_d}".encode()
    return hashlib.sha3_256(msg).digest()


def _require_liboqs_ref() -> Path:
    if REF_BIN.is_file() and os.access(REF_BIN, os.X_OK):
        return REF_BIN
    if BUILD_REF.is_file():
        subprocess.check_call(["bash", str(BUILD_REF)])
        if REF_BIN.is_file() and os.access(REF_BIN, os.X_OK):
            return REF_BIN
    raise SystemExit("[BLOCKED] liboqs_kem_ref missing")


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
    if MULTI_INST < 1 or MULTI_INST > 28:
        raise SystemExit(f"MULTI_INST out of range: {MULTI_INST} (cube ≤28 on Ascend950PR)")
    base = int(os.environ.get("SEED_D", str(SEED_D_DEFAULT)))
    ref = _require_liboqs_ref()

    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    dz_all = bytearray()
    ek_all = bytearray()
    dk_all = bytearray()
    seeds: list[int] = []
    for i in range(MULTI_INST):
        seed_d = base + i
        seeds.append(seed_d)
        d = derand_bytes_from_seed(seed_d, kyber_k=K)
        z = derand_z_from_seed(seed_d)
        dz = d + z
        if len(dz) != DZ_LEN:
            raise SystemExit(f"dz len={len(dz)}")
        ek_path = out / f"_tmp_ek_{i}.bin"
        dk_path = out / f"_tmp_dk_{i}.bin"
        subprocess.check_call([str(ref), "--param", "768", "keygen", str(ek_path), str(dk_path), dz.hex()])
        ek = ek_path.read_bytes()
        dk = dk_path.read_bytes()
        ek_path.unlink()
        dk_path.unlink()
        if len(ek) != EK_LEN or len(dk) != DK_KEM_LEN:
            raise SystemExit(f"liboqs size ek={len(ek)} dk={len(dk)}")
        dz_all.extend(dz)
        ek_all.extend(ek)
        dk_all.extend(dk)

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

    (inp / "dz.bin").write_bytes(bytes(dz_all))
    m4.tofile(inp / "M4_ntt.bin")
    gammas.tofile(inp / "gammas.bin")
    tiling.tofile(inp / "tiling.bin")
    (out / "golden_ek_kem.bin").write_bytes(bytes(ek_all))
    (out / "golden_dk_kem.bin").write_bytes(bytes(dk_all))
    (out / "meta.txt").write_text(
        f"MULTI_INST={MULTI_INST}\nBASE_SEED={base}\nseeds={seeds}\nroute=cube-ntt\n",
        encoding="utf-8",
    )
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref MULTI_INST={MULTI_INST} BASE_SEED={base} cube\n", encoding="utf-8"
    )
    print(f"[cube-mi gen] MULTI_INST={MULTI_INST} seeds={seeds}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
