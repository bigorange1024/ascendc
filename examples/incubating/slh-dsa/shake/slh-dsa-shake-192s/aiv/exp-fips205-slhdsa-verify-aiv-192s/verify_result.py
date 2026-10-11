#!/usr/bin/env python3
"""对拍设备输出与 liboqs golden（SHAKE 六参数 · MULTI_INST）。"""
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


def main() -> int:
    n_inst = int(os.environ.get("MULTI_INST", "1"))
    meta_slot = 32
    meta = (ROOT / "input/meta.bin").read_bytes()
    if len(meta) != meta_slot * n_inst:
        print(f"[FAIL] meta.bin size {len(meta)} want {meta_slot * n_inst}")
        return 1
    param_id, mode_id, _msg_len, _ = struct.unpack("<IIII", meta[:16])
    mode = {0: "keygen", 1: "wots", 2: "sign", 3: "verify"}[mode_id]
    n, pk_sz, sk_sz, sig_len = GEOM[param_id]

    if mode in ("keygen", "wots"):
        got_pk = (ROOT / "output/pk.bin").read_bytes()
        exp_pk = (ROOT / "input/golden_pk.bin").read_bytes()
        got_sk = (ROOT / "output/sk.bin").read_bytes()
        exp_sk = (ROOT / "input/golden_sk.bin").read_bytes()
        if len(got_pk) != pk_sz * n_inst or len(exp_pk) != pk_sz * n_inst:
            print("[FAIL] pk size")
            return 1
        for i in range(n_inst):
            g = got_pk[i * pk_sz : (i + 1) * pk_sz]
            e = exp_pk[i * pk_sz : (i + 1) * pk_sz]
            if mode == "wots":
                if g[:n] != e[:n]:
                    print(f"[FAIL] wots pk inst{i}")
                    return 1
            else:
                gs = got_sk[i * sk_sz : (i + 1) * sk_sz]
                es = exp_sk[i * sk_sz : (i + 1) * sk_sz]
                if g != e or gs != es:
                    print(f"[FAIL] keygen pk/sk inst{i}")
                    return 1
        print(f"[OK] {mode} ×{n_inst}")
    elif mode == "sign":
        got = (ROOT / "output/sig.bin").read_bytes()
        exp = (ROOT / "input/golden_sig.bin").read_bytes()
        if len(got) != sig_len * n_inst or len(exp) != sig_len * n_inst:
            print(f"[FAIL] sign size got={len(got)} exp={len(exp)}")
            return 1
        for i in range(n_inst):
            g = got[i * sig_len : (i + 1) * sig_len]
            e = exp[i * sig_len : (i + 1) * sig_len]
            if g != e:
                print(f"[FAIL] sign inst{i}")
                for j, (a, b) in enumerate(zip(g, e)):
                    if a != b:
                        print(f"  first diff @{j}: {a:02x} vs {b:02x}")
                        break
                return 1
        print(f"[OK] sign {sig_len}B ×{n_inst}")
    elif mode == "verify":
        got = (ROOT / "output/verify.bin").read_bytes()
        exp = (ROOT / "input/golden_verify.bin").read_bytes()
        if len(got) != 4 * n_inst or len(exp) != 4 * n_inst:
            print("[FAIL] verify size")
            return 1
        for i in range(n_inst):
            gv = struct.unpack("<I", got[i * 4 : (i + 1) * 4])[0]
            ev = struct.unpack("<I", exp[i * 4 : (i + 1) * 4])[0]
            if gv != ev or gv != 1:
                print(f"[FAIL] verify inst{i} got={gv} exp={ev}")
                return 1
        print(f"[OK] verify accept ×{n_inst}")
    print(f"[SUCCESS] AscendC SHAKE {mode} param_id={param_id} MULTI_INST={n_inst}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
