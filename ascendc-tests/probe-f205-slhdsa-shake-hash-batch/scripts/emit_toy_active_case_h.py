#!/usr/bin/env python3
# coding=utf-8
"""由 cases/<active>/ 生成 auto_gen/toy_active_case.h。"""
from __future__ import annotations

import struct
from pathlib import Path


def _bytes_array(name: str, data: bytes) -> list[str]:
    return [
        f"constexpr uint8_t {name}[{len(data)}] = {{",
        ", ".join(f"0x{b:02x}U" for b in data),
        "};",
    ]


def emit_bridge_case_h(case_dir: Path, out_h: Path, ns: str = "SlhHashBatchActive") -> None:
    meta = struct.unpack("<III", (case_dir / "meta.bin").read_bytes())
    batch, max_msg_len, out_len = meta
    x = (case_dir / "x.bin").read_bytes()
    lengths = list(struct.unpack(f"<{batch}I", (case_dir / "lengths.bin").read_bytes()))
    golden = (case_dir / "golden_y.bin").read_bytes()
    y_bytes = batch * out_len
    if len(x) != batch * max_msg_len:
        raise SystemExit("x.bin size mismatch")
    if len(golden) != y_bytes:
        raise SystemExit("golden_y.bin size mismatch")

    out_h.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "#pragma once",
        "#include <cstdint>",
        "",
        f"namespace {ns} {{",
        "",
        "constexpr uint32_t kProbeKind = 0U;  // bridge",
        f"constexpr uint32_t kBatch = {batch}U;",
        f"constexpr uint32_t kMaxMsgLen = {max_msg_len}U;",
        f"constexpr uint32_t kOutLen = {out_len}U;",
        f"constexpr uint32_t kYBytes = {y_bytes}U;",
        f"constexpr uint32_t kXBytes = {len(x)}U;",
        "",
        f"constexpr uint32_t kLengths[{batch}] = {{",
        ", ".join(f"{v}U" for v in lengths),
        "};",
        "",
        *_bytes_array("kX", x),
        "",
        *_bytes_array("kGoldenY", golden),
        "",
        f"}}  // namespace {ns}",
        "",
    ]
    out_h.write_text("\n".join(lines), encoding="utf-8")


def emit_wots_case_h(case_dir: Path, out_h: Path, ns: str = "SlhWotsActive") -> None:
    sk = (case_dir / "sk_seed.bin").read_bytes()
    pk = (case_dir / "pk_seed.bin").read_bytes()
    golden = (case_dir / "golden_pk.bin").read_bytes()
    layer = struct.unpack("<I", (case_dir / "layer.bin").read_bytes())[0]
    if len(sk) != 16 or len(pk) != 16 or len(golden) != 16:
        raise SystemExit("wots seed/golden size mismatch")
    chains_path = case_dir / "golden_chains.bin"
    chains = chains_path.read_bytes() if chains_path.is_file() else b""

    out_h.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "#pragma once",
        "#include <cstdint>",
        "",
        f"namespace {ns} {{",
        "",
        "constexpr uint32_t kProbeKind = 1U;  // wots_leaf0",
        f"constexpr uint32_t kLayer = {layer}U;",
        "",
        *_bytes_array("kSkSeed", sk),
        "",
        *_bytes_array("kPkSeed", pk),
        "",
        *_bytes_array("kGoldenPk", golden),
        "",
    ]
    if chains:
        if len(chains) != 35 * 16:
            raise SystemExit("wots golden_chains size mismatch")
        lines.extend([*_bytes_array("kGoldenChains", chains), ""])
    lines.extend([f"}}  // namespace {ns}", ""])
    out_h.write_text("\n".join(lines), encoding="utf-8")


def emit_sign_dispatch_case_h(case_dir: Path, out_h: Path) -> None:
    """同文件写出 SlhWotsActive + SlhForsActive，供 sign_dispatch 同核挂接。"""
    emit_wots_case_h(case_dir, out_h, ns="SlhWotsActive")
    # 追加 FORS 段（不覆盖）
    sk = (case_dir / "sk_seed.bin").read_bytes()
    pk = (case_dir / "pk_seed.bin").read_bytes()
    leaves = (case_dir / "golden_leaves.bin").read_bytes()
    trees, a = struct.unpack("<II", (case_dir / "fors_meta.bin").read_bytes())
    if len(leaves) != trees * 16:
        raise SystemExit("sign_dispatch fors leaves size mismatch")
    append = [
        "",
        "namespace SlhForsActive {",
        "",
        "constexpr uint32_t kProbeKind = 2U;  // fors_leaves (dispatch)",
        f"constexpr uint32_t kTrees = {trees}U;",
        f"constexpr uint32_t kA = {a}U;",
        "",
        *_bytes_array("kSkSeed", sk),
        "",
        *_bytes_array("kPkSeed", pk),
        "",
        *_bytes_array("kGoldenLeaves", leaves),
        "",
        "}  // namespace SlhForsActive",
        "",
    ]
    text = out_h.read_text(encoding="utf-8")
    out_h.write_text(text.rstrip() + "\n" + "\n".join(append), encoding="utf-8")


def emit_fors_case_h(case_dir: Path, out_h: Path, ns: str = "SlhForsActive") -> None:
    sk = (case_dir / "sk_seed.bin").read_bytes()
    pk = (case_dir / "pk_seed.bin").read_bytes()
    leaves = (case_dir / "golden_leaves.bin").read_bytes()
    trees, a = struct.unpack("<II", (case_dir / "fors_meta.bin").read_bytes())
    if len(sk) != 16 or len(pk) != 16 or len(leaves) != trees * 16:
        raise SystemExit("fors seed/leaves size mismatch")

    out_h.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "#pragma once",
        "#include <cstdint>",
        "",
        f"namespace {ns} {{",
        "",
        "constexpr uint32_t kProbeKind = 2U;  // fors_leaves",
        f"constexpr uint32_t kTrees = {trees}U;",
        f"constexpr uint32_t kA = {a}U;",
        "",
        *_bytes_array("kSkSeed", sk),
        "",
        *_bytes_array("kPkSeed", pk),
        "",
        *_bytes_array("kGoldenLeaves", leaves),
        "",
        f"}}  // namespace {ns}",
        "",
    ]
    out_h.write_text("\n".join(lines), encoding="utf-8")


# backward-compatible alias
def emit_toy_active_case_h(case_dir: Path, out_h: Path, ns: str = "Shake256ToyActive") -> None:
    emit_bridge_case_h(case_dir, out_h, ns=ns)
