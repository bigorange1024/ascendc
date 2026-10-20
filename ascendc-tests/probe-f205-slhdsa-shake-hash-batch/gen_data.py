#!/usr/bin/env python3
"""E1 Bridge / E2–E3 WOTS / E4 FORS leaves：构造用例并 emit toy_active_case.h。"""
from __future__ import annotations

import hashlib
import json
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "scripts"))
from emit_toy_active_case_h import (  # noqa: E402
    emit_bridge_case_h,
    emit_fors_case_h,
    emit_sign_dispatch_case_h,
    emit_wots_case_h,
)
from fors_leaves_golden import fors_leaf_pks, fors_params  # noqa: E402
from wots_leaf0_golden import wots_pkgen_leaf0, wots_pkgen_leaf0_chains  # noqa: E402

N = 16  # WOTS/FORS 128 路径仍用

# FIPS 205 SLH-DSA-SHAKE-* ：Bridge 形参只依赖 n（s/f 同 n）
PARAM_N = {
    "128s": 16,
    "128f": 16,
    "192s": 24,
    "192f": 24,
    "256s": 32,
    "256f": 32,
}
UNIFIED_BATCH = 35


def make_msg(i: int, n: int) -> bytes:
    pk_seed = bytes((0xA0 + (i % 16)) & 0xFF for _ in range(n))
    adrs = bytearray(32)
    adrs[0] = 0x00
    adrs[4] = 0x05
    adrs[28] = (i >> 8) & 0xFF
    adrs[29] = i & 0xFF
    m1 = bytes((0x10 + j + i) & 0xFF for j in range(n))
    return bytes(pk_seed) + bytes(adrs) + m1


def gen_bridge() -> int:
    param = os.environ.get("SLH_PARAM", "128f")
    if param not in PARAM_N:
        print(f"bad SLH_PARAM={param} (need {'|'.join(PARAM_N)})", file=sys.stderr)
        return 2
    n = PARAM_N[param]
    out_len = n
    msg_len = n + 32 + n

    batch = int(os.environ.get("SLH_BATCH", str(UNIFIED_BATCH)))
    if batch < 1 or batch > 64:
        print(f"bad SLH_BATCH={batch}", file=sys.stderr)
        return 2

    messages = [make_msg(i, n) for i in range(batch)]
    max_msg_len = msg_len
    x = bytearray(batch * max_msg_len)
    lengths = []
    golden = bytearray()
    for i, msg in enumerate(messages):
        x[i * max_msg_len : i * max_msg_len + msg_len] = msg
        lengths.append(msg_len)
        golden.extend(hashlib.shake_256(msg).digest(out_len))

    case_name = f"batch_{param}_{batch}"
    cases = ROOT / "cases" / case_name
    inp = ROOT / "input"
    outp = ROOT / "output"
    for d in (cases, inp, outp):
        d.mkdir(parents=True, exist_ok=True)

    meta = struct.pack("<III", batch, max_msg_len, out_len)
    (cases / "meta.bin").write_bytes(meta)
    (cases / "x.bin").write_bytes(bytes(x))
    with open(cases / "lengths.bin", "wb") as f:
        for v in lengths:
            f.write(struct.pack("<I", v))
    (cases / "golden_y.bin").write_bytes(bytes(golden))

    for fn in ("meta.bin", "x.bin", "lengths.bin"):
        (inp / fn).write_bytes((cases / fn).read_bytes())
    (outp / "golden_y.bin").write_bytes(bytes(golden))

    emit_bridge_case_h(cases, ROOT / "auto_gen" / "toy_active_case.h", ns="SlhHashBatchActive")
    probe = os.environ.get("SLH_PROBE", "bridge")
    manifest = {
        "probe": probe,
        "param": param,
        "n": n,
        "active": case_name,
        "rate_bytes": 136,
        "batch": batch,
        "msg_len": msg_len,
        "out_len": out_len,
    }
    (ROOT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(
        f"[gen_data] bridge SLH_PARAM={param} n={n} SLH_BATCH={batch} "
        f"msg_len={msg_len} out_len={out_len}"
    )
    return 0


def gen_wots() -> int:
    param = os.environ.get("SLH_PARAM", "128f")
    if param not in ("128f", "128s"):
        print(f"bad SLH_PARAM={param}", file=sys.stderr)
        return 2
    # 与 device 探针 SEEDS 对齐，便于对照
    seed3 = bytes((i * 17 + 3) & 0xFF for i in range(48))
    sk_seed = seed3[:N]
    pk_seed = seed3[2 * N : 3 * N]
    golden, chains = wots_pkgen_leaf0_chains(seed3, param=param)
    layer = (22 if param == "128f" else 7) - 1

    case_name = f"wots_leaf0_{param}"
    cases = ROOT / "cases" / case_name
    inp = ROOT / "input"
    outp = ROOT / "output"
    for d in (cases, inp, outp):
        d.mkdir(parents=True, exist_ok=True)

    (cases / "sk_seed.bin").write_bytes(sk_seed)
    (cases / "pk_seed.bin").write_bytes(pk_seed)
    (cases / "golden_pk.bin").write_bytes(golden)
    (cases / "golden_chains.bin").write_bytes(chains)
    (cases / "layer.bin").write_bytes(struct.pack("<I", layer))
    # host meta：占位 batch/max/out（WOTS 核自管 tiling）
    meta = struct.pack("<III", 35, 64, 16)
    (cases / "meta.bin").write_bytes(meta)

    for fn in ("sk_seed.bin", "pk_seed.bin", "golden_pk.bin", "golden_chains.bin", "layer.bin", "meta.bin"):
        (inp / fn).write_bytes((cases / fn).read_bytes())
    (outp / "golden_pk.bin").write_bytes(golden)
    (outp / "golden_y.bin").write_bytes(golden)  # verify_result 兼容

    emit_wots_case_h(cases, ROOT / "auto_gen" / "toy_active_case.h", ns="SlhWotsActive")
    manifest = {"probe": "wots_leaf0", "param": param, "layer": layer, "golden_pk_hex": golden.hex()}
    (ROOT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(f"[gen_data] wots_leaf0 SLH_PARAM={param} layer={layer} pk={golden.hex()}")
    return 0


def gen_fors() -> int:
    param = os.environ.get("SLH_PARAM", "128f")
    if param not in ("128f", "128s"):
        print(f"bad SLH_PARAM={param}", file=sys.stderr)
        return 2
    seed3 = bytes((i * 17 + 3) & 0xFF for i in range(48))
    sk_seed = seed3[:N]
    pk_seed = seed3[2 * N : 3 * N]
    leaves = fors_leaf_pks(seed3, param=param)
    trees, a = fors_params(param)

    case_name = f"fors_leaves_{param}"
    cases = ROOT / "cases" / case_name
    inp = ROOT / "input"
    outp = ROOT / "output"
    for d in (cases, inp, outp):
        d.mkdir(parents=True, exist_ok=True)

    (cases / "sk_seed.bin").write_bytes(sk_seed)
    (cases / "pk_seed.bin").write_bytes(pk_seed)
    (cases / "golden_leaves.bin").write_bytes(leaves)
    (cases / "fors_meta.bin").write_bytes(struct.pack("<II", trees, a))
    meta = struct.pack("<III", trees, 64, 16)
    (cases / "meta.bin").write_bytes(meta)

    for fn in ("sk_seed.bin", "pk_seed.bin", "golden_leaves.bin", "fors_meta.bin", "meta.bin"):
        (inp / fn).write_bytes((cases / fn).read_bytes())
    (outp / "golden_leaves.bin").write_bytes(leaves)
    (outp / "golden_y.bin").write_bytes(leaves)

    emit_fors_case_h(cases, ROOT / "auto_gen" / "toy_active_case.h", ns="SlhForsActive")
    probe = os.environ.get("SLH_PROBE", "fors_leaves")
    manifest = {
        "probe": probe,
        "param": param,
        "trees": trees,
        "a": a,
        "leaves_hex_head": leaves[:16].hex(),
    }
    (ROOT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(f"[gen_data] {probe} SLH_PARAM={param} k={trees} a={a} leaves0={leaves[:16].hex()}")
    return 0


def gen_sign_dispatch() -> int:
    """WOTS leaf0 + FORS leaves 同用例，供 E5 挂接砖。"""
    param = os.environ.get("SLH_PARAM", "128f")
    if param not in ("128f", "128s"):
        print(f"bad SLH_PARAM={param}", file=sys.stderr)
        return 2
    seed3 = bytes((i * 17 + 3) & 0xFF for i in range(48))
    sk_seed = seed3[:N]
    pk_seed = seed3[2 * N : 3 * N]
    wots_pk, wots_chains = wots_pkgen_leaf0_chains(seed3, param=param)
    leaves = fors_leaf_pks(seed3, param=param)
    trees, a = fors_params(param)
    layer = (22 if param == "128f" else 7) - 1
    probe = os.environ.get("SLH_PROBE", "sign_dispatch")

    case_name = f"sign_dispatch_{param}"
    cases = ROOT / "cases" / case_name
    inp = ROOT / "input"
    outp = ROOT / "output"
    for d in (cases, inp, outp):
        d.mkdir(parents=True, exist_ok=True)

    (cases / "sk_seed.bin").write_bytes(sk_seed)
    (cases / "pk_seed.bin").write_bytes(pk_seed)
    (cases / "golden_pk.bin").write_bytes(wots_pk)
    (cases / "golden_chains.bin").write_bytes(wots_chains)
    (cases / "golden_leaves.bin").write_bytes(leaves)
    (cases / "layer.bin").write_bytes(struct.pack("<I", layer))
    (cases / "fors_meta.bin").write_bytes(struct.pack("<II", trees, a))
    (cases / "meta.bin").write_bytes(struct.pack("<III", trees, 64, 16))

    for fn in (
        "sk_seed.bin",
        "pk_seed.bin",
        "golden_pk.bin",
        "golden_chains.bin",
        "golden_leaves.bin",
        "layer.bin",
        "fors_meta.bin",
        "meta.bin",
    ):
        (inp / fn).write_bytes((cases / fn).read_bytes())
    (outp / "golden_pk.bin").write_bytes(wots_pk)
    (outp / "golden_leaves.bin").write_bytes(leaves)
    (outp / "golden_y.bin").write_bytes(wots_pk + leaves)

    emit_sign_dispatch_case_h(cases, ROOT / "auto_gen" / "toy_active_case.h")
    manifest = {
        "probe": probe,
        "param": param,
        "wots_pk_hex": wots_pk.hex(),
        "trees": trees,
        "a": a,
        "leaves_hex_head": leaves[:16].hex(),
    }
    (ROOT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(
        f"[gen_data] {probe} SLH_PARAM={param} wots={wots_pk.hex()} "
        f"k={trees} leaves0={leaves[:16].hex()}"
    )
    return 0


def main() -> int:
    probe = os.environ.get("SLH_PROBE", "bridge")
    if probe in (
        "bridge",
        "bridge_oneshot",
        "bridge_oneshot_mb",
        "bridge_oneshot_shard",
        "bridge_process",
    ):
        return gen_bridge()
    if probe in ("wots_leaf0", "wots_leaf0_shard", "wots_leaf0_shard_pk", "wots_ht_d_shard", "wots_xmss_auth_shard"):
        return gen_wots()
    if probe in ("fors_leaves", "fors_leaves_serial", "fors_leaves_oneshot", "fors_leaves_shard"):
        return gen_fors()
    if probe in ("sign_dispatch", "sign_dispatch_shard"):
        return gen_sign_dispatch()
    print(
        f"bad SLH_PROBE={probe} "
        f"(bridge|bridge_oneshot|bridge_oneshot_mb|bridge_oneshot_shard|bridge_process|"
        f"wots_leaf0|wots_leaf0_shard|wots_leaf0_shard_pk|wots_ht_d_shard|wots_xmss_auth_shard|fors_leaves|fors_leaves_serial|"
        f"fors_leaves_oneshot|fors_leaves_shard|sign_dispatch|sign_dispatch_shard)",
        file=sys.stderr,
    )
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
