#!/usr/bin/env python3
# 【stable 交付副本 · 2026-09-17】
# 路径：examples/stable/ml-kem/ml-kem-1024/cube-ntt/…/scripts/gen_data.py
# 角色：ML-KEM-1024 pke-keygen · 路线 cube-ntt；自 incubating 同名算子复制晋级。
# 自包含：编译/运行仅依赖本目录 + library/shared + 仓库 scripts/ CANN 壳；
# 禁止再引用 incubating / graph-tests / thirdparty / 其它 exp。
# 注释约定：下文函数头与体内分段须保持可读的中文说明（I/O、形状、同步点）。
# 【注释补强 · 2026-09-17】
# 本文件：PKE KeyGen（FIPS 203 Alg.13） · 路线 cube-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 调用方：run.sh（编译/执行前）；失败须非 0 退出。
# -*- coding: utf-8 -*-
"""
KG16-pke-keygen-1launch · Host 输入 + liboqs golden（Alg.13）

权威：liboqs_pke_ref KeyGen(d) → ek_pke[1568] / dk_pke[1536]
设备输入仅：d[32] + M4_ntt + gammas + tiling（禁预喂 ρ/Â/ŝ/ê/t̂；禁 SEED_D uint32 入核）
Host 夹具可离线 SEED_D→d 写 d.bin；Derand 不在算子内。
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
SE_SHARED = _REPO / "library" / "shared" / "fips203_se_sample"
sys.path.insert(0, str(SE_SHARED))
sys.path.insert(0, str(_SCRIPT))

from golden_se_sampling import derand_bytes_from_seed  # noqa: E402
import ntt_kyber  # noqa: E402

K = 4
SEED_D_DEFAULT = 20260619
EK_LEN = 1568
DK_LEN = 1536
D_LEN = 32
n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "4"))
q = int(os.environ.get("NTT_Q", "3329"))
ZETA = 17

REF_BIN = _REPO / "scripts" / "liboqs_pke_ref"
BUILD_REF = _REPO / "scripts" / "build_liboqs_pke_ref_mlkem1024.sh"


def _require_liboqs_ref() -> Path:
    """确保 liboqs_pke_ref 可执行；缺失则尝试 build 脚本。"""
    if REF_BIN.is_file() and os.access(REF_BIN, os.X_OK):
        return REF_BIN
    if BUILD_REF.is_file():
        print(f"[gen_data] building {REF_BIN.name} via {BUILD_REF.name} …")
        subprocess.check_call(["bash", str(BUILD_REF)])
        if REF_BIN.is_file() and os.access(REF_BIN, os.X_OK):
            return REF_BIN
    raise SystemExit(
        "[BLOCKED] liboqs_pke_ref missing; "
        "install thirdparty/liboqs then bash scripts/build_liboqs_pke_ref_mlkem1024.sh"
    )


def barrett_params(modulus: int):
    """计算 Barrett 参数 (k, μ)，供 Host LUT/对拍辅助。"""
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

    ek_path = out / "golden_ek_pke.bin"
    dk_path = out / "golden_dk_pke.bin"
    subprocess.check_call([str(ref), "keygen", str(ek_path), str(dk_path), hex_d])
    if ek_path.stat().st_size != EK_LEN or dk_path.stat().st_size != DK_LEN:
        raise SystemExit(
            f"[FAIL] liboqs keygen size ek={ek_path.stat().st_size} dk={dk_path.stat().st_size}"
        )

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

    # —— 步骤4：写生产输入 d[32]（禁写中间态）——

    (inp / "d.bin").write_bytes(d)
    # 清理旧 SEED_D 夹具，避免误用
    old_seed = inp / "seed_d.bin"
    if old_seed.exists():
        old_seed.unlink()
    # —— 步骤5：写静态 LUT 到 input/——
    m4.tofile(inp / "M4_ntt.bin")
    gammas.tofile(inp / "gammas.bin")
    tiling.tofile(inp / "tiling.bin")

    # 禁止写入设备输入中间态（ρ/Â/ŝ/ê）；仅 golden 留 output/
    (out / "cross_backend.txt").write_text(
        f"liboqs_pke_ref:{ref}\nSEED_D={seed_d} (host-fixture-only)\n"
        f"hex_d={hex_d}\nhost_launch=1\nalg=13\nin=d[32]+LUT\nout=ek_pke|dk_pke\n",
        encoding="utf-8",
    )
    print(
        f"[gen_data] Alg.13 d[32] (fixture SEED_D={seed_d}) oracle=liboqs_pke_ref "
        f"ek={EK_LEN} dk={DK_LEN} NTT_BENCH={bench} (no mid-state / no device derand)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
