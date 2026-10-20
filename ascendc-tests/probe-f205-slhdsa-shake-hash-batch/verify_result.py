#!/usr/bin/env python3
# coding=utf-8
"""对拍：device_pass + Host golden（bridge: tiny_sha3/Python；wots: Python leaf0）。"""
from __future__ import annotations

import hashlib
import json
import os
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "scripts"))
from fors_leaves_golden import fors_leaf_pks  # noqa: E402
from wots_leaf0_golden import wots_pkgen_leaf0  # noqa: E402


def load_meta() -> tuple[int, int, int]:
    buf = (ROOT / "input" / "meta.bin").read_bytes()
    return struct.unpack("<III", buf)


def check_bytes(label: str, got: np.ndarray, ref: np.ndarray) -> int:
    if got.shape != ref.shape:
        print(f"[FAIL] {label} shape {got.shape} vs {ref.shape}")
        return 1
    diff = np.abs(got.astype(np.int16) - ref.astype(np.int16))
    mx = int(diff.max())
    if mx != 0:
        idx = int(diff.argmax())
        print(
            f"[FAIL] {label} max_abs_diff={mx} idx={idx} "
            f"got={int(got.reshape(-1)[idx])} ref={int(ref.reshape(-1)[idx])}"
        )
        return 1
    print(f"[SUCCESS] {label} max_abs_diff=0")
    return 0


def verify_device_pass() -> int:
    pass_path = ROOT / "output" / "device_pass.bin"
    if not pass_path.is_file():
        print("[FAIL] missing output/device_pass.bin")
        return 1
    device_pass = struct.unpack("<I", pass_path.read_bytes())[0]
    if device_pass != 1:
        print(f"[FAIL] device UB self-check device_pass={device_pass}")
        return 1
    print("[SUCCESS] device UB self-check device_pass=1")
    return 0


def tiny_sha3_batch() -> np.ndarray:
    import ctypes

    build_dir = ROOT / "build_ref"
    build_dir.mkdir(exist_ok=True)
    repo = ROOT.parent.parent
    sha3_root = repo / "thirdparty/tiny_sha3"
    so_path = build_dir / "libhost_shake256_ref.so"
    ref_c = ROOT / "host_shake256_ref.c"
    newest = max(ref_c.stat().st_mtime, (sha3_root / "sha3.c").stat().st_mtime)
    if not so_path.is_file() or so_path.stat().st_mtime < newest:
        subprocess.run(
            [
                "gcc",
                "-shared",
                "-fPIC",
                "-O2",
                f"-I{sha3_root}",
                str(ref_c),
                str(sha3_root / "sha3.c"),
                "-o",
                str(so_path),
            ],
            check=True,
        )
    batch, max_msg_len, out_len = load_meta()
    x = (ROOT / "input" / "x.bin").read_bytes()
    lengths = list(struct.unpack(f"<{batch}I", (ROOT / "input" / "lengths.bin").read_bytes()))
    y_size = batch * out_len
    lib = ctypes.CDLL(str(so_path))
    lib.host_shake256_batch.argtypes = [
        ctypes.c_void_p,
        ctypes.c_void_p,
        ctypes.c_void_p,
        ctypes.c_uint32,
        ctypes.c_uint32,
        ctypes.c_uint32,
    ]
    out = np.zeros(y_size, dtype=np.uint8)
    lib.host_shake256_batch(
        out.ctypes.data_as(ctypes.c_void_p),
        ctypes.c_char_p(x),
        (ctypes.c_uint32 * batch)(*lengths),
        ctypes.c_uint32(batch),
        ctypes.c_uint32(max_msg_len),
        ctypes.c_uint32(out_len),
    )
    return out


def verify_bridge() -> int:
    rc = verify_device_pass()
    batch, max_msg_len, out_len = load_meta()
    golden = np.fromfile(ROOT / "output" / "golden_y.bin", dtype=np.uint8)
    tiny = tiny_sha3_batch()
    rc |= check_bytes("Host tiny_sha3 vs Python golden_y", tiny, golden)
    x = (ROOT / "input" / "x.bin").read_bytes()
    lengths = list(struct.unpack(f"<{batch}I", (ROOT / "input" / "lengths.bin").read_bytes()))
    py = bytearray()
    for i in range(batch):
        msg = x[i * max_msg_len : i * max_msg_len + lengths[i]]
        py.extend(hashlib.shake_256(msg).digest(out_len))
    rc |= check_bytes("Host inline Python vs golden_y", np.frombuffer(bytes(py), dtype=np.uint8), golden)
    if rc == 0:
        print(f"[verify] PASS bridge batch={batch}")
    return rc


def verify_wots() -> int:
    rc = verify_device_pass()
    param = os.environ.get("SLH_PARAM", "128f")
    seed3 = bytes((i * 17 + 3) & 0xFF for i in range(48))
    expect = wots_pkgen_leaf0(seed3, param=param)
    # 优先 output/，回落 input/（SIM 后置清理/并发跑可能只留 input）
    got_path = ROOT / "output" / "golden_pk.bin"
    if not got_path.is_file():
        got_path = ROOT / "input" / "golden_pk.bin"
    if got_path.is_file():
        got = got_path.read_bytes()
        rc |= check_bytes(
            "gen_data golden_pk vs Python leaf0",
            np.frombuffer(got, dtype=np.uint8),
            np.frombuffer(expect, dtype=np.uint8),
        )
    else:
        print("[warn] golden_pk.bin missing on disk; device_pass already vs embedded golden")
    device_golden = ROOT.parent / "probe-f205-slhdsa-shake-device" / "input" / "golden_pk.bin"
    if device_golden.is_file() and len(device_golden.read_bytes()) >= 16:
        dg = device_golden.read_bytes()[:16]
        rc |= check_bytes(
            "Python leaf0 vs device-probe liboqs golden_pk",
            np.frombuffer(expect, dtype=np.uint8),
            np.frombuffer(dg, dtype=np.uint8),
        )
    if rc == 0:
        print(f"[verify] PASS wots_leaf0 param={param} pk={expect.hex()}")
    return rc


def verify_fors() -> int:
    rc = verify_device_pass()
    param = os.environ.get("SLH_PARAM", "128f")
    seed3 = bytes((i * 17 + 3) & 0xFF for i in range(48))
    expect = fors_leaf_pks(seed3, param=param)
    got_path = ROOT / "output" / "golden_leaves.bin"
    if not got_path.is_file():
        got_path = ROOT / "input" / "golden_leaves.bin"
    if got_path.is_file():
        got = got_path.read_bytes()
        rc |= check_bytes(
            "gen_data golden_leaves vs Python",
            np.frombuffer(got, dtype=np.uint8),
            np.frombuffer(expect, dtype=np.uint8),
        )
    else:
        print("[warn] golden_leaves.bin missing; device_pass already vs embedded golden")
    if rc == 0:
        print(f"[verify] PASS fors_leaves param={param} k_bytes={len(expect)} head={expect[:16].hex()}")
    return rc


def verify_sign_dispatch() -> int:
    rc = verify_device_pass()
    # 复用 WOTS / FORS 两边的 golden 字节核对
    os.environ.setdefault("SLH_PARAM", "128f")
    # 临时清 probe 以免 verify_wots/fors 递归；直接内联校验
    param = os.environ.get("SLH_PARAM", "128f")
    seed3 = bytes((i * 17 + 3) & 0xFF for i in range(48))
    expect_w = wots_pkgen_leaf0(seed3, param=param)
    expect_f = fors_leaf_pks(seed3, param=param)
    for label, path, expect in (
        ("wots golden_pk", ROOT / "output" / "golden_pk.bin", expect_w),
        ("fors golden_leaves", ROOT / "output" / "golden_leaves.bin", expect_f),
    ):
        p = path if path.is_file() else ROOT / "input" / path.name
        if p.is_file():
            rc |= check_bytes(
                f"sign_dispatch {label}",
                np.frombuffer(p.read_bytes(), dtype=np.uint8),
                np.frombuffer(expect, dtype=np.uint8),
            )
    if rc == 0:
        print(f"[verify] PASS sign_dispatch param={param}")
    return rc


def main() -> int:
    probe = os.environ.get("SLH_PROBE")
    if not probe and (ROOT / "manifest.json").is_file():
        probe = json.loads((ROOT / "manifest.json").read_text(encoding="utf-8")).get("probe", "bridge")
    probe = probe or "bridge"
    if probe in ("wots_leaf0", "wots_leaf0_shard", "wots_leaf0_shard_pk", "wots_ht_d_shard", "wots_xmss_auth_shard"):
        return verify_wots()
    if probe in ("fors_leaves", "fors_leaves_serial", "fors_leaves_oneshot", "fors_leaves_shard"):
        return verify_fors()
    if probe in ("sign_dispatch", "sign_dispatch_shard"):
        return verify_sign_dispatch()
    # bridge / bridge_oneshot
    return verify_bridge()


if __name__ == "__main__":
    sys.exit(main())
