#!/usr/bin/env python3
"""ACVP ML-DSA-87 KeyGen → seed/pk/sk；MULTI_INST=N 时复制 N 份拼接。"""
from __future__ import annotations

import json
import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
REPO = ROOT.parents[5]
ACVP = REPO / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-keyGen-FIPS204/internalProjection.json"


def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    if n < 1 or n > 64:
        print(f"FAIL: MULTI_INST={n}", file=sys.stderr)
        return 2
    if not ACVP.is_file():
        print(f"NEED ACVP: {ACVP}", file=sys.stderr)
        return 2
    data = json.loads(ACVP.read_text())
    seed = pk = sk = None
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != "ML-DSA-87":
            continue
        for tc in tg.get("tests", []):
            seed = bytes.fromhex(tc["seed"])
            pk = bytes.fromhex(tc["pk"])
            sk = bytes.fromhex(tc["sk"])
            break
        if seed is not None:
            break
    if seed is None or len(seed) != 32 or len(pk) != 2592 or len(sk) != 4896:
        print("FAIL: parse ML-DSA-87 ACVP vector", file=sys.stderr)
        return 1
    inp = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "seed.bin").write_bytes(seed * n)
    (inp / "pk_golden.bin").write_bytes(pk * n)
    (inp / "sk_golden.bin").write_bytes(sk * n)
    print(
        f"gen_data: ACVP ML-DSA-87 tc0 ×{n} seed={seed.hex()[:16]}… "
        f"pk={len(pk)}*{n} sk={len(sk)}*{n}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
