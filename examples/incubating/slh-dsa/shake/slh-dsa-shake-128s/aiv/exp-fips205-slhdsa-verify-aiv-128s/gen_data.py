#!/usr/bin/env python3
"""生成 KeyGen / WOTS / Sign / Verify 输入与 liboqs golden（支持 MULTI_INST）。"""
from __future__ import annotations

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent
REPO = ROOT.parents[6]
_SLH_TP = REPO / "thirdparty/liboqs/src/sig/slh_dsa/slh_dsa_c"
_OQS_TP = REPO / "thirdparty/liboqs/build/include"
_SLH_V = ROOT / "vendor_slh"
_OQS_V = ROOT / "vendor_oqs_inc"
if (_SLH_TP / "slh_dsa.c").is_file() and (_OQS_TP / "oqs").is_dir():
    SLH, OQS_INC = _SLH_TP, _OQS_TP
elif (_SLH_V / "slh_dsa.c").is_file() and (_OQS_V / "oqs").is_dir():
    SLH, OQS_INC = _SLH_V, _OQS_V
else:
    print(
        "[gen_data] FATAL: need thirdparty/liboqs SLH sources or probe vendor_slh+vendor_oqs_inc",
        file=sys.stderr,
    )
    raise SystemExit(3)

PARAM = os.environ.get("SLH_PARAM", "128f")
MODE = os.environ.get("SLH_MODE", "keygen")
MULTI_INST = int(os.environ.get("MULTI_INST", "1"))
MODES = {"keygen": 0, "wots": 1, "sign": 2, "verify": 3}
PARAM_ID = 0 if PARAM == "128s" else 1
SIG_LEN = 7856 if PARAM == "128s" else 17088
# 设备 meta 槽 32B（对齐 ML-DSA WriteOk / DataCopy）；前 16B 为业务四字，后 16B 填 0
META_SLOT_BYTES = 32

BASE_SEEDS = bytes((i * 17 + 3) & 0xFF for i in range(48))
MSG = bytes((0xA5 + i) & 0xFF for i in range(32))
ADDRND = bytes((0x5A + i) & 0xFF for i in range(16))


def build_golden() -> Path:
    out = ROOT / "build_objs" / "host_golden"
    out.parent.mkdir(parents=True, exist_ok=True)
    srcs = [
        ROOT / "host_golden.c",
        SLH / "slh_dsa.c",
        SLH / "slh_shake.c",
        SLH / "sha3_api.c",
        SLH / "sha3_f1600.c",
    ]
    newest = max(p.stat().st_mtime for p in srcs)
    if out.is_file() and out.stat().st_mtime >= newest:
        return out
    subprocess.check_call(
        ["gcc", "-O2", "-std=c11", f"-I{SLH}", f"-I{OQS_INC}", "-o", str(out), *[str(s) for s in srcs]]
    )
    return out


def seeds_for(i: int) -> bytes:
    b = bytearray(BASE_SEEDS)
    b[0] = (b[0] + i) & 0xFF
    b[17] = (b[17] ^ (i * 13)) & 0xFF
    return bytes(b)


def run_golden_one(golden: Path, mode: str, seeds: bytes, work: Path) -> dict[str, bytes]:
    """在临时 work 目录跑 host_golden，返回产出文件。"""
    inp = work / "input"
    inp.mkdir(parents=True, exist_ok=True)
    for p in inp.iterdir():
        if p.is_file():
            p.unlink()
    (inp / "seeds.bin").write_bytes(seeds)
    # host_golden 读 cwd/input — 须 cwd=work
    if mode in ("keygen", "wots"):
        subprocess.check_call([str(golden), PARAM, mode], cwd=work)
        return {
            "pk": (inp / "golden_pk.bin").read_bytes(),
            "sk": (inp / "golden_sk.bin").read_bytes(),
        }
    if mode == "sign":
        subprocess.check_call([str(golden), PARAM, "keygen"], cwd=work)
        sk = (inp / "golden_sk.bin").read_bytes()
        pk = (inp / "golden_pk.bin").read_bytes()
        (inp / "sk.bin").write_bytes(sk)
        (inp / "pk.bin").write_bytes(pk)
        (inp / "msg_addrnd.bin").write_bytes(MSG + ADDRND)
        subprocess.check_call([str(golden), PARAM, "sign"], cwd=work)
        return {
            "pk": pk,
            "sk": sk,
            "sig": (inp / "golden_sig.bin").read_bytes(),
        }
    if mode == "verify":
        subprocess.check_call([str(golden), PARAM, "keygen"], cwd=work)
        sk = (inp / "golden_sk.bin").read_bytes()
        pk = (inp / "golden_pk.bin").read_bytes()
        (inp / "sk.bin").write_bytes(sk)
        (inp / "pk.bin").write_bytes(pk)
        (inp / "msg_addrnd.bin").write_bytes(MSG + ADDRND)
        subprocess.check_call([str(golden), PARAM, "sign"], cwd=work)
        sig = (inp / "golden_sig.bin").read_bytes()
        (inp / "sig.bin").write_bytes(sig)
        (inp / "msg.bin").write_bytes(MSG)
        subprocess.check_call([str(golden), PARAM, "verify"], cwd=work)
        return {
            "pk": pk,
            "sk": sk,
            "sig": sig,
            "verify": (inp / "golden_verify.bin").read_bytes(),
        }
    raise ValueError(mode)


def main() -> int:
    if PARAM not in ("128s", "128f") or MODE not in MODES:
        print(f"bad SLH_PARAM={PARAM} SLH_MODE={MODE}", file=sys.stderr)
        return 2
    if MULTI_INST < 1 or MULTI_INST > 64:
        print(f"bad MULTI_INST={MULTI_INST}", file=sys.stderr)
        return 2
    mode_id = MODES[MODE]
    inp = ROOT / "input"
    outp = ROOT / "output"
    inp.mkdir(parents=True, exist_ok=True)
    outp.mkdir(parents=True, exist_ok=True)
    for p in inp.iterdir():
        if p.is_file():
            p.unlink()

    golden = build_golden()
    metas = bytearray()
    seeds_cat = bytearray()
    pk_cat = bytearray()
    sk_cat = bytearray()
    sig_cat = bytearray()
    msg_cat = bytearray()
    msg_addrnd_cat = bytearray()
    verify_cat = bytearray()

    with tempfile.TemporaryDirectory(prefix="slh_golden_") as td:
        work = Path(td)
        for i in range(MULTI_INST):
            seeds = seeds_for(i)
            got = run_golden_one(golden, MODE, seeds, work)
            # 32B/实例：IIII 业务四字 + 16B 零垫（禁 16B 紧凑，NPU MULTI_INST 标量写 meta[3] 会丢）
            metas += struct.pack(
                "<IIII",
                PARAM_ID,
                mode_id,
                32 if MODE in ("sign", "verify") else 0,
                0,
            )
            metas += bytes(META_SLOT_BYTES - 16)
            if MODE in ("keygen", "wots"):
                seeds_cat += seeds
                pk_cat += got["pk"][:32]
                sk_cat += got["sk"][:64]
            elif MODE == "sign":
                # key stride 64：sk 已 64
                sk_cat += got["sk"][:64]
                msg_addrnd_cat += MSG + ADDRND
                # aux 读 48/inst，但缓冲 stride 64 — main 读 48*N 进 aux[64*N] 前部
                sig_cat += got["sig"]
                assert len(got["sig"]) == SIG_LEN
                pk_cat += got["pk"][:32]
            elif MODE == "verify":
                # pk 紧凑 32*N，main 展开到 key stride 64
                pk_cat += got["pk"][:32]
                msg_cat += MSG
                sig_cat += got["sig"]
                verify_cat += got["verify"]

    (inp / "meta.bin").write_bytes(bytes(metas))
    if MODE in ("keygen", "wots"):
        (inp / "seeds.bin").write_bytes(bytes(seeds_cat))
        (inp / "golden_pk.bin").write_bytes(bytes(pk_cat))
        (inp / "golden_sk.bin").write_bytes(bytes(sk_cat))
    elif MODE == "sign":
        (inp / "sk.bin").write_bytes(bytes(sk_cat))
        (inp / "pk.bin").write_bytes(bytes(pk_cat))
        (inp / "msg_addrnd.bin").write_bytes(bytes(msg_addrnd_cat))
        (inp / "golden_sig.bin").write_bytes(bytes(sig_cat))
    elif MODE == "verify":
        (inp / "pk.bin").write_bytes(bytes(pk_cat))
        (inp / "msg.bin").write_bytes(bytes(msg_cat))
        (inp / "sig.bin").write_bytes(bytes(sig_cat))
        (inp / "golden_verify.bin").write_bytes(bytes(verify_cat))

    print(f"[gen_data] SLH_PARAM={PARAM} SLH_MODE={MODE} MULTI_INST={MULTI_INST} ready")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
