#!/usr/bin/env python3
"""
liboqs_mldsa_fixture.py — 生成 ML-DSA internal 全链黑盒向量（44/65/87）。

产出（--out-dir）：
  seed.bin / msg.bin / rnd.bin / mlen.bin / param.txt
  pk.bin / sk.bin / sig.bin / expect_ok.bin（4B LE=0）
  sig_bad.bin / expect_ok_reject.bin（4B LE=1）
"""
from __future__ import annotations

import argparse
import os
import struct
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
REF_BIN = REPO_ROOT / "scripts/liboqs_mldsa_ref"
BUILD_REF = REPO_ROOT / "scripts/build_liboqs_mldsa_ref.sh"

sys.path.insert(0, str(REPO_ROOT / "scripts"))
from mldsa_param import resolve_param  # noqa: E402


def _ensure_ref() -> Path:
    from liboqs_ref_arch import ensure_host_arch_liboqs_refs  # noqa: E402

    ensure_host_arch_liboqs_refs()
    if not REF_BIN.is_file():
        subprocess.check_call(["bash", str(BUILD_REF)])
    return REF_BIN


def _run_ref(ref: Path, param: str, args: list[str]) -> None:
    env = os.environ.copy()
    env["MLDSA_PARAM"] = param
    subprocess.check_call([str(ref), "--param", param, *args], env=env)


def _parse_hex(name: str, hex_str: str, n: int | None = None) -> bytes:
    raw = bytes.fromhex(hex_str)
    if n is not None and len(raw) != n:
        raise SystemExit(f"[liboqs_mldsa_fixture] {name} want {n}B got {len(raw)}B")
    return raw


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--param", default=os.environ.get("MLDSA_PARAM", "87"))
    ap.add_argument(
        "--random",
        action="store_true",
        help="os.urandom 生成 seed/msg/rnd（办公室 round-trip 推荐）",
    )
    ap.add_argument("--seed-hex", default=os.environ.get("DSA_SEED_HEX", ""))
    ap.add_argument("--msg-hex", default=os.environ.get("DSA_MSG_HEX", ""))
    ap.add_argument("--rnd-hex", default=os.environ.get("DSA_RND_HEX", ""))
    ap.add_argument("--msg-len", type=int, default=int(os.environ.get("DSA_MSG_LEN", "32")))
    ap.add_argument("--out-dir", type=Path, required=True)
    args = ap.parse_args()

    p = resolve_param(args.param)
    ref = _ensure_ref()
    out = args.out_dir
    out.mkdir(parents=True, exist_ok=True)

    if args.seed_hex:
        seed = _parse_hex("seed", args.seed_hex, p.seed)
    else:
        seed = os.urandom(p.seed)

    if args.msg_hex:
        msg = _parse_hex("msg", args.msg_hex)
        if len(msg) < 1 or len(msg) > 8192:
            raise SystemExit(f"[liboqs_mldsa_fixture] msg len={len(msg)} out of range")
    else:
        msg = os.urandom(max(1, min(args.msg_len, 8192)))

    if args.rnd_hex:
        rnd = _parse_hex("rnd", args.rnd_hex, p.rnd)
    elif args.random or not args.seed_hex:
        rnd = os.urandom(p.rnd)
    else:
        # 定点路径默认 det rnd=0（与 ACVP det 口径一致）
        rnd = bytes(p.rnd)

    (out / "seed.bin").write_bytes(seed)
    (out / "msg.bin").write_bytes(msg)
    (out / "rnd.bin").write_bytes(rnd)
    (out / "mlen.bin").write_bytes(struct.pack("<I", len(msg)))
    (out / "param.txt").write_text(p.tag + "\n", encoding="utf-8")

    pk = out / "pk.bin"
    sk = out / "sk.bin"
    sig = out / "sig.bin"
    _run_ref(ref, p.tag, ["keygen", str(pk), str(sk), seed.hex()])
    _run_ref(
        ref,
        p.tag,
        ["sign_internal", str(sk), str(out / "msg.bin"), str(out / "rnd.bin"), str(sig)],
    )

    vr = subprocess.run(
        [str(ref), "--param", p.tag, "verify_internal", str(pk), str(out / "msg.bin"), str(sig)],
        check=False,
    )
    if vr.returncode != 0:
        raise SystemExit(f"[liboqs_mldsa_fixture] verify ACCEPT expected, got rc={vr.returncode}")
    (out / "expect_ok.bin").write_bytes(struct.pack("<I", 0))

    sig_bad = bytearray(sig.read_bytes())
    sig_bad[0] ^= 0xFF
    (out / "sig_bad.bin").write_bytes(bytes(sig_bad))
    vr_bad = subprocess.run(
        [
            str(ref),
            "--param",
            p.tag,
            "verify_internal",
            str(pk),
            str(out / "msg.bin"),
            str(out / "sig_bad.bin"),
        ],
        check=False,
    )
    if vr_bad.returncode != 1:
        raise SystemExit(
            f"[liboqs_mldsa_fixture] verify REJECT expected rc=1, got {vr_bad.returncode}"
        )
    (out / "expect_ok_reject.bin").write_bytes(struct.pack("<I", 1))

    print(
        f"[liboqs_mldsa_fixture] OK param={p.tag} seed={len(seed)}B msg={len(msg)}B "
        f"pk={p.pk} sk={p.sk} sig={p.sig} → {out}"
    )


if __name__ == "__main__":
    main()
