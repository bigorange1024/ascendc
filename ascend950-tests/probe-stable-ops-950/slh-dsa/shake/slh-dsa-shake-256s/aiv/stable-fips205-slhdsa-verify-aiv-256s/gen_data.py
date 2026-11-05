#!/usr/bin/env python3
"""生成 SLH-DSA-SHAKE KeyGen/WOTS/Sign/Verify 输入与 liboqs golden（MULTI_INST×BATCH_INST）。"""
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
    print("[gen_data] FATAL: need thirdparty/liboqs or vendor_slh+vendor_oqs_inc", file=sys.stderr)
    raise SystemExit(3)

PARAM = os.environ.get("SLH_PARAM", "128f")
MODE = os.environ.get("SLH_MODE", "keygen")
MULTI_INST = int(os.environ.get("MULTI_INST", "1"))
BATCH_INST = int(os.environ.get("BATCH_INST", "1"))
MODES = {"keygen": 0, "wots": 1, "sign": 2, "verify": 3}
PARAMS = {
    "128s": (0, 16, 32, 64, 48, 7856),
    "128f": (1, 16, 32, 64, 48, 17088),
    "192s": (2, 24, 48, 96, 72, 16224),
    "192f": (3, 24, 48, 96, 72, 35664),
    "256s": (4, 32, 64, 128, 96, 29792),
    "256f": (5, 32, 64, 128, 96, 49856),
}
META_SLOT_BYTES = 32
MSG = bytes((0xA5 + i) & 0xFF for i in range(32))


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


def seeds_for(seed_sz: int, i: int) -> bytes:
    b = bytearray((j * 17 + 3) & 0xFF for j in range(seed_sz))
    b[0] = (b[0] + i) & 0xFF
    if seed_sz > 17:
        b[17] = (b[17] ^ (i * 13)) & 0xFF
    return bytes(b)


def run_golden_one(golden: Path, mode: str, seeds: bytes, n: int, work: Path) -> dict[str, bytes]:
    inp = work / "input"
    inp.mkdir(parents=True, exist_ok=True)
    for p in inp.iterdir():
        if p.is_file():
            p.unlink()
    addrnd = bytes((0x5A + j) & 0xFF for j in range(n))
    (inp / "seeds.bin").write_bytes(seeds)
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
        (inp / "msg_addrnd.bin").write_bytes(MSG + addrnd)
        subprocess.check_call([str(golden), PARAM, "sign"], cwd=work)
        return {"pk": pk, "sk": sk, "sig": (inp / "golden_sig.bin").read_bytes()}
    if mode == "verify":
        subprocess.check_call([str(golden), PARAM, "keygen"], cwd=work)
        sk = (inp / "golden_sk.bin").read_bytes()
        pk = (inp / "golden_pk.bin").read_bytes()
        (inp / "sk.bin").write_bytes(sk)
        (inp / "pk.bin").write_bytes(pk)
        (inp / "msg_addrnd.bin").write_bytes(MSG + addrnd)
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
    if PARAM not in PARAMS or MODE not in MODES:
        print(f"bad SLH_PARAM={PARAM} SLH_MODE={MODE}", file=sys.stderr)
        return 2
    if MULTI_INST < 1 or MULTI_INST > 64:
        print(f"bad MULTI_INST={MULTI_INST}", file=sys.stderr)
        return 2
    if BATCH_INST < 1 or BATCH_INST > 8:
        print(f"bad BATCH_INST={BATCH_INST}", file=sys.stderr)
        return 2
    n_slots = MULTI_INST * BATCH_INST
    param_id, n, pk_sz, sk_sz, seed_sz, sig_len = PARAMS[PARAM]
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

    with tempfile.TemporaryDirectory(prefix="slh_shake_golden_") as td:
        work = Path(td)
        for i in range(n_slots):
            seeds = seeds_for(seed_sz, i)
            got = run_golden_one(golden, MODE, seeds, n, work)
            metas += struct.pack(
                "<IIII",
                param_id,
                mode_id,
                32 if MODE in ("sign", "verify") else 0,
                0,
            )
            metas += bytes(META_SLOT_BYTES - 16)
            if MODE in ("keygen", "wots"):
                seeds_cat += seeds
                pk_cat += got["pk"][:pk_sz]
                sk_cat += got["sk"][:sk_sz]
            elif MODE == "sign":
                sk_cat += got["sk"][:sk_sz]
                msg_addrnd_cat += MSG + bytes((0x5A + j) & 0xFF for j in range(n))
                sig_cat += got["sig"]
                assert len(got["sig"]) == sig_len
                pk_cat += got["pk"][:pk_sz]
            elif MODE == "verify":
                pk_cat += got["pk"][:pk_sz]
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


    # VERIFY_TC=reject：篡改签名末字节，期望设备返回 0
    if MODE == "verify" and os.environ.get("VERIFY_TC", "accept").strip().lower() == "reject":
        sig = bytearray((inp / "sig.bin").read_bytes())
        if not sig:
            print("[FAIL] empty sig for reject case", file=sys.stderr)
            return 1
        # 逐槽篡改末字节（多 slot 时不能只翻拼接缓冲最后一字节）
        for i in range(n_slots):
            off = (i + 1) * sig_len - 1
            sig[off] ^= 0xFF
        (inp / "sig.bin").write_bytes(bytes(sig))
        (inp / "golden_verify.bin").write_bytes(bytes([0, 0, 0, 0]) * n_slots)
        print(f"[gen_data] VERIFY_TC=reject slots={n_slots}")

    print(
        f"[gen_data] SLH-DSA-SHAKE-{PARAM} mode={MODE} MULTI_INST={MULTI_INST} "
        f"BATCH_INST={BATCH_INST} slots={n_slots} n={n} sig={sig_len}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
