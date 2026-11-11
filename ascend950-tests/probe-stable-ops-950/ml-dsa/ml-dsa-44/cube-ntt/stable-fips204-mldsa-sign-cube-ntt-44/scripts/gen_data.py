#!/usr/bin/env python3
"""从 ACVP ML-DSA-sigGen 取 ML-DSA-44 internal·det 首向量（tg8），写设备输入与 golden。


写出（MULTI_INST=N 时算法输入/golden 各复制 N 份）：
  同种子×N → 各实例拒采路径一致，SyncAll 对齐。
"""
from __future__ import annotations

import hashlib
import json
import os
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
REPO = ROOT.parents[5]
ACVP = REPO / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-sigGen-FIPS204/internalProjection.json"

SK_BYTES = 2560
SIG_BYTES = 2420
RND_BYTES = 32
N = 256
Q = 8380417
K = 4
L = 4
MULTI_INST_MAX = 20





def main() -> int:
    n_inst = int(os.environ.get("MULTI_INST", "1"))
    if not (1 <= n_inst <= MULTI_INST_MAX):
        print(f"FAIL: MULTI_INST want 1..{MULTI_INST_MAX}", file=sys.stderr)
        return 1
    if not ACVP.is_file():
        print(f"NEED ACVP: {ACVP}", file=sys.stderr)
        return 2
    data = json.loads(ACVP.read_text(encoding="utf-8"))
    sk = msg = sig = None
    tg_id = tc_id = None
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != "ML-DSA-44":
            continue
        if tg.get("signatureInterface") != "internal":
            continue
        if tg.get("externalMu") is True:
            continue
        if not bool(tg.get("deterministic", False)):
            continue
        tests = tg.get("tests", [])
        if not tests:
            continue
        t = tests[0]
        sk = bytes.fromhex(t["sk"])
        msg = bytes.fromhex(t["message"])
        sig = bytes.fromhex(t["signature"])
        tg_id = tg.get("tgId")
        tc_id = t.get("tcId")
        break
    if sk is None or msg is None or sig is None:
        print("FAIL: no ML-DSA-44 internal det vector", file=sys.stderr)
        return 1
    if len(sk) != SK_BYTES or len(sig) != SIG_BYTES:
        print(f"FAIL: sk={len(sk)} sig={len(sig)}", file=sys.stderr)
        return 1

    rnd = bytes(RND_BYTES)  # deterministic → rnd=0
    mlen = len(msg)
    inp = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "sk.bin").write_bytes(sk * n_inst)
    (inp / "msg.bin").write_bytes(msg * n_inst)
    (inp / "rnd.bin").write_bytes(rnd * n_inst)
    (inp / "mlen.bin").write_bytes(struct.pack("<I", mlen) * n_inst)
    (inp / "sig_golden.bin").write_bytes(sig * n_inst)

    print(
        f"gen_data: ACVP tg{tg_id} tcId={tc_id} mlen={mlen} "
        f"sk={SK_BYTES * n_inst} sig_golden={SIG_BYTES * n_inst} rnd=0 "
        f" MULTI_INST={n_inst}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
