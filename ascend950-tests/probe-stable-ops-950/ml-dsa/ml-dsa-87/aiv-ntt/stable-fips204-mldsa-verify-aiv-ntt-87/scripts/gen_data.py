#!/usr/bin/env python3
"""ACVP Verify → 设备 I/O；MULTI_INST 复制；RUN_ITERS 同输入循环（ML-DSA-87）。"""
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
PK_BYTES, SIG_BYTES = 2592, 4627
PARAM_SET = "ML-DSA-87"


def _pick_mode(argv_mode):
    if argv_mode:
        return argv_mode
    return os.environ.get("VERIFY_TC", "accept").strip().lower()


def _write(pk, sig, msg, expect_ok, tg_id, tc_id, mode, n, r):
    if len(pk) != PK_BYTES or len(sig) != SIG_BYTES:
        print("FAIL: pk/sig size", file=sys.stderr)
        return 1
    mlen = len(msg)
    inp = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "pk.bin").write_bytes(pk * n)
    (inp / "sig.bin").write_bytes(sig * n)
    (inp / "msg.bin").write_bytes(msg * n)
    (inp / "mlen.bin").write_bytes(struct.pack("<I", mlen) * n)
    (inp / "expect_ok.bin").write_bytes(struct.pack("<I", expect_ok) * n)
    print(
        f"gen_data: Verify-87 tg{tg_id} tcId={tc_id} mode={mode} "
        f"expect_ok={expect_ok} mlen={mlen} MULTI_INST={n} RUN_ITERS={r}"
    )
    return 0


def _from_acvp(mode, n, r):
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
    return _write(pk, sig, msg, 0 if passed else 1, tg_id, chosen.get("tcId"), mode, n, r)


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    if not (1 <= n <= 64 and 1 <= r <= 100000):
        print("FAIL: MULTI_INST/RUN_ITERS", file=sys.stderr)
        return 2
    if os.environ.get("DSA_VERIFY_EXT", "0") == "1":
        sys.path.insert(0, str(REPO / "scripts"))
        from mldsa_ext_fixture import write_verify_ext

        return write_verify_ext(ROOT, "87", n, r)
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
    rc = _from_acvp(mode, n, r)
    if rc is None:
        print(f"FAIL: no ACVP vector for mode={mode!r}", file=sys.stderr)
        return 1
    return rc


if __name__ == "__main__":
    raise SystemExit(main())
