#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-512 PKE KeyGen（FIPS 203 Alg.13） · cube-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=2 η1=3；调用方 run.sh。
"""
KG16-pke-keygen-1launch · Host 输入 + liboqs golden（Alg.13）

权威：liboqs_kem_ref --param 512 KeyGen(d‖z) → ek_kem[800] / dk_kem[1632]；
      取 ek_pke=ek_kem、dk_pke=dk_kem[:768]（FIPS 203 / playbook）。
设备输入仅：d[32] + M4_ntt + gammas + tiling（禁预喂 ρ/Â/ŝ/ê/t̂；禁 SEED_D uint32 入核）
Host 夹具可离线 SEED_D→d 写 d.bin；Derand 不在算子内。
"""
from __future__ import annotations

import hashlib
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
SE_SHARED = _REPO / "library" / "shared" / "fips203_se_sample"
sys.path.insert(0, str(SE_SHARED))
sys.path.insert(0, str(_SCRIPT))

from golden_se_sampling import derand_bytes_from_seed  # noqa: E402
import ntt_kyber  # noqa: E402

K = 2
SEED_D_DEFAULT = 20260619
EK_LEN = 800
DK_LEN = 768
D_LEN = 32
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "2"))
q = int(os.environ.get("NTT_Q", "3329"))
ZETA = 17

REF_BIN = _REPO / "scripts" / "liboqs_kem_ref"
BUILD_REF = _REPO / "scripts" / "build_liboqs_kem_ref.sh"
MLKEM_PARAM = "512"
DK_KEM_LEN = 1632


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


def main() -> int:
    # Host fixture only：离线 SEED_D→d；算子输入是 d[32]
    seed_d = int(os.environ.get("SEED_D", str(SEED_D_DEFAULT)))
    ref = _require_liboqs_ref()
    d = derand_bytes_from_seed(seed_d, kyber_k=K)
    if len(d) != D_LEN:
        raise SystemExit(f"[FAIL] derand d len={len(d)} expect {D_LEN}")
    hex_d = d.hex()

    inp = _CASE / "input"
    out = _CASE / "output"
    inp.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)

    # KEM KeyGen(d‖z) → 切 PKE 面；z 仅 Host fixture，不进 PKE 算子输入
    z = hashlib.sha3_256(f"exp-mlkem-f203-kem-k2:SEED_Z={seed_d}".encode()).digest()
    dz = d + z
    ek_kem = out / "golden_ek_kem.bin"
    dk_kem = out / "golden_dk_kem.bin"
    subprocess.check_call(
        [str(ref), "--param", MLKEM_PARAM, "keygen", str(ek_kem), str(dk_kem), dz.hex()]
    )
    if ek_kem.stat().st_size != EK_LEN or dk_kem.stat().st_size != DK_KEM_LEN:
        raise SystemExit(
            f"[FAIL] liboqs keygen size ek={ek_kem.stat().st_size} dk={dk_kem.stat().st_size}"
        )
    ek_path = out / "golden_ek_pke.bin"
    dk_path = out / "golden_dk_pke.bin"
    ek_path.write_bytes(ek_kem.read_bytes())
    dk_path.write_bytes(dk_kem.read_bytes()[:DK_LEN])

    # cube-ntt M4（正向）+ gammas + tiling（与 EN16 同形）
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
    # 清理旧 SEED_D 夹具，避免误用
    old_seed = inp / "seed_d.bin"
    if old_seed.exists():
        old_seed.unlink()
    m4.tofile(inp / "M4_ntt.bin")
    gammas.tofile(inp / "gammas.bin")
    tiling.tofile(inp / "tiling.bin")

    # 禁止写入设备输入中间态（ρ/Â/ŝ/ê）；仅 golden 留 output/
    (out / "cross_backend.txt").write_text(
        f"liboqs_kem_ref --param {MLKEM_PARAM}:{ref}\nSEED_D={seed_d} (host-fixture-only)\n"
        f"hex_d={hex_d}\nhost_launch=1\nalg=13\nin=d[32]+LUT\nout=ek_pke|dk_pke\n",
        encoding="utf-8",
    )
    print(
        f"[gen_data] Alg.13 d[32] (fixture SEED_D={seed_d}) oracle=liboqs_kem_ref --param {MLKEM_PARAM} "
        f"ek={EK_LEN} dk={DK_LEN} NTT_BENCH={bench} (no mid-state / no device derand)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
