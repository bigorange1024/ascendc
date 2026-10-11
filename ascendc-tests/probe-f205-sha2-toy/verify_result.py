#!/usr/bin/env python3
# coding=utf-8
"""验收：device_pass + Host hashlib 对 golden_y。"""
from __future__ import annotations

import hashlib
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def load_meta() -> tuple[int, int, int]:
    return struct.unpack("<III", (ROOT / "input" / "meta.bin").read_bytes())


def main() -> int:
    rc = 0
    pass_path = ROOT / "output" / "device_pass.bin"
    if not pass_path.is_file():
        print("[FAIL] missing output/device_pass.bin")
        return 1
    device_pass = struct.unpack("<I", pass_path.read_bytes())[0]
    if device_pass != 1:
        print(f"[FAIL] device self-check device_pass={device_pass}")
        rc |= 1
    else:
        print("[SUCCESS] device self-check device_pass=1")

    batch, max_msg_len, out_len = load_meta()
    x = (ROOT / "input" / "x.bin").read_bytes()
    lengths = list(struct.unpack(f"<{batch}I", (ROOT / "input" / "lengths.bin").read_bytes()))
    golden = (ROOT / "output" / "golden_y.bin").read_bytes()

    manifest = json.loads((ROOT / "manifest.json").read_text(encoding="utf-8"))
    active = manifest.get("active", "")
    algo = "sha512" if active.startswith("sha512") else "sha256"

    got = bytearray()
    for i, ln in enumerate(lengths):
        msg = x[i * max_msg_len : i * max_msg_len + ln]
        if algo == "sha512":
            dig = hashlib.sha512(msg).digest()
        else:
            dig = hashlib.sha256(msg).digest()
        got.extend(dig[:out_len])

    if bytes(got) != golden:
        print(f"[FAIL] Host {algo} vs golden_y mismatch")
        rc |= 1
    else:
        print(f"[SUCCESS] Host {algo} vs golden_y max_abs_diff=0")

    if rc == 0:
        print("[verify] PASS")
    return rc


if __name__ == "__main__":
    sys.exit(main())
