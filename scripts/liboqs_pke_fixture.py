#!/usr/bin/env python3
"""
liboqs_pke_fixture.py — 生成 liboqs PKE 黑盒向量（**仅** ml_kem_1024 / k=4）。

依赖：`scripts/liboqs_pke_ref_mlkem1024`（由 build_liboqs_pke_ref_mlkem1024.sh 编译）。
不对 512/768 做 PKE 交叉。

输出目录（默认 output/liboqs_pke_fixture/<SEED_D>/）：
  seed_d.bin   — uint32 LE（与 KeyGen 探针 input 一致）
  d.bin        — derand 32B（FIPS 203 KeyGen 随机性 d）
  m.bin        — 32B 明文（与 Encrypt gen_data 同规则：RNG seed_d+991）
  r.bin        — 32B Encrypt 随机性 r（FIPS 203 Alg.14）
  ek_pke.bin   — liboqs 公钥 1568B
  dk_pke.bin   — liboqs 私钥 1536B
  c.bin        — liboqs 密文 1568B
  m_rec.bin    — liboqs 解密恢复 32B（须与 m.bin 一致）
"""
from __future__ import annotations

import argparse
import os
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np

REPO_ROOT = Path(__file__).resolve().parent.parent
FIPS203_SE = REPO_ROOT / "library/shared/fips203_se_sample"
REF_BIN = REPO_ROOT / "scripts/liboqs_pke_ref_mlkem1024"
BUILD_REF = REPO_ROOT / "scripts/build_liboqs_pke_ref_mlkem1024.sh"

sys.path.insert(0, str(FIPS203_SE))
from golden_se_sampling import derand_bytes_from_seed  # noqa: E402

EK_BYTES = 1568
DK_BYTES = 1536
CT_BYTES = 1568
MSG_BYTES = 32
R_BYTES = 32
SEED_D_DEFAULT = 20260619


def _ensure_ref() -> Path:
    # Cursor=x86 / CANNLab=aarch64：错架构二进制必须重编，不能只看 is_file()
    sys.path.insert(0, str(REPO_ROOT / "scripts"))
    from liboqs_ref_arch import ensure_host_arch_liboqs_refs  # noqa: E402

    ensure_host_arch_liboqs_refs()
    if not REF_BIN.is_file():
        subprocess.check_call(["bash", str(BUILD_REF)])
    return REF_BIN


def _write_m_r(out: Path, seed_d: int) -> None:
    rng = np.random.default_rng(seed_d + 991)
    m = rng.integers(0, 256, size=MSG_BYTES, dtype=np.uint8)
    r = rng.integers(0, 256, size=R_BYTES, dtype=np.uint8)
    m.tofile(out / "m.bin")
    r.tofile(out / "r.bin")
    # 旧树（EN15 等）仍读 coins.bin：同字节镜像，算法名仍是 r
    r.tofile(out / "coins.bin")


def _run_ref(args: list[str]) -> None:
    subprocess.check_call([str(_ensure_ref()), *args])


def generate_fixture(out_dir: Path, seed_d: int) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)
    d = derand_bytes_from_seed(seed_d)
    (out_dir / "seed_d.bin").write_bytes(struct.pack("<I", seed_d))
    (out_dir / "d.bin").write_bytes(d)
    _write_m_r(out_dir, seed_d)

    ek = out_dir / "ek_pke.bin"
    dk = out_dir / "dk_pke.bin"
    c = out_dir / "c.bin"
    m_rec = out_dir / "m_rec.bin"

    _run_ref(["keygen", str(ek), str(dk), d.hex()])
    _run_ref(["encrypt", str(c), str(ek), str(out_dir / "m.bin"), str(out_dir / "r.bin")])
    _run_ref(["decrypt", str(m_rec), str(dk), str(c)])

    for name, size in (
        ("ek_pke.bin", EK_BYTES),
        ("dk_pke.bin", DK_BYTES),
        ("c.bin", CT_BYTES),
        ("m.bin", MSG_BYTES),
        ("r.bin", R_BYTES),
        ("m_rec.bin", MSG_BYTES),
    ):
        p = out_dir / name
        if p.stat().st_size != size:
            raise SystemExit(f"[liboqs_fixture] bad size {name}={p.stat().st_size} want {size}")

    m = np.fromfile(out_dir / "m.bin", dtype=np.uint8)
    mr = np.fromfile(m_rec, dtype=np.uint8)
    if not np.array_equal(m, mr):
        idx = int(np.argmax(m != mr))
        raise SystemExit(f"[liboqs_fixture] liboqs round-trip m_rec != m @ {idx}")

    print(f"[liboqs_fixture] OK SEED_D={seed_d} -> {out_dir}")


def main() -> None:
    ap = argparse.ArgumentParser(description="liboqs PKE fixture 生成")
    ap.add_argument("--seed-d", type=int, default=int(os.environ.get("SEED_D", str(SEED_D_DEFAULT))))
    ap.add_argument(
        "--out-dir",
        type=Path,
        default=None,
        help="默认 output/liboqs_pke_fixture/<SEED_D>/",
    )
    args = ap.parse_args()
    out = args.out_dir or (REPO_ROOT / "output" / "liboqs_pke_fixture" / str(args.seed_d))
    generate_fixture(out.resolve(), args.seed_d)


if __name__ == "__main__":
    main()
