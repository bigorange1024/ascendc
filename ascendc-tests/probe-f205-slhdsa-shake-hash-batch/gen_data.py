#!/usr/bin/env python3
"""E1 Bridge：构造 SLH 形参短消息 batch，golden=SHAKE256→n；并 emit toy_active_case.h。"""
from __future__ import annotations

import hashlib
import json
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "scripts"))
from emit_toy_active_case_h import emit_toy_active_case_h  # noqa: E402

N = 16  # SLH-DSA-SHAKE-128 n
OUT_LEN = N
# ShakeF 形参：pk_seed||ADRS||m1
MSG_LEN = N + 32 + N  # 64


def make_msg(i: int) -> bytes:
    pk_seed = bytes((0xA0 + (i % 16)) & 0xFF for _ in range(N))
    adrs = bytearray(32)
    adrs[0] = 0x00  # layer
    adrs[4] = 0x05  # type WOTS_PRF-ish
    adrs[28] = (i >> 8) & 0xFF
    adrs[29] = i & 0xFF
    m1 = bytes((0x10 + j + i) & 0xFF for j in range(N))
    return bytes(pk_seed) + bytes(adrs) + m1


def main() -> int:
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
        assert len(msg) == MSG_LEN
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

    emit_toy_active_case_h(cases, ROOT / "auto_gen" / "toy_active_case.h", ns="SlhHashBatchActive")
    manifest = {
        "active": case_name,
        "rate_bytes": 136,
        "batch": batch,
        "msg_len": MSG_LEN,
        "out_len": OUT_LEN,
        "probe": "E1-BRIDGE",
    }
    (ROOT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(f"[gen_data] SLH_BATCH={batch} msg_len={MSG_LEN} out_len={OUT_LEN} ready")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
