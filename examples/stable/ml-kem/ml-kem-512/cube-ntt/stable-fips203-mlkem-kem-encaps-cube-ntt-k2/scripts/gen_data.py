#!/usr/bin/python3
# coding=utf-8
# 【注释补强 · 2026-09-19】
# 本文件：ML-KEM-512 KEM Encaps（FIPS 203 Alg.17） · cube-ntt 的 Host 输入/golden 生成器。
# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。
# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。
# 参数组：k=2 η1=3；调用方 run.sh。
"""
EP07-encaps-1launch · Alg.16/20 Encaps Host golden + 设备输入

权威交叉：liboqs KEM Encaps → c/K。
本脚本：
  1) 生成 ek_kem|m 与 golden c/K（对拍用；不预填设备中间态）
  2) 仅落盘算法输入 ek_kem/m + LUT；禁止预填 ρ/r/t̂
  3) Host 复现 FO 与 Encrypt 自洽门禁后 scrub 中间态

设备路径：enc_fused_1 内 FO(H/G)+DecodeEk+Encrypt（Host launch=1）。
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

_REPO = _repo_root(Path(__file__).resolve())
_SE = _REPO / "library" / "shared" / "fips203_se_sample"
sys.path.insert(0, str(_SE))
sys.path.insert(0, str(Path(__file__).resolve().parent))

import golden_se_sampling as se  # noqa: E402
import ntt_kyber  # noqa: E402
import gen_inverse_matrix as inv  # noqa: E402

n = int(os.environ.get("NTT_N", "256"))
bench = int(os.environ.get("NTT_BENCH", "2"))
q = int(os.environ.get("NTT_Q", "3329"))
ref = os.environ.get("NTT_REF", "kyber").lower()
K = 2
ZETA = 17
SEED_D = int(os.environ.get("SEED_D", "20260619"))
os.environ["FIPS203_PRF_BACKEND"] = "shake256"

XOF_BYTES = 672
CAND_PAIRS = XOF_BYTES // 3
C1_POLY_BYTES = n * 10 // 8  # 320
C2_BYTES = n * 4 // 8  # 128
C_BYTES = K * C1_POLY_BYTES + C2_BYTES  # 768
EK_T_BYTES = 768
EK_BYTES = 800
UNIFIED_C = 41285357


def barrett_params(modulus: int):
    """Barrett 参数 b_k / b_mu，写入 tiling。"""
    b_k = 0
    temp_q = int(modulus)
    while temp_q > 0:
        temp_q >>= 1
        b_k += 1
    b_mu = (1 << (2 * b_k)) // int(modulus)
    return b_k, b_mu


def pack_m4_from_dense(m: np.ndarray) -> np.ndarray:
    """dense int32 → M4 四平面 int8。"""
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
    """γ_i = ζ^{2·BitRev7(i)+1} mod q。"""
    out = np.zeros(n // 2, dtype=np.int32)
    for i in range(n // 2):
        out[i] = pow(ZETA, 2 * bitrev7(i) + 1, q)
    return out


def mod_q(x: int) -> int:
    r = int(x) % q
    return r + q if r < 0 else r


def multiply_ntts(a: np.ndarray, b: np.ndarray, gammas: np.ndarray) -> np.ndarray:
    """Alg.11/12 paired basemul。"""
    c = np.zeros(n, dtype=np.int32)
    for i in range(n // 2):
        a0, a1 = int(a[2 * i]), int(a[2 * i + 1])
        b0, b1 = int(b[2 * i]), int(b[2 * i + 1])
        g = int(gammas[i])
        c[2 * i] = mod_q(a0 * b0 + a1 * b1 * g)
        c[2 * i + 1] = mod_q(a0 * b1 + a1 * b0)
    return c


def sample_ntt_poly(rho: bytes, j: int, i: int) -> np.ndarray:
    """Alg.7：SHAKE128(ρ‖j‖i).squeeze(672) → rej → â[256]。"""
    msg = rho + bytes([j & 0xFF, i & 0xFF])
    buf = hashlib.shake_128(msg).digest(XOF_BYTES)
    out: list[int] = []
    pos = 0
    for _t in range(CAND_PAIRS):
        c0, c1, c2 = buf[pos], buf[pos + 1], buf[pos + 2]
        pos += 3
        d1 = c0 + 256 * (c1 & 0x0F)
        d2 = (c1 >> 4) + 16 * c2
        if d1 < q and len(out) < n:
            out.append(d1)
        if d2 < q and len(out) < n:
            out.append(d2)
        if len(out) >= n:
            break
    if len(out) < n:
        raise SystemExit(f"SampleNTT rej short: got {len(out)}")
    return np.array(out[:n], dtype=np.int32)


def byte_decode12(buf: bytes) -> np.ndarray:
    """Alg.6 ByteDecode₁₂：384B → int32[N]。"""
    assert len(buf) == 384
    out = np.zeros(n, dtype=np.int32)
    for i in range(n // 2):
        b0, b1, b2 = buf[3 * i], buf[3 * i + 1], buf[3 * i + 2]
        out[2 * i] = b0 | ((b1 & 0x0F) << 8)
        out[2 * i + 1] = (b1 >> 4) | (b2 << 4)
    return out


def decompress1_mu(m32: bytes) -> np.ndarray:
    """Decompress₁(ByteDecode₁(m))：bit→ (bit·q+1)//2。"""
    half_q = (q + 1) // 2
    mu = np.zeros(n, dtype=np.int32)
    for i in range(32):
        for j in range(8):
            bit = (m32[i] >> j) & 1
            mu[8 * i + j] = half_q * bit
    return mu


def compress_unified(u: int, d: int) -> int:
    """统一整数 Compress_d（与 enc_pack_compress_real / liboqs 等价）。"""
    u = int(u) % q
    if u < 0:
        u += q
    y = (UNIFIED_C * u + (1 << (36 - d))) >> (37 - d)
    return int(y) & ((1 << d) - 1)


def byte_encode_d4(comp: np.ndarray) -> bytes:
    """FIPS 203 Alg.5 ByteEncode_4：256×4bit → 128B。"""
    out = bytearray(C2_BYTES)
    for i in range(n // 2):
        a0 = int(comp[2 * i]) & 0x0F
        a1 = int(comp[2 * i + 1]) & 0x0F
        out[i] = (a0 | (a1 << 4)) & 0xFF
    return bytes(out)


def byte_encode_d10(comp: np.ndarray) -> bytes:
    """FIPS 203 Alg.5 ByteEncode_10：256×10bit → 320B（4 系数 / 5B）。"""
    out = bytearray(C1_POLY_BYTES)
    for i in range(n // 4):
        t = [int(comp[4 * i + j]) & 0x3FF for j in range(4)]
        base = i * 5
        out[base + 0] = t[0] & 0xFF
        out[base + 1] = ((t[0] >> 8) | ((t[1] & 0x3F) << 2)) & 0xFF
        out[base + 2] = ((t[1] >> 6) | ((t[2] & 0x0F) << 4)) & 0xFF
        out[base + 3] = ((t[2] >> 4) | ((t[3] & 0x03) << 6)) & 0xFF
        out[base + 4] = (t[3] >> 2) & 0xFF
    return bytes(out)


def pack_ciphertext(u: np.ndarray, v: np.ndarray) -> bytes:
    """c = BE₁₀(Compress₁₀(u)) ‖ BE₄(Compress₄(v))。"""
    c1 = bytearray(K * C1_POLY_BYTES)
    u_mat = u.reshape(K, n)
    for p in range(K):
        comp = np.array([compress_unified(int(x), 10) for x in u_mat[p]], dtype=np.int32)
        c1[p * C1_POLY_BYTES : (p + 1) * C1_POLY_BYTES] = byte_encode_d10(comp)
    comp_v = np.array([compress_unified(int(x), 4) for x in v], dtype=np.int32)
    return bytes(c1) + byte_encode_d4(comp_v)


def ensure_encaps_inputs(out_dir: Path) -> tuple[bytes, bytes, bytes, bytes, bytes]:
    """
    Encaps 造数：liboqs_kem_ref --param 512 KeyGen+Encaps；
    Host G(m‖H(ek)) 得 (K̄,r) 供 Encrypt 段自洽门禁。
    roundtrip：EK_KEM_SRC / M_FILE 喂同字节（禁 Host 另造钥/消息）。
    @return ek, m, r, c, K
    """
    sys.path.insert(0, str(_REPO / "scripts"))
    from liboqs_kem_fixture import derand_m_from_seed
    from golden_se_sampling import derand_bytes_from_seed

    out_dir.mkdir(parents=True, exist_ok=True)
    ref = _REPO / "scripts" / "liboqs_kem_ref"
    if not (ref.is_file() and os.access(ref, os.X_OK)):
        raise SystemExit("[BLOCKED] scripts/liboqs_kem_ref missing")

    ek_path = out_dir / "ek_kem.bin"
    dk_path = out_dir / "dk_kem.bin"
    if os.environ.get("EK_KEM_SRC"):
        ek = Path(os.environ["EK_KEM_SRC"]).read_bytes()
        if len(ek) != EK_BYTES:
            raise SystemExit(f"[BLOCKED] EK_KEM_SRC len={len(ek)} want {EK_BYTES}")
        ek_path.write_bytes(ek)
        src_kg = f"EK_KEM_SRC={os.environ['EK_KEM_SRC']}"
    else:
        d = derand_bytes_from_seed(SEED_D, kyber_k=K)
        z = hashlib.sha3_256(f"exp-mlkem-f203-kem-k2:SEED_Z={SEED_D}".encode()).digest()
        subprocess.check_call(
            [str(ref), "--param", "512", "keygen", str(ek_path), str(dk_path), (d + z).hex()]
        )
        ek = ek_path.read_bytes()
        src_kg = "liboqs_kem_ref keygen"
    if os.environ.get("M_FILE"):
        m = Path(os.environ["M_FILE"]).read_bytes()
        if len(m) != 32:
            raise SystemExit(f"[BLOCKED] M_FILE len={len(m)} want 32")
    else:
        m = derand_m_from_seed(SEED_D, 2)
    (out_dir / "m.bin").write_bytes(m)
    h = hashlib.sha3_256(ek).digest()
    kr = hashlib.sha3_512(m + h).digest()
    k_bar, r = kr[:32], kr[32:]
    (out_dir / "K_host.bin").write_bytes(k_bar)
    (out_dir / "r.bin").write_bytes(r)
    c_path = out_dir / "c.bin"
    k_path = out_dir / "K.bin"
    subprocess.check_call(
        [str(ref), "--param", "512", "encaps", str(ek_path), str(c_path), str(k_path), m.hex()]
    )
    c = c_path.read_bytes()
    k = k_path.read_bytes()
    if k != k_bar:
        raise SystemExit("BUG: liboqs Encaps K ≠ Host G K̄")
    print(f"[INFO] encaps inputs via kg={src_kg} encaps=liboqs_kem_ref --param 512")
    return ek, m, r, c, k


def gen_tiling() -> None:
    os.makedirs("input", exist_ok=True)
    os.makedirs("output", exist_ok=True)
    b_k, b_mu = barrett_params(q)
    r28 = (1 << 28) % int(q)
    print(f"[INFO] tiling: n={n}, bench={bench}, q={q}, b_k={b_k}, b_mu={b_mu}, r28={r28}")
    np.array([n, bench, q, b_k, b_mu, r28], dtype=np.int32).tofile("./input/tiling.bin")


def gen_encrypt_pipeline() -> None:
    """Encaps→Encrypt：r=r；Host Alg.14 c ≡ kem_encaps c。"""
    if ref not in ("kyber", "ml-kem", "mlkem"):
        raise ValueError(f"EP04 锁定 NTT_REF=kyber，收到 {ref!r}")
    if bench != K:
        raise ValueError(f"EP04 要求 NTT_BENCH==K={K}，收到 bench={bench}")

    fix_dir = Path("./input/encaps_fixture")
    ek, m, r, c_ref, k_ref = ensure_encaps_inputs(fix_dir)
    if len(ek) != EK_BYTES or len(m) != 32 or len(r) != 32 or len(c_ref) != C_BYTES:
        raise SystemExit("encaps fixture size mismatch")

    Path("./input/ek_kem.bin").write_bytes(ek)
    Path("./input/m.bin").write_bytes(m)
    Path("./output/golden_c.bin").write_bytes(c_ref)
    Path("./output/golden_K.bin").write_bytes(k_ref)
    Path("./output/c_ref_encaps.bin").write_bytes(c_ref)

    rho = ek[EK_T_BYTES:EK_BYTES]
    t_bytes = ek[:EK_T_BYTES]

    # ---- t̂ = ByteDecode₁₂(t)（Host）----
    t_hat = np.zeros((K, n), dtype=np.int32)
    for i in range(K):
        t_hat[i] = byte_decode12(t_bytes[i * 384 : (i + 1) * 384])
    print(f"[INFO] ByteDecode12 t_hat elems={t_hat.size}")

    # ---- Â = SampleNTT(ρ‖j‖i)；再 Âᵀ 扁平供 Matvec ----
    a_hat = np.zeros((K, K, n), dtype=np.int32)
    for i in range(K):
        for j in range(K):
            a_hat[i, j] = sample_ntt_poly(rho, j, i)
    a_flat = a_hat.reshape(-1)
    a_t = np.transpose(a_hat, (1, 0, 2)).copy()
    print(f"[INFO] SampleNTT Â ready (Âᵀ via matvec index; no Host transpose dump)")

    # ---- CBD：y←PRF(r,0..3)；e1←4..7；e2←8 ----
    # ML-KEM-512：y←CBD_η1=3（192B PRF）；e1/e2←CBD_η2=2
    y_rows = [
        se.sample_poly_cbd3(hashlib.shake_256(r + bytes([i & 0xFF])).digest(192))
        for i in range(K)
    ]
    e1_rows = [
        se.sample_poly_cbd2(hashlib.shake_256(r + bytes([(K + i) & 0xFF])).digest(128))
        for i in range(K)
    ]
    e2 = se.sample_poly_cbd2(hashlib.shake_256(r + bytes([(2 * K) & 0xFF])).digest(128)).astype(
        np.int32
    )
    y = np.concatenate(y_rows).astype(np.int32)
    e1 = np.concatenate(e1_rows).astype(np.int32)
    mu = decompress1_mu(m)
    print(f"[INFO] CBD y/e1/e2 + μ in memory for Host gate only (device regenerates)")

    # ---- NTT(y) ----
    ntt_kyber.M = ntt_kyber.kyber_ntt_matrix(n=n, q=q)
    y_hat_list = [
        ntt_kyber.kyber_ntt(y[p * n : (p + 1) * n], n=n, q=q).astype(np.int32) for p in range(K)
    ]
    y_hat = np.concatenate(y_hat_list)
    y_hat_m = y_hat.reshape(K, n)
    pack_m4_from_dense(ntt_kyber.M).tofile("./input/M4_ntt.bin")

    # ---- û = Âᵀ ∘ ŷ；v̂ = ⟨t̂,ŷ⟩ ----
    gammas = gen_gammas()
    gammas.tofile("./input/gammas.bin")
    u_hat = np.zeros((K, n), dtype=np.int64)
    for j in range(K):
        for p in range(K):
            prod = multiply_ntts(a_hat[j, p], y_hat_m[j], gammas)
            u_hat[p] += prod.astype(np.int64)
    u_hat = np.mod(u_hat, q).astype(np.int32)
    v_hat_acc = np.zeros(n, dtype=np.int64)
    for i in range(K):
        v_hat_acc += multiply_ntts(t_hat[i], y_hat_m[i], gammas).astype(np.int64)
    v_hat = np.mod(v_hat_acc, q).astype(np.int32)
    v_hat_pad = np.zeros((K, n), dtype=np.int32)
    v_hat_pad[0] = v_hat

    # ---- INTT + 噪声 ----
    u = np.concatenate(
        [
            np.asarray(inv.mlkem_inverse_ntt([int(x) for x in u_hat[p].tolist()]), dtype=np.int32)
            for p in range(K)
        ]
    )
    v = np.asarray(inv.mlkem_inverse_ntt([int(x) for x in v_hat.tolist()]), dtype=np.int32)
    m_inv = inv.build_mlkem_inverse_matrix_int32()
    pack_m4_from_dense(m_inv).tofile("./input/M4_intt.bin")

    u_noisy = np.mod(u.astype(np.int64) + e1.astype(np.int64), q).astype(np.int32)
    v_noisy = np.mod(
        v.astype(np.int64) + e2.astype(np.int64) + mu.astype(np.int64), q
    ).astype(np.int32)

    c_host = pack_ciphertext(u_noisy, v_noisy)

    bad = sum(1 for a, b in zip(c_host, c_ref) if a != b)
    print(f"[GATE] Host Alg.14 c vs encaps-ref bad_bytes={bad}/{C_BYTES}")
    if bad != 0:
        for i, (a, b) in enumerate(zip(c_host, c_ref)):
            if a != b:
                print(f"[GATE] first diff @{i}: host={a:02x} ref={b:02x}")
                break
        raise SystemExit("EP04 Host golden c ≠ encaps ref — 禁止接线设备")
    scrub_intermediate_bins()
    print("[OK] Host Encaps→Encrypt c ≡ ref；仅 ek_kem|m|LUT + golden_c/K")


def scrub_intermediate_bins() -> None:
    # Encaps Host 仅 ek_kem|m；r 由设备 FO 派生，禁止预填；旧术语 coins/sigma 一并清
    forbidden = [
        "rho.bin", "r.bin", "sigma.bin", "coins.bin", "t_hat.bin", "e1.bin", "e2.bin", "mu.bin",
        "u_pack_expected.bin", "v_pack.bin", "K_expected.bin",
    ]
    for name in forbidden:
        fp = Path("./input") / name
        if fp.is_file():
            fp.unlink()
            print(f"[CLEAN] removed input/{name}")
    for fp in Path("./output").glob("golden_*.bin"):
        if fp.name not in {"golden_c.bin", "golden_K.bin"}:
            fp.unlink()
            print(f"[CLEAN] removed {fp}")


if __name__ == "__main__":
    gen_tiling()
    gen_encrypt_pipeline()
    print("[OK] EP07 encaps-1launch inputs written")
