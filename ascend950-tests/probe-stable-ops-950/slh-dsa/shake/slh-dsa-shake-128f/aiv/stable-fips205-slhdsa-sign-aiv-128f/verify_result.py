#!/usr/bin/env python3
"""对拍设备输出与 liboqs golden（SHAKE · MULTI_INST×BATCH_INST）。"""
from __future__ import annotations

import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
GEOM = {
    0: (16, 32, 64, 7856),
    1: (16, 32, 64, 17088),
    2: (24, 48, 96, 16224),
    3: (24, 48, 96, 35664),
    4: (32, 64, 128, 29792),
    5: (32, 64, 128, 49856),
}


def _flag_on(name: str) -> bool:
    v = os.environ.get(name, "0")
    return v not in ("0", "OFF", "off", "false", "FALSE", "")


def main() -> int:
    n_cores = int(os.environ.get("MULTI_INST", "1"))
    batch_k = int(os.environ.get("BATCH_INST", "1"))
    # leaf/xmss/sign auth shard：1 数据槽；MULTI_INST 只表示分片核数
    shard = (
        _flag_on("SLH_WOTS_LEAF_SHARD")
        or _flag_on("SLH_XMSS_AUTH_SHARD")
        or _flag_on("SLH_SIGN_AUTH_SHARD")
    )
    n_slots = batch_k if shard else (n_cores * batch_k)
    meta_slot = 32
    meta = (ROOT / "input/meta.bin").read_bytes()
    if len(meta) != meta_slot * n_slots:
        print(f"[FAIL] meta.bin size {len(meta)} want {meta_slot * n_slots}")
        return 1
    param_id, mode_id, _msg_len, _ = struct.unpack("<IIII", meta[:16])
    mode = {0: "keygen", 1: "wots", 2: "sign", 3: "verify"}[mode_id]
    n, pk_sz, sk_sz, sig_len = GEOM[param_id]

    if _flag_on("SLH_XMSS_AUTH_SHARD"):
        match = (ROOT / "output/auth_match.bin").read_bytes()
        if match != b"\x01":
            print(f"[FAIL] xmss auth shard match={match!r}")
            return 1
        print(f"[OK] xmss_auth_shard self-check ×1 (N={n_cores})")
        print(
            f"[SUCCESS] AscendC SHAKE xmss_auth_shard param_id={param_id} "
            f"MULTI_INST={n_cores} BATCH_INST={batch_k}"
        )
        return 0

    if mode in ("keygen", "wots"):
        got_pk = (ROOT / "output/pk.bin").read_bytes()
        exp_pk = (ROOT / "input/golden_pk.bin").read_bytes()
        got_sk = (ROOT / "output/sk.bin").read_bytes()
        exp_sk = (ROOT / "input/golden_sk.bin").read_bytes()
        if len(got_pk) != pk_sz * n_slots or len(exp_pk) != pk_sz * n_slots:
            print("[FAIL] pk size")
            return 1
        for i in range(n_slots):
            g = got_pk[i * pk_sz : (i + 1) * pk_sz]
            e = exp_pk[i * pk_sz : (i + 1) * pk_sz]
            if mode == "wots":
                if g[:n] != e[:n]:
                    print(f"[FAIL] wots pk slot{i}")
                    return 1
            else:
                gs = got_sk[i * sk_sz : (i + 1) * sk_sz]
                es = exp_sk[i * sk_sz : (i + 1) * sk_sz]
                if g != e or gs != es:
                    print(f"[FAIL] keygen pk/sk slot{i}")
                    return 1
        print(f"[OK] {mode} ×{n_slots}")
    elif mode == "sign":
        got = (ROOT / "output/sig.bin").read_bytes()
        exp = (ROOT / "input/golden_sig.bin").read_bytes()
        if len(got) != sig_len * n_slots or len(exp) != sig_len * n_slots:
            print(f"[FAIL] sign size got={len(got)} exp={len(exp)}")
            return 1
        for i in range(n_slots):
            g = got[i * sig_len : (i + 1) * sig_len]
            e = exp[i * sig_len : (i + 1) * sig_len]
            if g != e:
                print(f"[FAIL] sign slot{i}")
                for j, (a, b) in enumerate(zip(g, e)):
                    if a != b:
                        print(f"  first diff @{j}: {a:02x} vs {b:02x}")
                        break
                return 1
        print(f"[OK] sign {sig_len}B ×{n_slots} (N={n_cores} K={batch_k})")
    elif mode == "verify":
        got_path = ROOT / "output/ok.bin"
        if not got_path.is_file():
            got_path = ROOT / "output/verify.bin"
        got = got_path.read_bytes()
        exp = (ROOT / "input/golden_verify.bin").read_bytes()
        if len(got) != 4 * n_slots or len(exp) != 4 * n_slots:
            print("[FAIL] verify size")
            return 1
        for i in range(n_slots):
            gv = struct.unpack("<I", got[i * 4 : (i + 1) * 4])[0]
            ev = struct.unpack("<I", exp[i * 4 : (i + 1) * 4])[0]
            if gv != ev:
                print(f"[FAIL] verify slot{i} got={gv} exp={ev}")
                return 1
        label = "accept" if all(
            struct.unpack("<I", exp[i * 4 : (i + 1) * 4])[0] == 1 for i in range(n_slots)
        ) else "reject"
        print(f"[OK] verify {label} ×{n_slots}")
    print(
        f"[SUCCESS] AscendC SHAKE {mode} param_id={param_id} "
        f"MULTI_INST={n_cores} BATCH_INST={batch_k}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
