#!/usr/bin/env python3
"""从 ACVP ML-DSA-44 首向量写出 seed / golden pk / sk。"""
from __future__ import annotations

import json
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
# scripts/ → 用例根 → … → 仓库根（与 aiv incubating KeyGen-44 同深 parents[5]）
REPO = ROOT.parents[5]
ACVP = REPO / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-keyGen-FIPS204/internalProjection.json"


def main() -> int:
    if not ACVP.is_file():
        print(f"NEED ACVP: {ACVP}", file=sys.stderr)
        return 2
    data = json.loads(ACVP.read_text())
    seed = pk = sk = None
    # ACVP 结构：testGroups[].tests[]；找 parameterSet=ML-DSA-44
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != "ML-DSA-44":
            continue
        for tc in tg.get("tests", []):
            seed = bytes.fromhex(tc["seed"])
            pk = bytes.fromhex(tc["pk"])
            sk = bytes.fromhex(tc["sk"])
            break
        if seed is not None:
            break
    if seed is None or len(seed) != 32 or len(pk) != 1312 or len(sk) != 2560:
        print("FAIL: parse ML-DSA-44 ACVP vector", file=sys.stderr)
        return 1
    inp = ROOT / "input"
    gold = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "seed.bin").write_bytes(seed)
    (gold / "pk_golden.bin").write_bytes(pk)
    (gold / "sk_golden.bin").write_bytes(sk)
    print(f"gen_data: ACVP ML-DSA-44 tc0 seed={seed.hex()[:16]}… pk={len(pk)} sk={len(sk)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
