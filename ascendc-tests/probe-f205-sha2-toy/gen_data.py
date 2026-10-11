#!/usr/bin/env python3
# coding=utf-8
"""SHA2 toy golden：hashlib.sha256 / sha512；按 SHA2_CASE 选中用例并生成设备头。"""
from __future__ import annotations

import hashlib
import json
import os
import struct
import sys
from pathlib import Path


def write_case(
    name: str,
    messages: list[bytes],
    out_len: int,
    root: Path,
    *,
    algo: str = "sha256",
    extra: dict | None = None,
) -> dict:
    batch = len(messages)
    max_msg_len = max((len(m) for m in messages), default=0)
    if max_msg_len == 0:
        max_msg_len = 1

    x = bytearray(batch * max_msg_len)
    lengths = []
    golden = bytearray()
    for i, msg in enumerate(messages):
        x[i * max_msg_len : i * max_msg_len + len(msg)] = msg
        lengths.append(len(msg))
        if algo == "sha256":
            dig = hashlib.sha256(msg).digest()
        elif algo == "sha512":
            dig = hashlib.sha512(msg).digest()
        else:
            raise SystemExit(f"unknown algo {algo}")
        golden.extend(dig[:out_len])

    case_dir = root / name
    case_dir.mkdir(parents=True, exist_ok=True)
    (case_dir / "x.bin").write_bytes(bytes(x))
    with open(case_dir / "lengths.bin", "wb") as f:
        for v in lengths:
            f.write(struct.pack("<I", v))
    (case_dir / "golden_y.bin").write_bytes(bytes(golden))
    (case_dir / "meta.bin").write_bytes(struct.pack("<III", batch, max_msg_len, out_len))
    if extra:
        (case_dir / "extra.json").write_text(json.dumps(extra), encoding="utf-8")
    elif (case_dir / "extra.json").exists():
        (case_dir / "extra.json").unlink()

    return {
        "name": name,
        "batch": batch,
        "maxMsgLen": max_msg_len,
        "outLen": out_len,
        "algo": algo,
        "lengths": lengths,
        "extra": extra or {},
    }


def make_seed_rest() -> tuple[bytes, dict]:
    """PK.seed(16) ‖ zeros(48) ‖ rest(38) —— S1 state_seeded 形参。"""
    pk = bytes(range(16))
    rest = bytes([(i * 7) & 0xFF for i in range(38)])
    full = pk + bytes(48) + rest
    return full, {"pkSeedLen": 16, "restOff": 64}


def make_batch35(msg_len: int = 32) -> list[bytes]:
    msgs = []
    for i in range(35):
        msgs.append(bytes(((i + 1) * (j + 3) + j) & 0xFF for j in range(msg_len)))
    return msgs


def default_case_for_mode(mode: str) -> str:
    m = mode.lower()
    if m == "s1":
        return "seed_rest"
    if m in ("mb4", "mb8"):
        return "batch32_short"
    if m in ("b0", "pi", "aiv"):
        return "batch35_short"
    if m == "h512":
        return "sha512_abc"
    return "short_abc"


def main() -> None:
    out = Path(__file__).resolve().parent
    cases_root = out / "cases"
    cases = []

    cases.append(write_case("short_abc", [b"abc"], 32, cases_root))
    cases.append(write_case("short_55", [bytes(range(55))], 32, cases_root))
    seed_msg, seed_extra = make_seed_rest()
    cases.append(write_case("seed_rest", [seed_msg], 32, cases_root, extra=seed_extra))
    cases.append(write_case("batch35_short", make_batch35(32), 32, cases_root))
    cases.append(write_case("batch32_short", make_batch35(32)[:32], 32, cases_root))
    cases.append(write_case("batch8_short", make_batch35(32)[:8], 32, cases_root))
    cases.append(write_case("sha512_abc", [b"abc"], 64, cases_root, algo="sha512"))
    cases.append(write_case("sha512_short", [bytes(range(100))], 64, cases_root, algo="sha512"))

    mode = os.environ.get("SHA2_MODE", "s0")
    active = os.environ.get("SHA2_CASE", default_case_for_mode(mode))
    active_dir = cases_root / active
    if not active_dir.is_dir():
        raise SystemExit(f"unknown SHA2_CASE={active}")

    input_dir = out / "input"
    output_dir = out / "output"
    input_dir.mkdir(exist_ok=True)
    output_dir.mkdir(exist_ok=True)
    for fn in ("meta.bin", "x.bin", "lengths.bin"):
        (input_dir / fn).write_bytes((active_dir / fn).read_bytes())
    (output_dir / "golden_y.bin").write_bytes((active_dir / "golden_y.bin").read_bytes())

    manifest = {"active": active, "mode": mode, "cases": cases}
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")

    sys.path.insert(0, str(out / "scripts"))
    from emit_toy_active_case_h import emit_toy_active_case_h  # noqa: E402

    emit_toy_active_case_h(active_dir, out / "auto_gen" / "toy_active_case.h", ns="Sha2ToyActive")
    print(f"[gen_data] SHA2_MODE={mode} SHA2_CASE={active}")
    print("[gen_data] wrote auto_gen/toy_active_case.h + input/ + golden_y.bin")


if __name__ == "__main__":
    main()
