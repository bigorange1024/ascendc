#!/usr/bin/env python3
"""SHA2 Bridge：FIPS 205 HashF 形参批用例 + golden。

权威 golden：**liboqs** `prm->h_f`（sha2_256_f）。
辅证：Host `hashlib.sha256` 同一公式必须与 liboqs 字节一致。

每条消息布局（与 SHAKE Bridge 对称，但哈希语义不同）：
  x = PK.seed[n] ‖ ADRS[32] ‖ M1[n]

设备侧：ADRSc(22) + state_seeded → Trunc_n(SHA-256(...)) = HashF。
"""
from __future__ import annotations

import hashlib
import json
import os
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
REPO = ROOT.parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from emit_active_case_h import emit_bridge_case_h  # noqa: E402

_SLH_TP = REPO / "thirdparty/liboqs/src/sig/slh_dsa/slh_dsa_c"
_OQS_TP = REPO / "thirdparty/liboqs/build/include"
if not (_SLH_TP / "slh_sha2.c").is_file() or not (_OQS_TP / "oqs").is_dir():
    print("[gen_data] FATAL: need thirdparty/liboqs built (slh_dsa_c + include)", file=sys.stderr)
    raise SystemExit(3)

PARAM_N = {
    "128s": 16,
    "128f": 16,
    "192s": 24,
    "192f": 24,
    "256s": 32,
    "256f": 32,
}
UNIFIED_BATCH = 35


def adrsc22(adrs: bytes) -> bytes:
    """FIPS 205 / liboqs：ADRS[3] ‖ ADRS[8..15] ‖ ADRS[19..31]。"""
    if len(adrs) != 32:
        raise ValueError("ADRS must be 32B")
    return bytes([adrs[3]]) + adrs[8:16] + adrs[19:32]


def hash_f_sha2_hashlib(pk_seed: bytes, adrs: bytes, m1: bytes, n: int) -> bytes:
    """Trunc_n(SHA-256(PK.seed ‖ toByte(0, 64-n) ‖ ADRSc ‖ M1))."""
    msg = pk_seed + bytes(64 - n) + adrsc22(adrs) + m1
    return hashlib.sha256(msg).digest()[:n]


def make_fields(i: int, n: int) -> tuple[bytes, bytes, bytes]:
    pk_seed = bytes((0xA0 + (i % 16)) & 0xFF for _ in range(n))
    adrs = bytearray(32)
    adrs[3] = 0x01  # layer low byte visible in ADRSc[0]
    adrs[16:20] = (5).to_bytes(4, "big")  # type
    adrs[28:32] = i.to_bytes(4, "big")  # hash address / tree index
    m1 = bytes((0x10 + j + i) & 0xFF for j in range(n))
    return bytes(pk_seed), bytes(adrs), m1


def build_liboqs_hashf() -> Path:
    out = ROOT / "build_objs" / "host_liboqs_hashf"
    out.parent.mkdir(parents=True, exist_ok=True)
    srcs = [
        ROOT / "host_liboqs_hashf.c",
        _SLH_TP / "slh_dsa.c",
        _SLH_TP / "slh_sha2.c",
        _SLH_TP / "sha2_256.c",
        _SLH_TP / "sha2_512.c",
    ]
    newest = max(p.stat().st_mtime for p in srcs)
    if out.is_file() and out.stat().st_mtime >= newest:
        return out
    subprocess.check_call(
        [
            "gcc",
            "-O2",
            "-std=c11",
            f"-I{_SLH_TP}",
            f"-I{_OQS_TP}",
            "-o",
            str(out),
            *[str(s) for s in srcs],
        ]
    )
    return out


def main() -> int:
    param = os.environ.get("SLH_PARAM", "128f")
    if param not in PARAM_N:
        print(f"bad SLH_PARAM={param}", file=sys.stderr)
        return 2
    n = PARAM_N[param]
    out_len = n
    msg_len = n + 32 + n

    batch = int(os.environ.get("SLH_BATCH", str(UNIFIED_BATCH)))
    if batch < 1 or batch > 64:
        print(f"bad SLH_BATCH={batch}", file=sys.stderr)
        return 2

    x = bytearray(batch * msg_len)
    lengths = []
    golden_hashlib = bytearray()
    for i in range(batch):
        pk_seed, adrs, m1 = make_fields(i, n)
        packed = pk_seed + adrs + m1
        assert len(packed) == msg_len
        x[i * msg_len : (i + 1) * msg_len] = packed
        lengths.append(msg_len)
        golden_hashlib.extend(hash_f_sha2_hashlib(pk_seed, adrs, m1, n))

    case_name = f"batch_{param}_{batch}"
    cases = ROOT / "cases" / case_name
    inp = ROOT / "input"
    outp = ROOT / "output"
    for d in (cases, inp, outp):
        d.mkdir(parents=True, exist_ok=True)

    meta = struct.pack("<III", batch, msg_len, out_len)
    (cases / "meta.bin").write_bytes(meta)
    (cases / "x.bin").write_bytes(bytes(x))
    with open(cases / "lengths.bin", "wb") as f:
        for v in lengths:
            f.write(struct.pack("<I", v))

    for fn in ("meta.bin", "x.bin", "lengths.bin"):
        (inp / fn).write_bytes((cases / fn).read_bytes())

    # liboqs 权威 golden（须在 input/ 已写好后调用）
    host = build_liboqs_hashf()
    subprocess.check_call([str(host), param, str(cases)], cwd=ROOT)
    golden_liboqs = (outp / "golden_y_liboqs.bin").read_bytes()
    if len(golden_liboqs) != batch * out_len:
        print("[gen_data] FATAL: liboqs golden size", file=sys.stderr)
        return 1
    if golden_liboqs != bytes(golden_hashlib):
        print("[gen_data] FATAL: hashlib HashF != liboqs h_f", file=sys.stderr)
        for i in range(batch):
            a = golden_hashlib[i * out_len : (i + 1) * out_len]
            b = golden_liboqs[i * out_len : (i + 1) * out_len]
            if a != b:
                print(f"  first mismatch batch[{i}]: hashlib={a.hex()} liboqs={b.hex()}", file=sys.stderr)
                break
        return 1
    print(f"[gen_data] hashlib == liboqs HashF batch={batch} n={n}")

    (cases / "golden_y.bin").write_bytes(golden_liboqs)
    (cases / "golden_y_liboqs.bin").write_bytes(golden_liboqs)
    (outp / "golden_y.bin").write_bytes(golden_liboqs)

    emit_bridge_case_h(cases, ROOT / "auto_gen" / "toy_active_case.h")
    probe = os.environ.get("SLH_PROBE", "bridge_oneshot")
    manifest = {
        "probe": probe,
        "param": param,
        "n": n,
        "active": case_name,
        "hash": "sha256-HashF",
        "golden": "liboqs-h_f",
        "batch": batch,
        "msg_len": msg_len,
        "out_len": out_len,
        "note": "x=pk_seed||ADRS||m1; golden=liboqs prm->h_f; hashlib cross-check",
    }
    (ROOT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(
        f"[gen_data] SHA2-HashF SLH_PARAM={param} n={n} SLH_BATCH={batch} "
        f"msg_len={msg_len} out_len={out_len} golden=liboqs"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
