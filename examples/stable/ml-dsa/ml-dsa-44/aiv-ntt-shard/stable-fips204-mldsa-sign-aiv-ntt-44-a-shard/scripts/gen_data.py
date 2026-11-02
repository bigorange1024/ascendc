#!/usr/bin/env python3
"""ACVP → 设备输入；支持 MULTI_INST × RUN_ITERS 吞吐布局。

- RUN_ITERS=1（默认）：det rnd=0，写 sig_golden（正确性）
- RUN_ITERS>1：每实例每轮独立 rnd（可复现种子），不要求 ACVP golden 对拍末轮
- DSA_SIGN_A_SHARD=1：单槽；MULTI_INST 仅表示 Â 分片核数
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
PARAM_SET = "ML-DSA-44"


def _rnd_stream(seed: bytes, n: int) -> bytes:
    out = bytearray()
    ctr = 0
    while len(out) < n:
        out.extend(hashlib.shake_128(seed + ctr.to_bytes(4, "little")).digest(168))
        ctr += 1
    return bytes(out[:n])


def _flag_on(name: str) -> bool:
    v = os.environ.get(name, "")
    return v in ("1", "true", "ON", "on", "yes", "YES")


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    a_shard = _flag_on("DSA_SIGN_A_SHARD")
    if not (1 <= n <= 64):
        print(f"FAIL: MULTI_INST={n}", file=sys.stderr)
        return 2
    if not (1 <= r <= 100000):
        print(f"FAIL: RUN_ITERS={r}", file=sys.stderr)
        return 2
    slots = 1 if a_shard else n
    if a_shard:
        r = 1
    if os.environ.get("DSA_SIGN_EXT", "0") == "1":
        sys.path.insert(0, str(REPO / "scripts"))
        from mldsa_ext_fixture import write_sign_ext
        return write_sign_ext(ROOT, "44", slots, r)
    want_tc = os.environ.get("ACVP_TC_ID", "").strip()
    want_tc_id = int(want_tc) if want_tc else None
    if not ACVP.is_file():
        print(f"NEED ACVP: {ACVP}", file=sys.stderr)
        return 2
    data = json.loads(ACVP.read_text(encoding="utf-8"))
    sk = msg = sig = None
    tg_id = tc_id = None
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != PARAM_SET:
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
        chosen = None
        if want_tc_id is None:
            chosen = tests[0]
        else:
            for t in tests:
                if t.get("tcId") == want_tc_id:
                    chosen = t
                    break
        if chosen is None:
            continue
        sk = bytes.fromhex(chosen["sk"])
        msg = bytes.fromhex(chosen["message"])
        sig = bytes.fromhex(chosen["signature"])
        tg_id = tg.get("tgId")
        tc_id = chosen.get("tcId")
        break
    if sk is None or msg is None or sig is None:
        print(f"FAIL: no {PARAM_SET} internal det vector", file=sys.stderr)
        return 1
    if len(sk) != SK_BYTES or len(sig) != SIG_BYTES:
        print(f"FAIL: sk={len(sk)} sig={len(sig)}", file=sys.stderr)
        return 1

    mlen = len(msg)
    inp = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "sk.bin").write_bytes(sk * slots)
    (inp / "msg.bin").write_bytes(msg * slots)
    (inp / "mlen.bin").write_bytes(struct.pack("<I", mlen) * slots)

    if r == 1:
        rnd = bytes(RND_BYTES) * slots
        (inp / "rnd.bin").write_bytes(rnd)
        (inp / "sig_golden.bin").write_bytes(sig * slots)
        mode = "correctness"
    else:
        # 可复现：seed = sk[:16] || tc || n || r
        seed = sk[:16] + struct.pack("<III", int(tc_id or 0), slots, r)
        rnd = _rnd_stream(seed, RND_BYTES * slots * r)
        (inp / "rnd.bin").write_bytes(rnd)
        # 吞吐模式无 ACVP 末轮 golden；占位写首向量 det sig×slots 供目录完整
        (inp / "sig_golden.bin").write_bytes(sig * slots)
        mode = "throughput"

    meta = {
        "param": PARAM_SET,
        "tg": tg_id,
        "tc": tc_id,
        "mlen": mlen,
        "MULTI_INST": n,
        "slots": slots,
        "A_SHARD": int(a_shard),
        "RUN_ITERS": r,
        "mode": mode,
        "rnd_bytes": RND_BYTES * slots * r,
        "total_signs": slots * r,
    }
    (inp / "run_meta.json").write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
    print(
        f"gen_data: {PARAM_SET} tg{tg_id} tcId={tc_id} mlen={mlen} "
        f"slots={slots} MULTI_INST={n} A_SHARD={int(a_shard)} RUN_ITERS={r} "
        f"mode={mode} rnd_bytes={RND_BYTES * slots * r}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
