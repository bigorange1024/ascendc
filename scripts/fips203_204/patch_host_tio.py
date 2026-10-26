#!/usr/bin/env python3
"""Patch stable ML-KEM / ML-DSA Host mains with F205-style [T_io] timing.

Window: after pre-launch H2D (inputs+LUT/ws) → launch → sync → standard-output D2H.
Diagnostic D2H (workspace/trace/c_prime/h/z/dk_pke) is moved after the print when needed.
Idempotent: skips files that already contain `[T_io]`.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STABLE = ROOT / "examples" / "stable"

CHRONO_INC = "#include <chrono>\n"
TIO_MARK = "[T_io]"

TIO0 = "    auto tIo0 = std::chrono::steady_clock::now();\n"
TIO1_PRINT = """\
    const auto tIo1 = std::chrono::steady_clock::now();
    const auto tioUs =
        std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\\n",
                static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, {n_expr});
"""


def ensure_chrono(text: str) -> str:
    if "#include <chrono>" in text:
        return text
    # after last #include block of system/project headers near top
    m = list(re.finditer(r'^#include[^\n]*\n', text, re.M))
    if not m:
        return CHRONO_INC + text
    # insert after last include that appears before first non-include substantial code
    # prefer after #include <cstring> / <cstdio> cluster
    insert_at = m[0].end()
    for mm in m:
        if mm.start() > 2500:
            break
        insert_at = mm.end()
    return text[:insert_at] + CHRONO_INC + text[insert_at:]


def n_expr_for(path: Path, text: str) -> str:
    if "ml-dsa" in path.as_posix():
        if re.search(r"\bnInst\b", text):
            return "nInst"
        return "1u"
    return "1u"


def find_launch(text: str) -> re.Match | None:
    # Only real statements (start of line); ignore comment mentions of the macro.
    return re.search(r"(?m)^([ \t]*)ACLRT_LAUNCH_KERNEL\s*\(", text)


def is_memcpy_d2h_start(line: str) -> bool:
    return "aclrtMemcpy" in line


def statement_is_d2h(stmt_lines: list[str]) -> bool:
    blob = "".join(stmt_lines)
    return "aclrtMemcpy" in blob and "ACL_MEMCPY_DEVICE_TO_HOST" in blob


def classify_d2h(line: str, path: Path) -> str:
    """Return 'std' | 'diag' for a D2H line (first line of call)."""
    low = line.lower()
    p = path.as_posix()
    # cube pke-decrypt: wsHost is diagnostic
    if "pke-decrypt" in p and "cube-ntt" in p:
        if "wshost" in low.replace("_", "") or re.search(r"\bwsHost\b", line):
            return "diag"
        return "std"
    # cube kem-keygen: dkHost/hHost/zHost diagnostic; ekHost + dkKemHost standard
    if "kem-keygen" in p and "cube-ntt" in p:
        if re.search(r"\b(dkHost|hHost|zHost)\b", line):
            return "diag"
        return "std"
    # cube kem-decaps: cPrimeHost diagnostic
    if "kem-decaps" in p and "cube-ntt" in p:
        if re.search(r"\bcPrimeHost\b", line):
            return "diag"
        return "std"
    return "std"


def extract_d2h_block(lines: list[str], start: int) -> tuple[list[str], int]:
    """From first memcpy line index, return contiguous DEVICE_TO_HOST stmts and next index."""
    i = start
    block: list[str] = []
    while i < len(lines):
        if is_memcpy_d2h_start(lines[i]):
            stmt = [lines[i]]
            i += 1
            while i < len(lines) and ";" not in stmt[-1]:
                stmt.append(lines[i])
                i += 1
            if not statement_is_d2h(stmt):
                # Host-to-device or other memcpy — stop
                i -= len(stmt)
                break
            block.extend(stmt)
            continue
        if lines[i].strip() == "" and block:
            j = i + 1
            while j < len(lines) and lines[j].strip() == "":
                j += 1
            if j < len(lines) and is_memcpy_d2h_start(lines[j]):
                block.append(lines[i])
                i += 1
                continue
        break
    return block, i


def split_std_diag(block_lines: list[str], path: Path) -> tuple[list[str], list[str]]:
    std: list[str] = []
    diag: list[str] = []
    i = 0
    while i < len(block_lines):
        if block_lines[i].strip() == "":
            (std if not diag else diag).append(block_lines[i])
            i += 1
            continue
        if not is_memcpy_d2h_start(block_lines[i]):
            std.append(block_lines[i])
            i += 1
            continue
        stmt = [block_lines[i]]
        i += 1
        while i < len(block_lines) and ";" not in stmt[-1]:
            stmt.append(block_lines[i])
            i += 1
        bucket = diag if classify_d2h(stmt[0], path) == "diag" else std
        bucket.extend(stmt)
    return std, diag


def patch_one(path: Path) -> str:
    text = path.read_text(encoding="utf-8")
    if TIO_MARK in text:
        return "skip"
    if "ACLRT_LAUNCH_KERNEL" not in text:
        return "no-launch"

    text = ensure_chrono(text)
    n_expr = n_expr_for(path, text)
    print_block = TIO1_PRINT.format(n_expr=n_expr)

    m = find_launch(text)
    if not m:
        return "no-launch-match"

    # Insert tIo0 before launch (keep indent of launch)
    indent = m.group(1)
    tio0 = indent + "auto tIo0 = std::chrono::steady_clock::now();\n"
    # Avoid double blank awkwardness: if previous non-empty is printf/INFO, fine
    text = text[: m.start()] + tio0 + text[m.start() :]

    lines = text.splitlines(keepends=True)
    # find launch line again
    launch_i = next(
        i
        for i, ln in enumerate(lines)
        if re.match(r"^[ \t]*ACLRT_LAUNCH_KERNEL\s*\(", ln)
    )
    # find SynchronizeStream after launch
    sync_i = None
    for i in range(launch_i, min(len(lines), launch_i + 80)):
        if "aclrtSynchronizeStream" in lines[i]:
            sync_i = i
            break
    if sync_i is None:
        return "no-sync"

    # find first D2H after sync (supports multi-line aclrtMemcpy)
    d2h_start = None
    for i in range(sync_i + 1, min(len(lines), sync_i + 40)):
        if is_memcpy_d2h_start(lines[i]):
            stmt = [lines[i]]
            j = i + 1
            while j < len(lines) and ";" not in stmt[-1]:
                stmt.append(lines[j])
                j += 1
            if statement_is_d2h(stmt):
                d2h_start = i
                break
    if d2h_start is None:
        return "no-d2h"

    block, after = extract_d2h_block(lines, d2h_start)
    std, diag = split_std_diag(block, path)
    if not std:
        # fallback: treat all as std
        std, diag = block, []

    new_mid = std + [print_block]
    if diag:
        # ensure leading newline separation
        if diag and not diag[0].startswith("\n") and diag[0].strip():
            new_mid.append("\n" if not print_block.endswith("\n") else "")
        new_mid.extend(diag)

    lines[d2h_start:after] = new_mid
    path.write_text("".join(lines), encoding="utf-8")
    return "ok"


def main() -> int:
    paths = sorted((STABLE / "ml-kem").rglob("main.cpp")) + sorted(
        (STABLE / "ml-dsa").rglob("main.cpp")
    )
    stats: dict[str, int] = {}
    for p in paths:
        st = patch_one(p)
        stats[st] = stats.get(st, 0) + 1
        print(f"{st}\t{p.relative_to(ROOT)}")
    print("---")
    for k, v in sorted(stats.items()):
        print(f"{k}: {v}")
    ok = stats.get("ok", 0) + stats.get("ok-no-d2h", 0) + stats.get("skip", 0)
    return 0 if ok == len(paths) and stats.get("ok", 0) + stats.get("skip", 0) >= 1 else 1


if __name__ == "__main__":
    sys.exit(main())
