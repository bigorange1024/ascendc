#!/usr/bin/python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-768 KEM Decaps（FIPS 203 Alg.18） · cube-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=3 η1=2；调用方 run.sh。
"""
DP07-decaps-1launch · Alg.18 Decaps Host golden + 设备输入

权威：liboqs KEM KeyGen+Encaps(+Decaps 自洽) → dk_kem|c|golden_K。
设备输入仅 dk_kem|c + LUT；禁止预填 m'/K'/r'/c'/ρ/t̂。
Encrypt LUT 与 EP07 同构（M4_ntt/M4_intt/gammas/tiling）；Decrypt LUT 独立（dec_*）。
"""
from __future__ import annotations

import hashlib
import os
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

_REPO = _repo_root(Path(__file__).resolve())
_SE = _REPO / "library" / "shared" / "fips203_se_sample"
sys.path.insert(0, str(_SE))
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(_REPO / "library" / "shared" / "f203_kem_ref"))
sys.path.insert(0, str(_REPO / "scripts"))

import golden_se_sampling as se  # noqa: E402
import ntt_kyber  # noqa: E402
import gen_inverse_matrix as inv  # noqa: E402
# kem_ref 仍为 1024 硬编码；本用例 golden 改走 liboqs_kem_fixture --param 768

n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "3"))
q = int(os.environ.get("NTT_Q", "3329"))
K = 3
ZETA = 17
SEED_D = int(os.environ.get("SEED_D", "20260619"))
os.environ["FIPS203_PRF_BACKEND"] = "shake256"
os.environ.setdefault("MLKEM_PARAM", "768")  # Ops12 派生：KEM oracle 默认 768

C_BYTES = 1088
DK_KEM = 2400
EK_T_BYTES = 1152
EK_LEN = EK_T_BYTES + 32  # 1184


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


def gen_tiling() -> None:
    os.makedirs("input", exist_ok=True)
    os.makedirs("output", exist_ok=True)
    b_k, b_mu = barrett_params(q)
    r28 = (1 << 28) % int(q)
    np.array([n, bench, q, b_k, b_mu, r28], dtype=np.int32).tofile("./input/tiling.bin")
    print(f"[INFO] tiling n={n} bench={bench} q={q}")


def gen_encrypt_luts() -> None:
    """仅 LUT：M4_ntt / M4_intt / gammas（与 EP07 同矩阵；无算法中间态预填）。"""
    ntt_kyber.M = ntt_kyber.kyber_ntt_matrix(n=n, q=q)
    pack_m4_from_dense(ntt_kyber.M).tofile("./input/M4_ntt.bin")
    m_inv = inv.build_mlkem_inverse_matrix_int32()
    pack_m4_from_dense(m_inv).tofile("./input/M4_intt.bin")
    gen_gammas().tofile("./input/gammas.bin")
    print("[INFO] Encrypt LUT M4_ntt/M4_intt/gammas OK")


def gen_decrypt_luts() -> None:
    """Decrypt 段 LUT：ζ/γ（FIPS Appendix A 现场计算）+ 轻量 Cube mat（与 DN16 同契约）。"""
    zetas = [pow(ZETA, bitrev7(i), q) for i in range(n // 2)]
    gammas = gen_gammas()
    np.asarray(zetas, dtype=np.int32).tofile("./input/dec_zetas.bin")
    np.asarray(gammas, dtype=np.int32).tofile("./input/dec_gammas.bin")
    rng = np.random.default_rng(SEED_D + 17)
    rng.integers(-8, 9, size=(16, 32), dtype=np.int8).tofile("./input/dec_mat_a.bin")
    rng.integers(-8, 9, size=(32, 32), dtype=np.int8).tofile("./input/dec_mat_b.bin")
    print("[INFO] Decrypt LUT dec_zetas/gammas/mat OK (computed FIPS)")


def gen_decaps_fixture() -> None:
    """写 dk_kem|c|golden_K。

    默认：liboqs_kem_fixture --param 768。
    roundtrip：EK_KEM_SRC/DK_KEM_SRC/C_SRC[/K_ENC_SRC]；拒绝路径 KEM_DECAPS_REJECT=1 + C_SRC=c_bad。
    """
    import subprocess

    from kem_ref import kem_decaps, kem_encaps
    from liboqs_kem_fixture import derand_m_from_seed

    # —— 步骤1：liboqs 夹具目录——

    fix = Path("./input/decaps_fixture")
    fix.mkdir(parents=True, exist_ok=True)
    ek_path = fix / "ek_kem.bin"
    dk_path = fix / "dk_kem.bin"
    c_path = fix / "c.bin"
    k_path = fix / "K.bin"
    kdec_path = fix / "K_decaps.bin"
    reject = os.environ.get("KEM_DECAPS_REJECT", "0") == "1"

    if os.environ.get("DK_KEM_SRC"):
        dk = Path(os.environ["DK_KEM_SRC"]).read_bytes()
        dk_path.write_bytes(dk)
        src_kg = f"DK_KEM_SRC={os.environ['DK_KEM_SRC']}"
        if os.environ.get("EK_KEM_SRC"):
            ek = Path(os.environ["EK_KEM_SRC"]).read_bytes()
            ek_path.write_bytes(ek)
        else:
            ek = b""
    else:
        # 默认：fixture（保持 Part A 单算子路径）
        fx = Path("./input/liboqs_fixture")
        fx.mkdir(parents=True, exist_ok=True)
        subprocess.check_call(
            [
                sys.executable,
                str(_REPO / "scripts" / "liboqs_kem_fixture.py"),
                "--param",
                "768",
                "--seed-d",
                str(SEED_D),
                "--out-dir",
                str(fx),
            ]
        )
        dk = (fx / "dk_kem.bin").read_bytes()
        ek = (fx / "ek_kem.bin").read_bytes()
        dk_path.write_bytes(dk)
        ek_path.write_bytes(ek)
        src_kg = f"liboqs_kem_fixture SEED_D={SEED_D}"

    if len(dk) != DK_KEM:
        raise SystemExit(f"[BLOCKED] dk size={len(dk)}")

    if reject:
        if os.environ.get("C_SRC"):
            c = Path(os.environ["C_SRC"]).read_bytes()
        else:
            c = (Path("./input/liboqs_fixture") / "c_bad.bin").read_bytes() if (
                Path("./input/liboqs_fixture") / "c_bad.bin"
            ).is_file() else os.urandom(C_BYTES)
        if len(c) != C_BYTES:
            raise SystemExit(f"[BLOCKED] reject c len={len(c)}")
        c_path.write_bytes(c)
        src_dp = kem_decaps(dk, c, kdec_path, dk_path=dk_path)
        k = kdec_path.read_bytes()
        Path("./input/dk_kem.bin").write_bytes(dk)
        Path("./input/c.bin").write_bytes(c)
        Path("./output/golden_K.bin").write_bytes(k)
        Path("./output/cross_backend.txt").write_text("liboqs-reject\n", encoding="utf-8")
        print(f"[INFO] REJECT decaps via {src_kg} decaps={src_dp} golden_K={k.hex()[:16]}…")
        return

    if os.environ.get("C_SRC"):
        c = Path(os.environ["C_SRC"]).read_bytes()
        c_path.write_bytes(c)
        src_ep = f"C_SRC={os.environ['C_SRC']}"
        if os.environ.get("K_ENC_SRC"):
            k = Path(os.environ["K_ENC_SRC"]).read_bytes()
            k_path.write_bytes(k)
        else:
            src_dp = kem_decaps(dk, c, kdec_path, dk_path=dk_path)
            k = kdec_path.read_bytes()
            print(f"[INFO] golden_K via decaps={src_dp}")
    else:
        if os.environ.get("M_FILE"):
            m = Path(os.environ["M_FILE"]).read_bytes()
        else:
            # 默认 fixture 已有 c/K
            fx = Path("./input/liboqs_fixture")
            if (fx / "c.bin").is_file() and (fx / "K_decaps.bin").is_file():
                c = (fx / "c.bin").read_bytes()
                k = (fx / "K_decaps.bin").read_bytes()
                k_enc = (fx / "K.bin").read_bytes()
                if k != k_enc:
                    raise SystemExit("[BLOCKED] fixture K_decaps ≠ K")
                if len(dk) != DK_KEM or len(c) != C_BYTES or len(k) != 32:
                    raise SystemExit(f"[BLOCKED] fixture sizes dk={len(dk)} c={len(c)} K={len(k)}")
                Path("./input/dk_kem.bin").write_bytes(dk)
                Path("./input/c.bin").write_bytes(c)
                Path("./output/golden_K.bin").write_bytes(k)
                Path("./output/cross_backend.txt").write_text("liboqs\n", encoding="utf-8")
                print(f"[INFO] decaps fixture via {src_kg}")
                print(f"[INFO] golden_K hex={k.hex()[:16]}…")
                return
            m = derand_m_from_seed(SEED_D, 3)
        (fix / "m.bin").write_bytes(m)
        if not ek:
            raise SystemExit("[BLOCKED] accept path needs ek (EK_KEM_SRC or local keygen)")
        src_ep = kem_encaps(ek, m, c_path, k_path, ek_path=ek_path)
        c = c_path.read_bytes()
        k = k_path.read_bytes()
        src_dp = kem_decaps(dk, c, kdec_path, dk_path=dk_path)
        kdec = kdec_path.read_bytes()
        if kdec != k:
            raise SystemExit("[BLOCKED] liboqs Decaps(K) ≠ Encaps(K)")
        print(f"[INFO] decaps fixture via kg={src_kg} encaps={src_ep} decaps={src_dp}")

    if len(c) != C_BYTES or len(k) != 32:
        raise SystemExit("[BLOCKED] encaps/c size")
    Path("./input/dk_kem.bin").write_bytes(dk)
    Path("./input/c.bin").write_bytes(c)
    Path("./output/golden_K.bin").write_bytes(k)
    Path("./output/cross_backend.txt").write_text("liboqs\n", encoding="utf-8")
    print(f"[INFO] golden_K hex={k.hex()[:16]}…")


def scrub() -> None:
    forbidden = [
        "m_prime.bin", "k_prime.bin", "r.bin", "rho.bin", "t_hat.bin",
        "c_prime.bin", "coins.bin", "ek_kem.bin", "m.bin",
    ]
    for name in forbidden:
        fp = Path("./input") / name
        if fp.is_file():
            fp.unlink()
            print(f"[CLEAN] removed input/{name}")


if __name__ == "__main__":
    if bench != K:
        raise SystemExit(f"NTT_BENCH must be {K}, got {bench}")
    gen_tiling()
    gen_decaps_fixture()
    gen_encrypt_luts()
    gen_decrypt_luts()
    scrub()
    # silence unused imports used only for SE path side-effects / future gates
    _ = (hashlib, se)
    print("[OK] DP07 decaps-1launch inputs written (dk_kem|c + LUT; golden_K via liboqs)")
