#!/usr/bin/env python3
"""ACVP KeyGen → seed/pk/sk；MULTI_INST×RUN_ITERS。R>1 时 seed 展开为 N×R。"""
from __future__ import annotations
import hashlib, json, os, pathlib, struct, sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
REPO = ROOT.parents[5]
ACVP = REPO / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-keyGen-FIPS204/internalProjection.json"
PK, SK, SEED = 2592, 4896, 32

def _rnd_stream(seed: bytes, n: int) -> bytes:
    out = bytearray(); ctr = 0
    while len(out) < n:
        out.extend(hashlib.shake_128(seed + ctr.to_bytes(4, "little")).digest(168)); ctr += 1
    return bytes(out[:n])

def main() -> int:
    n = int(os.environ.get("MULTI_INST", "1"))
    r = int(os.environ.get("RUN_ITERS", "1"))
    if not (1 <= n <= 64 and 1 <= r <= 100000):
        print("FAIL: MULTI_INST/RUN_ITERS", file=sys.stderr); return 2
    if os.environ.get("DSA_KG_EXT_SEED", "0") == "1":
        sys.path.insert(0, str(REPO / "scripts"))
        from mldsa_ext_fixture import write_keygen_ext
        return write_keygen_ext(ROOT, "87", n, r)
    if not ACVP.is_file():
        print(f"NEED ACVP: {ACVP}", file=sys.stderr); return 2
    data = json.loads(ACVP.read_text())
    seed = pk = sk = None
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != "ML-DSA-87":
            continue
        for tc in tg.get("tests", []):
            seed = bytes.fromhex(tc["seed"]); pk = bytes.fromhex(tc["pk"]); sk = bytes.fromhex(tc["sk"]); break
        if seed is not None: break
    if seed is None or len(seed) != SEED or len(pk) != PK or len(sk) != SK:
        print("FAIL: parse", file=sys.stderr); return 1
    inp = ROOT / "input"; inp.mkdir(parents=True, exist_ok=True)
    if r == 1:
        (inp / "seed.bin").write_bytes(seed * n); mode = "correctness"
    else:
        (inp / "seed.bin").write_bytes(_rnd_stream(seed, SEED * n * r)); mode = "throughput"
    (inp / "pk_golden.bin").write_bytes(pk * n)
    (inp / "sk_golden.bin").write_bytes(sk * n)
    print(f"gen_data: KeyGen-87 MULTI_INST={n} RUN_ITERS={r} mode={mode}")
    return 0
if __name__ == "__main__":
    raise SystemExit(main())
