#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-512 KEM KeyGen（FIPS 203 Alg.16） · cube-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=2 η1=3；调用方 run.sh。
"""
KK07-kem-keygen-1launch · Host 输入 + liboqs KEM golden（Alg.16 KeyGen_internal）

权威：liboqs_kem_ref KeyGen(d‖z) → ek_kem[800] / dk_kem[1632]
设备输入仅：dz[64]=d‖z + M4_ntt + gammas + tiling
禁预喂 ρ/Â/ŝ/ê/t̂；禁 SEED_D uint32 入核；禁设备 DerandZ
Host 夹具可离线 SEED_D→d/z 写 dz.bin。
"""
from __future__ import annotations

import hashlib
import os
import subprocess
import sys
from pathlib import Path

def _repo_root(start: Path) -> Path:
    """自本脚本向上定位仓库根（须含 AGENTS.md 与 scripts/）。"""
    p = start.resolve()
    for d in [p, *p.parents]:
        if (d / "AGENTS.md").is_file() and (d / "scripts").is_dir():
            return d
    raise RuntimeError(f"cannot locate repo root from {start}")


import numpy as np

_SCRIPT = Path(__file__).resolve().parent
_CASE = _SCRIPT.parent
_REPO = _repo_root(_CASE)
SE_SHARED = _REPO / "library" / "shared" / "fips203_se_sample"
sys.path.insert(0, str(SE_SHARED))
sys.path.insert(0, str(_SCRIPT))

from golden_se_sampling import derand_bytes_from_seed  # noqa: E402
import ntt_kyber  # noqa: E402

K = 2
SEED_D_DEFAULT = 20260619
EK_LEN = 800
DK_KEM_LEN = 1632
DZ_LEN = 64
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "2"))
q = int(os.environ.get("NTT_Q", "3329"))
ZETA = 17

REF_BIN = _REPO / "scripts" / "liboqs_kem_ref"
BUILD_REF = _REPO / "scripts" / "build_liboqs_kem_ref.sh"


def derand_z_from_seed(seed_d: int) -> bytes:
    """Host fixture only：对齐 liboqs_kem_fixture k=2；不进算子。"""
    msg = f"exp-mlkem-f203-kem-k2:SEED_Z={seed_d}".encode()
    return hashlib.sha3_256(msg).digest()


def _require_liboqs_ref() -> Path:
    if REF_BIN.is_file() and os.access(REF_BIN, os.X_OK):
        return REF_BIN
    if BUILD_REF.is_file():
        print(f"[gen_data] building {REF_BIN.name} via {BUILD_REF.name} …")
        subprocess.check_call(["bash", str(BUILD_REF)])
        if REF_BIN.is_file() and os.access(REF_BIN, os.X_OK):
            return REF_BIN
    raise SystemExit(
        "[BLOCKED] liboqs_kem_ref missing; "
        "install thirdparty/liboqs then bash scripts/build_liboqs_kem_ref.sh"
    )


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


def _resolve_dz() -> tuple[bytes, str]:
    """解析 Alg.16 输入 dz=d‖z。

    背景：stable_kem_liboqs_roundtrip 以 KEM_KG_EXT_SEED=1 + input/kem_seed.bin 喂同字节；
    默认路径仍用 SEED_D 域分离派生（单算子自洽门禁）。
    """
    if os.environ.get("KEM_KG_EXT_SEED", "0") == "1":
        p = _CASE / "input" / "kem_seed.bin"
        if not p.is_file():
            raise SystemExit("[BLOCKED] KEM_KG_EXT_SEED=1 需要 input/kem_seed.bin（64B=d‖z）")
        dz = p.read_bytes()
        if len(dz) != DZ_LEN:
            raise SystemExit(f"[BLOCKED] kem_seed.bin len={len(dz)} want {DZ_LEN}")
        return dz, "kem_seed.bin(ext)"
    seed_d = int(os.environ.get("SEED_D", str(SEED_D_DEFAULT)))
    d = derand_bytes_from_seed(seed_d, kyber_k=K)
    z = derand_z_from_seed(seed_d)
    return d + z, f"SEED_D={seed_d}"


def main() -> int:
    seed_d = int(os.environ.get("SEED_D", str(SEED_D_DEFAULT)))
    ref = _require_liboqs_ref()
    dz, dz_how = _resolve_dz()
    if len(dz) != DZ_LEN:
        raise SystemExit(f"[FAIL] dz len={len(dz)}")
    hex_seed = dz.hex()

    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    ek_path = out / "golden_ek_kem.bin"
    dk_path = out / "golden_dk_kem.bin"
    subprocess.check_call([str(ref), "--param", "512", "keygen", str(ek_path), str(dk_path), hex_seed])
    if ek_path.stat().st_size != EK_LEN or dk_path.stat().st_size != DK_KEM_LEN:
        raise SystemExit(
            f"[FAIL] liboqs keygen size ek={ek_path.stat().st_size} dk={dk_path.stat().st_size}"
        )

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

    (inp / "dz.bin").write_bytes(dz)
    (inp / "kem_seed.bin").write_bytes(dz)
    old_seed = inp / "seed_d.bin"
    if old_seed.exists():
        old_seed.unlink()
    m4.tofile(inp / "M4_ntt.bin")
    gammas.tofile(inp / "gammas.bin")
    tiling.tofile(inp / "tiling.bin")

    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref:{ref}\nhow={dz_how}\n"
        f"alg=16\nin=dz[64]=d|z+LUT\nout=ek_kem|dk_kem\n"
        f"kem_seed_len={len(dz)}\nhost_launch=1\n",
        encoding="utf-8",
    )
    print(
        f"[gen_data] Alg.16 dz[64] ({dz_how}) oracle=liboqs_kem_ref --param 512 "
        f"ek={EK_LEN} dk_kem={DK_KEM_LEN} NTT_BENCH={bench} (z from input; no device derand)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
