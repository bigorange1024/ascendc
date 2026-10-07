#!/usr/bin/env python3
"""生成 KeyGen / WOTS / Sign / Verify 输入与 liboqs golden。"""
from __future__ import annotations

import os
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
REPO = ROOT.parents[1]
# 优先仓内 thirdparty；HiDevLab 常无 thirdparty → 回落到探针内 vendor_*（sync_paths 可推）
_SLH_TP = REPO / "thirdparty/liboqs/src/sig/slh_dsa/slh_dsa_c"
_OQS_TP = REPO / "thirdparty/liboqs/build/include"
_SLH_V = ROOT / "vendor_slh"
_OQS_V = ROOT / "vendor_oqs_inc"
if (_SLH_TP / "slh_dsa.c").is_file() and (_OQS_TP / "oqs").is_dir():
    SLH, OQS_INC = _SLH_TP, _OQS_TP
elif (_SLH_V / "slh_dsa.c").is_file() and (_OQS_V / "oqs").is_dir():
    SLH, OQS_INC = _SLH_V, _OQS_V
else:
    print(
        "[gen_data] FATAL: need thirdparty/liboqs SLH sources or probe vendor_slh+vendor_oqs_inc",
        file=sys.stderr,
    )
    raise SystemExit(3)

PARAM = os.environ.get("SLH_PARAM", "128f")
MODE = os.environ.get("SLH_MODE", "keygen")  # keygen|wots|sign|verify
MODES = {"keygen": 0, "wots": 1, "sign": 2, "verify": 3}
PARAM_ID = 0 if PARAM == "128s" else 1
SIG_LEN = 7856 if PARAM == "128s" else 17088

SEEDS = bytes((i * 17 + 3) & 0xFF for i in range(48))
MSG = bytes((0xA5 + i) & 0xFF for i in range(32))
ADDRND = bytes((0x5A + i) & 0xFF for i in range(16))


def build_golden() -> Path:
    out = ROOT / "build_objs" / "host_golden"
    out.parent.mkdir(parents=True, exist_ok=True)
    srcs = [
        ROOT / "host_golden.c",
        SLH / "slh_dsa.c",
        SLH / "slh_shake.c",
        SLH / "sha3_api.c",
        SLH / "sha3_f1600.c",
    ]
    subprocess.check_call(
        ["gcc", "-O2", "-std=c11", f"-I{SLH}", f"-I{OQS_INC}", "-o", str(out), *[str(s) for s in srcs]]
    )
    return out


def main() -> int:
    if PARAM not in ("128s", "128f") or MODE not in MODES:
        print(f"bad SLH_PARAM={PARAM} SLH_MODE={MODE}", file=sys.stderr)
        return 2
    mode_id = MODES[MODE]
    inp = ROOT / "input"
    outp = ROOT / "output"
    inp.mkdir(parents=True, exist_ok=True)
    outp.mkdir(parents=True, exist_ok=True)
    for p in inp.iterdir():
        if p.is_file():
            p.unlink()

    golden = build_golden()

    if MODE in ("keygen", "wots"):
        (inp / "seeds.bin").write_bytes(SEEDS)
        (inp / "meta.bin").write_bytes(struct.pack("<IIII", PARAM_ID, mode_id, 0, 0))
        subprocess.check_call([str(golden), PARAM, MODE], cwd=ROOT)
    elif MODE == "sign":
        # 先 keygen 得 sk
        (inp / "seeds.bin").write_bytes(SEEDS)
        subprocess.check_call([str(golden), PARAM, "keygen"], cwd=ROOT)
        sk = (inp / "golden_sk.bin").read_bytes()
        pk = (inp / "golden_pk.bin").read_bytes()
        (inp / "sk.bin").write_bytes(sk)
        (inp / "pk.bin").write_bytes(pk)
        (inp / "msg_addrnd.bin").write_bytes(MSG + ADDRND)
        (inp / "meta.bin").write_bytes(struct.pack("<IIII", PARAM_ID, mode_id, 32, 0))
        subprocess.check_call([str(golden), PARAM, "sign"], cwd=ROOT)
    elif MODE == "verify":
        (inp / "seeds.bin").write_bytes(SEEDS)
        subprocess.check_call([str(golden), PARAM, "keygen"], cwd=ROOT)
        sk = (inp / "golden_sk.bin").read_bytes()
        pk = (inp / "golden_pk.bin").read_bytes()
        (inp / "sk.bin").write_bytes(sk)
        (inp / "pk.bin").write_bytes(pk)
        (inp / "msg_addrnd.bin").write_bytes(MSG + ADDRND)
        subprocess.check_call([str(golden), PARAM, "sign"], cwd=ROOT)
        sig = (inp / "golden_sig.bin").read_bytes()
        assert len(sig) == SIG_LEN
        (inp / "sig.bin").write_bytes(sig)
        (inp / "msg.bin").write_bytes(MSG)
        (inp / "meta.bin").write_bytes(struct.pack("<IIII", PARAM_ID, mode_id, 32, 0))
        subprocess.check_call([str(golden), PARAM, "verify"], cwd=ROOT)

    print(f"[gen_data] SLH_PARAM={PARAM} SLH_MODE={MODE} ready")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
