#!/usr/bin/env python3
"""对拍设备输出与 golden。"""
from __future__ import annotations

import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def main() -> int:
    param_id, mode_id, msg_len, _ = struct.unpack("<IIII", (ROOT / "input/meta.bin").read_bytes()[:16])
    mode = {0: "keygen", 1: "wots", 2: "sign", 3: "verify"}[mode_id]
    sig_len = 17088 if param_id == 1 else 7856

    if mode in ("keygen", "wots"):
        got_pk = (ROOT / "output/pk.bin").read_bytes()
        exp_pk = (ROOT / "input/golden_pk.bin").read_bytes()
        got_sk = (ROOT / "output/sk.bin").read_bytes()
        exp_sk = (ROOT / "input/golden_sk.bin").read_bytes()
        if mode == "wots":
            if got_pk[:16] != exp_pk[:16]:
                print("[FAIL] wots pk")
                return 1
            print("[OK] wots pk")
        else:
            if got_pk != exp_pk or got_sk != exp_sk:
                print("[FAIL] keygen pk/sk")
                return 1
            print("[OK] keygen pk/sk")
    elif mode == "sign":
        got = (ROOT / "output/sig.bin").read_bytes()
        exp = (ROOT / "input/golden_sig.bin").read_bytes()
        if len(got) != sig_len or got != exp:
            print(f"[FAIL] sign len={len(got)} want={sig_len} match={got==exp}")
            if got != exp:
                for i, (a, b) in enumerate(zip(got, exp)):
                    if a != b:
                        print(f"  first diff @{i}: {a:02x} vs {b:02x}")
                        break
            return 1
        print(f"[OK] sign {sig_len}B")
    elif mode == "verify":
        got = struct.unpack("<I", (ROOT / "output/verify.bin").read_bytes())[0]
        exp = struct.unpack("<I", (ROOT / "input/golden_verify.bin").read_bytes())[0]
        if got != exp or got != 1:
            print(f"[FAIL] verify got={got} exp={exp}")
            return 1
        print("[OK] verify accept")
    print(f"[SUCCESS] AscendC {mode} param={param_id}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
