#!/usr/bin/env python3
"""ACVP Verify → 设备 I/O；MULTI_INST 复制；RUN_ITERS 同输入循环。

DSA_VERIFY_A_SHARD=1：单槽；MULTI_INST 仅表示 Â 分片核数。
"""
from __future__ import annotations

import argparse
import json
import os
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
REPO = ROOT.parents[5]
ACVP = REPO / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-sigVer-FIPS204/internalProjection.json"
HOST_VEC = REPO / "ascendc-tests/probe-f204-aiv-ntt-verify-host-44/vectors_verify_internal_44.txt"
PK_BYTES, SIG_BYTES = 1312, 2420
PARAM_SET = "ML-DSA-44"


def _flag_on(name: str) -> bool:
    v = os.environ.get(name, "")
    return v in ("1", "true", "ON", "on", "yes", "YES")


def _pick_mode(argv_mode):
    if argv_mode:
        return argv_mode
    return os.environ.get("VERIFY_TC", "accept").strip().lower()


def _write(pk, sig, msg, expect_ok, tg_id, tc_id, mode, slots, n, r, a_shard):
    if len(pk) != PK_BYTES or len(sig) != SIG_BYTES:
        print("FAIL: pk/sig size", file=sys.stderr)
        return 1
    mlen = len(msg)
    inp = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "pk.bin").write_bytes(pk * slots)
    (inp / "sig.bin").write_bytes(sig * slots)
    (inp / "msg.bin").write_bytes(msg * slots)
    (inp / "mlen.bin").write_bytes(struct.pack("<I", mlen) * slots)
    (inp / "expect_ok.bin").write_bytes(struct.pack("<I", expect_ok) * slots)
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
        "expect_ok": expect_ok,
        "total_verifies": slots * r,
    }
    (inp / "run_meta.json").write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
    print(
        f"gen_data: Verify-44 tg{tg_id} tcId={tc_id} mode={mode} expect_ok={expect_ok} "
        f"mlen={mlen} slots={slots} MULTI_INST={n} A_SHARD={int(a_shard)} RUN_ITERS={r}"
    )
    return 0


def _from_acvp(mode, slots, n, r, a_shard):
    if not ACVP.is_file():
        return None
    data = json.loads(ACVP.read_text(encoding="utf-8"))
    chosen = tg_id = None
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != PARAM_SET:
            continue
        if tg.get("signatureInterface") != "internal":
            continue
        if tg.get("externalMu") is True:
            continue
        for t in tg.get("tests", []):
            passed = bool(t.get("testPassed", False))
            tc = int(t.get("tcId", -1))
            if mode == "accept" and not passed:
                continue
            if mode == "reject" and passed:
                continue
            if mode not in ("accept", "reject"):
                try:
                    want = int(mode)
                except ValueError:
                    print(f"FAIL: bad VERIFY_TC={mode!r}", file=sys.stderr)
                    return 1
                if tc != want:
                    continue
            chosen = t
            tg_id = tg.get("tgId")
            break
        if chosen is not None:
            break
    if chosen is None:
        return None
    pk = bytes.fromhex(chosen["pk"])
    msg = bytes.fromhex(chosen["message"])
    sig = bytes.fromhex(chosen["signature"])
    passed = bool(chosen.get("testPassed", False))
    return _write(pk, sig, msg, 0 if passed else 1, tg_id, chosen.get("tcId"), mode, slots, n, r,
                  a_shard)


def _from_host(mode, slots, n, r, a_shard):
    if not HOST_VEC.is_file():
        print("NEED ACVP or host vectors", file=sys.stderr)
        return 2
    lines = HOST_VEC.read_text(encoding="utf-8").splitlines()
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        if not line.startswith("VEC "):
            i += 1
            continue
        parts = line.split()
        tg_id, tc_id, mlen, passed = int(parts[1]), int(parts[2]), int(parts[3]), int(parts[4])
        del mlen  # length taken from hex msg
        pk = bytes.fromhex(lines[i + 1].split(None, 1)[1].strip())
        msg = bytes.fromhex(lines[i + 2].split(None, 1)[1].strip())
        sig = bytes.fromhex(lines[i + 3].split(None, 1)[1].strip())
        i += 4
        if mode == "accept" and passed != 1:
            continue
        if mode == "reject" and passed != 0:
            continue
        if mode not in ("accept", "reject"):
            try:
                want = int(mode)
            except ValueError:
                return 1
            if tc_id != want:
                continue
        return _write(pk, sig, msg, 0 if passed == 1 else 1, tg_id, tc_id, mode, slots, n, r,
                      a_shard)
    print("FAIL: no host vector", file=sys.stderr)
    return 1


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    a_shard = _flag_on("DSA_VERIFY_A_SHARD")
    if not (1 <= n <= 64 and 1 <= r <= 100000):
        print("FAIL: MULTI_INST/RUN_ITERS", file=sys.stderr)
        return 2
    slots = 1 if a_shard else n
    if a_shard:
        r = 1
    if os.environ.get("DSA_VERIFY_EXT", "0") == "1":
        sys.path.insert(0, str(REPO / "scripts"))
        from mldsa_ext_fixture import write_verify_ext

        return write_verify_ext(ROOT, "44", slots, r)
    ap = argparse.ArgumentParser()
    ap.add_argument("--accept", action="store_true")
    ap.add_argument("--reject", action="store_true")
    ap.add_argument("--tc", type=int, default=None)
    args = ap.parse_args()
    mode = _pick_mode(None)
    if args.reject:
        mode = "reject"
    elif args.accept:
        mode = "accept"
    elif args.tc is not None:
        mode = str(args.tc)
    rc = _from_acvp(mode, slots, n, r, a_shard)
    if rc is None:
        print("WARN: ACVP miss; fallback host", file=sys.stderr)
        return _from_host(mode, slots, n, r, a_shard)
    return rc


if __name__ == "__main__":
    raise SystemExit(main())
