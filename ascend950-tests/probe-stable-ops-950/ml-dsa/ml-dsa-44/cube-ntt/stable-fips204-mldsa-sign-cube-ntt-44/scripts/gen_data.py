#!/usr/bin/env python3
"""从 ACVP ML-DSA-sigGen 取 ML-DSA-44 internal·det 首向量（tg8），写设备输入与 golden。

额外：Host 预扩 Â（ρ←sk[0:32]）→ input/A_expand.bin。

写出（MULTI_INST=N 时 sk/msg/rnd/mlen/sig_golden 各复制 N 份；A_expand 单份）：
  同种子×N → 各实例拒采路径一致，SyncAll 对齐。
"""
from __future__ import annotations

import hashlib
import json
import os
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
REPO = ROOT.parents[5]
ACVP = REPO / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-sigGen-FIPS204/internalProjection.json"

SK_BYTES = 2560
SIG_BYTES = 2420
RND_BYTES = 32
N = 256
Q = 8380417
K = 4
L = 4
MULTI_INST_MAX = 28  # Ascend950PR: 28 AIC


def rej_uniform(buf: bytes, want: int) -> list[int]:
    out: list[int] = []
    pos = 0
    while len(out) < want and pos + 3 <= len(buf):
        t = buf[pos] | (buf[pos + 1] << 8) | (buf[pos + 2] << 16)
        pos += 3
        t &= 0x7FFFFF
        if t < Q:
            out.append(t)
    return out


def poly_uniform(rho: bytes, nonce: int) -> list[int]:
    """FIPS 204 ExpandA column：SHAKE128(ρ‖nonce) → rej_uniform → N coeffs."""
    ext = rho + bytes((nonce & 0xFF, (nonce >> 8) & 0xFF))
    need = 168 * 8
    raw = hashlib.shake_128(ext).digest(need)
    coeffs: list[int] = []
    pos = 0
    while len(coeffs) < N:
        if pos + 168 > len(raw):
            need = len(raw) + 168 * 4
            raw = hashlib.shake_128(ext).digest(need)
        coeffs.extend(rej_uniform(raw[pos : pos + 168], N - len(coeffs)))
        pos += 168
    return coeffs[:N]


def expand_a(rho: bytes) -> bytes:
    """Â[k][ℓ] 行主序 int32 LE，与设备 kWsA 布局一致。"""
    out = bytearray()
    for row in range(K):
        for jj in range(L):
            nonce = (row << 8) + jj
            for c in poly_uniform(rho, nonce):
                out += struct.pack("<i", c)
    return bytes(out)


def main() -> int:
    n_inst = int(os.environ.get("MULTI_INST", "1"))
    if not (1 <= n_inst <= MULTI_INST_MAX):
        print(f"FAIL: MULTI_INST want 1..{MULTI_INST_MAX}", file=sys.stderr)
        return 1
    if not ACVP.is_file():
        print(f"NEED ACVP: {ACVP}", file=sys.stderr)
        return 2
    data = json.loads(ACVP.read_text(encoding="utf-8"))
    sk = msg = sig = None
    tg_id = tc_id = None
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != "ML-DSA-44":
            continue
        if tg.get("signatureInterface") != "internal":
            continue
        if tg.get("externalMu") is True:
            continue
        if not bool(tg.get("deterministic", False)):
            continue
        tests = tg.get("tests", [])
        if not tests:
            continue
        t = tests[0]
        sk = bytes.fromhex(t["sk"])
        msg = bytes.fromhex(t["message"])
        sig = bytes.fromhex(t["signature"])
        tg_id = tg.get("tgId")
        tc_id = t.get("tcId")
        break
    if sk is None or msg is None or sig is None:
        print("FAIL: no ML-DSA-44 internal det vector", file=sys.stderr)
        return 1
    if len(sk) != SK_BYTES or len(sig) != SIG_BYTES:
        print(f"FAIL: sk={len(sk)} sig={len(sig)}", file=sys.stderr)
        return 1

    rnd = bytes(RND_BYTES)  # deterministic → rnd=0
    mlen = len(msg)
    inp = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "sk.bin").write_bytes(sk * n_inst)
    (inp / "msg.bin").write_bytes(msg * n_inst)
    (inp / "rnd.bin").write_bytes(rnd * n_inst)
    (inp / "mlen.bin").write_bytes(struct.pack("<I", mlen) * n_inst)
    (inp / "sig_golden.bin").write_bytes(sig * n_inst)

    rho = sk[:32]
    a_bin = expand_a(rho)
    expect = K * L * N * 4
    if len(a_bin) != expect:
        print(f"FAIL: A_expand len={len(a_bin)} want={expect}", file=sys.stderr)
        return 1
    (inp / "A_expand.bin").write_bytes(a_bin)

    print(
        f"gen_data: ACVP tg{tg_id} tcId={tc_id} mlen={mlen} "
        f"sk={SK_BYTES * n_inst} sig_golden={SIG_BYTES * n_inst} rnd=0 "
        f"A_expand={len(a_bin)} MULTI_INST={n_inst}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
