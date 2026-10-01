#!/usr/bin/env python3
"""从 ACVP ML-DSA-sigVer tg12（internal · externalMu=false）导出设备 I/O。

默认取首个 **accept**（testPassed=true）向量；
`VERIFY_TC=reject` / `--reject` 取首个 reject；
`VERIFY_TC=<tcId>` 按 tcId 选取。

写出：
  input/{pk,sig,msg,mlen}.bin
  input/expect_ok.bin  — 4B LE：0=accept，1=reject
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

PK_BYTES = 2592
SIG_BYTES = 4627


def _pick_mode(argv_mode: str | None) -> str:
    if argv_mode:
        return argv_mode
    env = os.environ.get("VERIFY_TC", "accept").strip().lower()
    return env


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    if not (1 <= n <= 64):
        print(f"FAIL: MULTI_INST={n}", file=sys.stderr)
        return 2
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--accept", action="store_true", help="首个 accept（默认）")
    ap.add_argument("--reject", action="store_true", help="首个 reject")
    ap.add_argument("--tc", type=int, default=None, help="按 ACVP tcId 选取")
    args = ap.parse_args()

    mode = _pick_mode(None)
    if args.reject:
        mode = "reject"
    elif args.accept:
        mode = "accept"
    elif args.tc is not None:
        mode = str(args.tc)
    else:
        # VERIFY_TC 可能是 accept/reject/数字
        pass

    if os.environ.get("DSA_VERIFY_EXT", "0") == "1":
        sys.path.insert(0, str(REPO / "scripts"))
        from mldsa_ext_fixture import write_verify_ext
        return write_verify_ext(ROOT, "87", n, r)

    if not ACVP.is_file():
        print(f"NEED ACVP: {ACVP}", file=sys.stderr)
        return 2

    data = json.loads(ACVP.read_text(encoding="utf-8"))
    chosen = None
    tg_id = None
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != "ML-DSA-87":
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
        print(f"FAIL: no vector for mode={mode!r}", file=sys.stderr)
        return 1

    pk = bytes.fromhex(chosen["pk"])
    msg = bytes.fromhex(chosen["message"])
    sig = bytes.fromhex(chosen["signature"])
    passed = bool(chosen.get("testPassed", False))
    tc_id = chosen.get("tcId")
    if len(pk) != PK_BYTES or len(sig) != SIG_BYTES:
        print(f"FAIL: pk={len(pk)} sig={len(sig)}", file=sys.stderr)
        return 1

    # expect_ok：0=accept，1=reject（与设备 ok.bin 约定一致）
    expect_ok = 0 if passed else 1
    mlen = len(msg)
    inp = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "pk.bin").write_bytes(pk * n)
    (inp / "sig.bin").write_bytes(sig * n)
    (inp / "msg.bin").write_bytes(msg * n)
    (inp / "mlen.bin").write_bytes((struct.pack("<I", mlen)) * n)
    (inp / "expect_ok.bin").write_bytes((struct.pack("<I", expect_ok)) * n)
    print(
        f"gen_data: ACVP tg{tg_id} tcId={tc_id} mode={mode} "
        f"passed={passed} expect_ok={expect_ok} mlen={mlen} "
        f"pk={len(pk)} sig={len(sig)} MULTI_INST={n} RUN_ITERS={r}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
