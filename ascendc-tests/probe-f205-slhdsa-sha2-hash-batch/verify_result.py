#!/usr/bin/env python3
"""对拍：device_pass + Host hashlib HashF + liboqs golden。"""
from __future__ import annotations

import hashlib
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def adrsc22(adrs: bytes) -> bytes:
    return bytes([adrs[3]]) + adrs[8:16] + adrs[19:32]


def hash_f_sha2(pk_seed: bytes, adrs: bytes, m1: bytes, n: int) -> bytes:
    msg = pk_seed + bytes(64 - n) + adrsc22(adrs) + m1
    return hashlib.sha256(msg).digest()[:n]


def main() -> int:
    pass_path = ROOT / "output" / "device_pass.bin"
    if not pass_path.is_file():
        print("[FAIL] missing output/device_pass.bin")
        return 1
    device_pass = struct.unpack("<I", pass_path.read_bytes())[0]
    if device_pass != 1:
        print(f"[FAIL] device self-check device_pass={device_pass}")
        return 1
    print("[SUCCESS] device self-check device_pass=1")

    batch, max_msg_len, out_len = struct.unpack("<III", (ROOT / "input" / "meta.bin").read_bytes())
    n = out_len
    x = (ROOT / "input" / "x.bin").read_bytes()
    lengths = list(struct.unpack(f"<{batch}I", (ROOT / "input" / "lengths.bin").read_bytes()))
    golden = (ROOT / "output" / "golden_y.bin").read_bytes()
    if len(golden) != batch * out_len:
        print("[FAIL] golden size")
        return 1

    liboqs_path = ROOT / "output" / "golden_y_liboqs.bin"
    if not liboqs_path.is_file():
        # 回落 cases/
        manifest = {}
        if (ROOT / "manifest.json").is_file():
            manifest = json.loads((ROOT / "manifest.json").read_text(encoding="utf-8"))
        active = manifest.get("active")
        if active:
            liboqs_path = ROOT / "cases" / active / "golden_y_liboqs.bin"
    if not liboqs_path.is_file():
        print("[FAIL] missing golden_y_liboqs.bin (gen_data must build liboqs HashF)")
        return 1
    golden_liboqs = liboqs_path.read_bytes()
    if golden_liboqs != golden:
        print("[FAIL] golden_y.bin != liboqs golden_y_liboqs.bin")
        return 1
    print(f"[SUCCESS] golden_y == liboqs h_f batch={batch} n={n}")

    py = bytearray()
    for i in range(batch):
        row = x[i * max_msg_len : i * max_msg_len + lengths[i]]
        pk_seed = row[:n]
        adrs = row[n : n + 32]
        m1 = row[n + 32 : n + 32 + n]
        dig = hash_f_sha2(pk_seed, adrs, m1, n)
        py.extend(dig)
        if dig != golden[i * out_len : (i + 1) * out_len]:
            print(f"[FAIL] hashlib vs liboqs/golden @batch[{i}]")
            return 1

    if bytes(py) != golden:
        print("[FAIL] aggregate hashlib mismatch")
        return 1
    print(f"[SUCCESS] Host hashlib HashF == liboqs/golden batch={batch} n={n}")

    manifest = {}
    if (ROOT / "manifest.json").is_file():
        manifest = json.loads((ROOT / "manifest.json").read_text(encoding="utf-8"))
    print(
        f"[verify] PASS SHA2 Bridge-OneShot param={manifest.get('param', '?')} "
        f"batch={batch} vs=liboqs+hashlib"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
