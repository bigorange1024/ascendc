#!/usr/bin/env python3
"""Shared EXT fixture helpers for incubating ML-DSA gen_data.py."""
from __future__ import annotations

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


def _run_ref(param: str, args: list[str]) -> None:
    ref = _ensure_ref()
    env = os.environ.copy()
    env["MLDSA_PARAM"] = param
    subprocess.check_call([str(ref), "--param", param, *args], env=env)


def write_keygen_ext(root: Path, param_tag: str, n: int, r: int) -> int:
    """DSA_KG_EXT_SEED=1：读 input/seed.bin（或 SEED_SRC），写 golden + 展开布局。"""
    p = resolve_param(param_tag)
    if r != 1:
        print("[mldsa_ext] EXT keygen requires RUN_ITERS=1", file=sys.stderr)
        return 2
    inp = root / "input"
    inp.mkdir(parents=True, exist_ok=True)
    seed_src = os.environ.get("SEED_SRC", "").strip()
    seed_path = Path(seed_src) if seed_src else (inp / "seed.bin")
    if not seed_path.is_file():
        print(f"[mldsa_ext] NEED seed at {seed_path}", file=sys.stderr)
        return 2
    seed = seed_path.read_bytes()
    if len(seed) < p.seed:
        print(f"[mldsa_ext] seed len={len(seed)} want>={p.seed}", file=sys.stderr)
        return 1
    seed = seed[: p.seed]

    tmp = inp / "_ext_pk.bin"
    tsk = inp / "_ext_sk.bin"
    _run_ref(p.tag, ["keygen", str(tmp), str(tsk), seed.hex()])
    pk = tmp.read_bytes()
    sk = tsk.read_bytes()
    tmp.unlink(missing_ok=True)
    tsk.unlink(missing_ok=True)
    if len(pk) != p.pk or len(sk) != p.sk:
        print(f"[mldsa_ext] bad pk/sk size", file=sys.stderr)
        return 1

    (inp / "seed.bin").write_bytes(seed * n)
    (inp / "pk_golden.bin").write_bytes(pk * n)
    (inp / "sk_golden.bin").write_bytes(sk * n)
    print(f"gen_data: KeyGen-{p.tag} EXT seed MULTI_INST={n} RUN_ITERS=1 (liboqs golden)")
    return 0


def write_sign_ext(root: Path, param_tag: str, n: int, r: int) -> int:
    """DSA_SIGN_EXT=1：SK_SRC / MSG_FILE / RND_FILE → input + liboqs sig_golden。"""
    p = resolve_param(param_tag)
    if r != 1:
        print("[mldsa_ext] EXT sign requires RUN_ITERS=1", file=sys.stderr)
        return 2
    sk_src = os.environ.get("SK_SRC", "").strip()
    msg_src = os.environ.get("MSG_FILE", "").strip()
    rnd_src = os.environ.get("RND_FILE", "").strip()
    if not sk_src or not msg_src or not rnd_src:
        print("[mldsa_ext] NEED SK_SRC MSG_FILE RND_FILE", file=sys.stderr)
        return 2
    sk = Path(sk_src).read_bytes()
    msg = Path(msg_src).read_bytes()
    rnd = Path(rnd_src).read_bytes()
    if len(sk) != p.sk:
        # allow MULTI_INST concat from device；取首实例
        if len(sk) == p.sk * n:
            sk = sk[: p.sk]
        else:
            print(f"[mldsa_ext] sk len={len(sk)} want {p.sk}", file=sys.stderr)
            return 1
    if len(rnd) != p.rnd:
        if len(rnd) >= p.rnd:
            rnd = rnd[: p.rnd]
        else:
            print(f"[mldsa_ext] rnd len={len(rnd)} want {p.rnd}", file=sys.stderr)
            return 1
    mlen = len(msg)
    if mlen < 1 or mlen > 8192:
        print(f"[mldsa_ext] bad mlen={mlen}", file=sys.stderr)
        return 1

    inp = root / "input"
    inp.mkdir(parents=True, exist_ok=True)
    msg_path = inp / "_ext_msg.bin"
    rnd_path = inp / "_ext_rnd.bin"
    sk_path = inp / "_ext_sk.bin"
    sig_path = inp / "_ext_sig.bin"
    msg_path.write_bytes(msg)
    rnd_path.write_bytes(rnd)
    sk_path.write_bytes(sk)
    _run_ref(p.tag, ["sign_internal", str(sk_path), str(msg_path), str(rnd_path), str(sig_path)])
    sig = sig_path.read_bytes()
    for f in (msg_path, rnd_path, sk_path, sig_path):
        f.unlink(missing_ok=True)

    (inp / "sk.bin").write_bytes(sk * n)
    (inp / "msg.bin").write_bytes(msg * n)
    (inp / "mlen.bin").write_bytes(struct.pack("<I", mlen) * n)
    (inp / "rnd.bin").write_bytes(rnd * n)
    (inp / "sig_golden.bin").write_bytes(sig * n)
    print(f"gen_data: Sign-{p.tag} EXT mlen={mlen} MULTI_INST={n} RUN_ITERS=1 (liboqs golden)")
    return 0


def write_verify_ext(root: Path, param_tag: str, n: int, r: int) -> int:
    """DSA_VERIFY_EXT=1：PK_SRC / SIG_SRC / MSG_FILE [EXPECT_OK]。"""
    p = resolve_param(param_tag)
    pk_src = os.environ.get("PK_SRC", "").strip()
    sig_src = os.environ.get("SIG_SRC", "").strip()
    msg_src = os.environ.get("MSG_FILE", "").strip()
    if not pk_src or not sig_src or not msg_src:
        print("[mldsa_ext] NEED PK_SRC SIG_SRC MSG_FILE", file=sys.stderr)
        return 2
    pk = Path(pk_src).read_bytes()
    sig = Path(sig_src).read_bytes()
    msg = Path(msg_src).read_bytes()
    if len(pk) != p.pk:
        if len(pk) == p.pk * n:
            pk = pk[: p.pk]
        else:
            print(f"[mldsa_ext] pk len={len(pk)} want {p.pk}", file=sys.stderr)
            return 1
    if len(sig) != p.sig:
        if len(sig) == p.sig * n:
            sig = sig[: p.sig]
        else:
            print(f"[mldsa_ext] sig len={len(sig)} want {p.sig}", file=sys.stderr)
            return 1
    mlen = len(msg)
    expect_env = os.environ.get("EXPECT_OK", "").strip()
    if expect_env != "":
        expect_ok = int(expect_env)
    else:
        # 问 liboqs
        ref = _ensure_ref()
        tmp_pk = root / "input" / "_v_pk.bin"
        tmp_sig = root / "input" / "_v_sig.bin"
        tmp_msg = root / "input" / "_v_msg.bin"
        root.joinpath("input").mkdir(parents=True, exist_ok=True)
        tmp_pk.write_bytes(pk)
        tmp_sig.write_bytes(sig)
        tmp_msg.write_bytes(msg)
        vr = subprocess.run(
            [str(ref), "--param", p.tag, "verify_internal", str(tmp_pk), str(tmp_msg), str(tmp_sig)],
            check=False,
        )
        for f in (tmp_pk, tmp_sig, tmp_msg):
            f.unlink(missing_ok=True)
        expect_ok = 0 if vr.returncode == 0 else 1

    inp = root / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "pk.bin").write_bytes(pk * n)
    (inp / "sig.bin").write_bytes(sig * n)
    (inp / "msg.bin").write_bytes(msg * n)
    (inp / "mlen.bin").write_bytes(struct.pack("<I", mlen) * n)
    (inp / "expect_ok.bin").write_bytes(struct.pack("<I", expect_ok) * n)
    print(
        f"gen_data: Verify-{p.tag} EXT expect_ok={expect_ok} mlen={mlen} "
        f"MULTI_INST={n} RUN_ITERS={r}"
    )
    return 0
