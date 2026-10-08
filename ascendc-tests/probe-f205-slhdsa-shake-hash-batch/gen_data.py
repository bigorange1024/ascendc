#!/usr/bin/env python3
"""E1 Bridge / E2–E3 WOTS leaf0：构造用例并 emit toy_active_case.h。"""
from __future__ import annotations

import hashlib
import json
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "scripts"))
from emit_toy_active_case_h import emit_bridge_case_h, emit_wots_case_h  # noqa: E402
from wots_leaf0_golden import wots_pkgen_leaf0  # noqa: E402

N = 16
OUT_LEN = N
MSG_LEN = N + 32 + N  # 64


def make_msg(i: int) -> bytes:
    pk_seed = bytes((0xA0 + (i % 16)) & 0xFF for _ in range(N))
    adrs = bytearray(32)
    adrs[0] = 0x00
    adrs[4] = 0x05
    adrs[28] = (i >> 8) & 0xFF
    adrs[29] = i & 0xFF
    m1 = bytes((0x10 + j + i) & 0xFF for j in range(N))
    return bytes(pk_seed) + bytes(adrs) + m1


def gen_bridge() -> int:
    batch = int(os.environ.get("SLH_BATCH", "35"))
    if batch < 1 or batch > 64:
        print(f"bad SLH_BATCH={batch}", file=sys.stderr)
        return 2

    messages = [make_msg(i) for i in range(batch)]
    max_msg_len = MSG_LEN
    x = bytearray(batch * max_msg_len)
    lengths = []
    golden = bytearray()
    for i, msg in enumerate(messages):
        x[i * max_msg_len : i * max_msg_len + MSG_LEN] = msg
        lengths.append(MSG_LEN)
        golden.extend(hashlib.shake_256(msg).digest(OUT_LEN))

    case_name = f"batch_{batch}"
    cases = ROOT / "cases" / case_name
    inp = ROOT / "input"
    outp = ROOT / "output"
    for d in (cases, inp, outp):
        d.mkdir(parents=True, exist_ok=True)

    meta = struct.pack("<III", batch, max_msg_len, OUT_LEN)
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
    manifest = {
        "probe": "bridge",
        "active": case_name,
        "rate_bytes": 136,
        "batch": batch,
        "msg_len": MSG_LEN,
        "out_len": OUT_LEN,
    }
    (ROOT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(f"[gen_data] bridge SLH_BATCH={batch} msg_len={MSG_LEN} out_len={OUT_LEN}")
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
    golden = wots_pkgen_leaf0(seed3, param=param)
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
    (cases / "layer.bin").write_bytes(struct.pack("<I", layer))
    # host meta：占位 batch/max/out（WOTS 核自管 tiling）
    meta = struct.pack("<III", 35, 64, 16)
    (cases / "meta.bin").write_bytes(meta)

    for fn in ("sk_seed.bin", "pk_seed.bin", "golden_pk.bin", "layer.bin", "meta.bin"):
        (inp / fn).write_bytes((cases / fn).read_bytes())
    (outp / "golden_pk.bin").write_bytes(golden)
    (outp / "golden_y.bin").write_bytes(golden)  # verify_result 兼容

    emit_wots_case_h(cases, ROOT / "auto_gen" / "toy_active_case.h", ns="SlhWotsActive")
    manifest = {"probe": "wots_leaf0", "param": param, "layer": layer, "golden_pk_hex": golden.hex()}
    (ROOT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(f"[gen_data] wots_leaf0 SLH_PARAM={param} layer={layer} pk={golden.hex()}")
    return 0


def main() -> int:
    probe = os.environ.get("SLH_PROBE", "bridge")
    if probe == "bridge":
        return gen_bridge()
    if probe == "wots_leaf0":
        return gen_wots()
    print(f"bad SLH_PROBE={probe} (bridge|wots_leaf0)", file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
