#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 KEM KeyGen（FIPS 203 Alg.16） · cube-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=3 η1=2；调用方 run.sh。
"""
KK07-kem-keygen-1launch · Host 输入 + liboqs KEM golden（Alg.16 KeyGen_internal）

权威：liboqs_kem_fixture --param 768 → ek_kem[1184] / dk_kem[2400]
设备输入仅：dz[64]=d‖z + M4_ntt + gammas + tiling（bench=3）
禁预喂 ρ/Â/ŝ/ê/t̂；禁 SEED_D uint32 入核；禁设备 DerandZ
"""
from __future__ import annotations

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
sys.path.insert(0, str(_SCRIPT))

import ntt_kyber  # noqa: E402

K = 3
os.environ.setdefault("MLKEM_PARAM", "768")
SEED_D_DEFAULT = 20260619
EK_LEN = 1184
DK_KEM_LEN = 2400
DZ_LEN = 64
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "3"))
q = int(os.environ.get("NTT_Q", "3329"))
ZETA = 17

REF_BIN = _REPO / "scripts" / "liboqs_kem_ref"
BUILD_REF = _REPO / "scripts" / "build_liboqs_kem_ref.sh"


def _require_liboqs_ref() -> Path:
    """确保 liboqs_kem_ref 可执行；缺失则尝试 build 脚本。"""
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


def main() -> int:
    if bench != K:
        raise SystemExit(f"[FAIL] NTT_BENCH must be {K}, got {bench}")

    seed_d = int(os.environ.get("SEED_D", str(SEED_D_DEFAULT)))
    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    # roundtrip：KEM_KG_EXT_SEED=1 + input/kem_seed.bin（64B=d‖z）
    if os.environ.get("KEM_KG_EXT_SEED", "0") == "1":
        seed_p = inp / "kem_seed.bin"
        if not seed_p.is_file():
            raise SystemExit("[BLOCKED] KEM_KG_EXT_SEED=1 需要 input/kem_seed.bin（64B=d‖z）")
        dz = seed_p.read_bytes()
        if len(dz) != DZ_LEN:
            raise SystemExit(f"[BLOCKED] kem_seed.bin len={len(dz)} want {DZ_LEN}")
        ref = _REPO / "scripts" / "liboqs_kem_ref"
        if not (ref.is_file() and os.access(ref, os.X_OK)):
            raise SystemExit(f"[BLOCKED] missing {ref}")
        ek_path = out / "golden_ek_kem.bin"
        dk_path = out / "golden_dk_kem.bin"
        subprocess.check_call(
            [str(ref), "--param", "768", "keygen", str(ek_path), str(dk_path), dz.hex()]
        )
        ek = ek_path.read_bytes()
        dk = dk_path.read_bytes()
        dz_how = "kem_seed.bin(ext)"
    else:
        # —— 步骤1：liboqs 夹具目录——
        fix = inp / "liboqs_fixture"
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
        dz = (fix / "kem_seed.bin").read_bytes()
        ek = (fix / "ek_kem.bin").read_bytes()
        dk = (fix / "dk_kem.bin").read_bytes()
        (out / "golden_ek_kem.bin").write_bytes(ek)
        (out / "golden_dk_kem.bin").write_bytes(dk)
        dz_how = f"SEED_D={seed_d}"

    if len(dz) != DZ_LEN or len(ek) != EK_LEN or len(dk) != DK_KEM_LEN:
        raise SystemExit(
            f"[FAIL] sizes dz={len(dz)} ek={len(ek)} dk={len(dk)} "
            f"want dz={DZ_LEN} ek={EK_LEN} dk={DK_KEM_LEN}"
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
        f"liboqs_kem --param 768\nhow={dz_how}\n"
        f"alg=16\nin=dz[64]=d|z+LUT\nout=ek_kem|dk_kem\n"
        f"kem_seed_len={len(dz)}\nhost_launch=1\nNTT_BENCH={bench}\n",
        encoding="utf-8",
    )
    print(
        f"[gen_data] Alg.16 dz[64] ({dz_how}) oracle=liboqs "
        f"ek={EK_LEN} dk_kem={DK_KEM_LEN} NTT_BENCH={bench} (z from input; no device derand)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
