#!/usr/bin/env python3
"""从 ACVP ML-DSA-sigVer tg10（ML-DSA-65 · internal · externalMu=false）导出设备 I/O。

默认取首个 **accept**（testPassed=true）向量；
`VERIFY_TC=reject` / `--reject` 取首个 reject；
`VERIFY_TC=<tcId>` 按 tcId 选取。

额外：Host 预扩 Â（ρ←pk[0:32]）→ input/A_expand.bin（承 Sign cube：禁设备 ExpandA）。

写出（MULTI_INST=N 时各复制 N 份）：
  input/{pk,sig,msg,mlen}.bin
  input/expect_ok.bin  — 4B LE×N：0=accept，1=reject
  input/A_expand.bin   — 单份 Â（Host 灌入每实例 ver_ws）
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
REPO = ROOT.parents[5]
ACVP = REPO / "thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-sigVer-FIPS204/internalProjection.json"
HOST_VEC = REPO / "ascendc-tests/probe-f204-aiv-ntt-verify-host-65/vectors_verify_internal_65.txt"

PK_BYTES = 1952
SIG_BYTES = 3309
PARAM_SET = "ML-DSA-65"
N = 256
Q = 8380417
K = 6
L = 5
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
    out = bytearray()
    for row in range(K):
        for jj in range(L):
            nonce = (row << 8) + jj
            for c in poly_uniform(rho, nonce):
                out += struct.pack("<i", c)
    return bytes(out)


def _pick_mode(argv_mode: str | None) -> str:
    if argv_mode:
        return argv_mode
    env = os.environ.get("VERIFY_TC", "accept").strip().lower()
    return env


def _write_bins(
    pk: bytes, sig: bytes, msg: bytes, expect_ok: int, tg_id, tc_id, mode: str, n_inst: int
) -> int:
    if len(pk) != PK_BYTES or len(sig) != SIG_BYTES:
        print(f"FAIL: pk={len(pk)} sig={len(sig)} want {PK_BYTES}/{SIG_BYTES}", file=sys.stderr)
        return 1
    mlen = len(msg)
    inp = ROOT / "input"
    inp.mkdir(parents=True, exist_ok=True)
    (inp / "pk.bin").write_bytes(pk * n_inst)
    (inp / "sig.bin").write_bytes(sig * n_inst)
    (inp / "msg.bin").write_bytes(msg * n_inst)
    (inp / "mlen.bin").write_bytes(struct.pack("<I", mlen) * n_inst)
    (inp / "expect_ok.bin").write_bytes(struct.pack("<I", expect_ok) * n_inst)

    rho = pk[:32]
    a_bin = expand_a(rho)
    expect = K * L * N * 4
    if len(a_bin) != expect:
        print(f"FAIL: A_expand len={len(a_bin)} want={expect}", file=sys.stderr)
        return 1
    (inp / "A_expand.bin").write_bytes(a_bin)

    print(
        f"gen_data: ACVP tg{tg_id} tcId={tc_id} mode={mode} "
        f"passed={expect_ok == 0} expect_ok={expect_ok} mlen={mlen} "
        f"pk={PK_BYTES * n_inst} sig={SIG_BYTES * n_inst} A_expand={len(a_bin)} MULTI_INST={n_inst}"
    )
    return 0


def _from_acvp(mode: str, n_inst: int) -> int | None:
    if not ACVP.is_file():
        return None
    data = json.loads(ACVP.read_text(encoding="utf-8"))
    chosen = None
    tg_id = None
    for tg in data.get("testGroups", []):
        if tg.get("parameterSet") != PARAM_SET:
            continue
        if tg.get("signatureInterface") != "internal":
            continue
        if tg.get("externalMu") is True:
            continue
        for t in tg.get("tests", []):
            passed = bool(t.get("testPassed", False))
            tc = int(t.get("tcId", -1))
            if mode == "accept" and not passed:
                continue
            if mode == "reject" and passed:
                continue
            if mode not in ("accept", "reject"):
                try:
                    want = int(mode)
                except ValueError:
                    print(f"FAIL: bad VERIFY_TC={mode!r}", file=sys.stderr)
                    return 1
                if tc != want:
                    continue
            chosen = t
            tg_id = tg.get("tgId")
            break
        if chosen is not None:
            break
    if chosen is None:
        return None
    pk = bytes.fromhex(chosen["pk"])
    msg = bytes.fromhex(chosen["message"])
    sig = bytes.fromhex(chosen["signature"])
    passed = bool(chosen.get("testPassed", False))
    return _write_bins(pk, sig, msg, 0 if passed else 1, tg_id, chosen.get("tcId"), mode, n_inst)


def _from_host_vec(mode: str, n_inst: int) -> int:
    if not HOST_VEC.is_file():
        print(f"NEED ACVP or host vectors: {ACVP} / {HOST_VEC}", file=sys.stderr)
        return 2
    lines = HOST_VEC.read_text(encoding="utf-8").splitlines()
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        if not line.startswith("VEC "):
            i += 1
            continue
        parts = line.split()
        tg_id, tc_id, mlen, passed = int(parts[1]), int(parts[2]), int(parts[3]), int(parts[4])
        pk = bytes.fromhex(lines[i + 1].split(None, 1)[1].strip())
        msg = bytes.fromhex(lines[i + 2].split(None, 1)[1].strip())
        sig = bytes.fromhex(lines[i + 3].split(None, 1)[1].strip())
        i += 4
        if mode == "accept" and passed != 1:
            continue
        if mode == "reject" and passed != 0:
            continue
        if mode not in ("accept", "reject"):
            try:
                want = int(mode)
            except ValueError:
                print(f"FAIL: bad VERIFY_TC={mode!r}", file=sys.stderr)
                return 1
            if tc_id != want:
                continue
        expect_ok = 0 if passed == 1 else 1
        if len(msg) != mlen:
            print(f"FAIL: host vec mlen mismatch {len(msg)}!={mlen}", file=sys.stderr)
            return 1
        return _write_bins(pk, sig, msg, expect_ok, tg_id, tc_id, mode, n_inst)
    print(f"FAIL: no host vector for mode={mode!r}", file=sys.stderr)
    return 1


def main() -> int:
    n_inst = int(os.environ.get("MULTI_INST", "1"))
    if not (1 <= n_inst <= MULTI_INST_MAX):
        print(f"FAIL: MULTI_INST want 1..{MULTI_INST_MAX}", file=sys.stderr)
        return 2

    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--accept", action="store_true", help="首个 accept（默认）")
    ap.add_argument("--reject", action="store_true", help="首个 reject")
    ap.add_argument("--tc", type=int, default=None, help="按 ACVP tcId 选取")
    args = ap.parse_args()

    mode = _pick_mode(None)
    if args.reject:
        mode = "reject"
    elif args.accept:
        mode = "accept"
    elif args.tc is not None:
        mode = str(args.tc)

    rc = _from_acvp(mode, n_inst)
    if rc is None:
        print(f"WARN: ACVP miss for mode={mode!r}; fallback host vectors", file=sys.stderr)
        return _from_host_vec(mode, n_inst)
    return rc


if __name__ == "__main__":
    raise SystemExit(main())
