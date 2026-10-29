#!/usr/bin/env python3
"""Patch FIPS205 stable SLH Host mains with [T_pipe] (掐头去尾 T_io).

T_pipe = first orchestration action → last device-ready sync
  - includes mid-task launch/sync/phase-meta
  - excludes bulk input H2D, [graph_setup], final standard-output D2H

Idempotent: skips files that already print [T_pipe].
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MAINS = sorted(ROOT.glob("examples/stable/slh-dsa/*/*/aiv/stable-fips205-slhdsa-*/main.cpp"))

ARM = (
    "        if (!tPipe0Armed) {\n"
    "            tPipe0 = std::chrono::steady_clock::now();\n"
    "            tPipe0Armed = true;\n"
    "        }\n"
)

DECL_OLD = "    auto tIo0 = std::chrono::steady_clock::now();\n"
DECL_NEW = (
    "    auto tIo0 = std::chrono::steady_clock::now();\n"
    "    auto tPipe0 = tIo0;\n"
    "    bool tPipe0Armed = false;\n"
)

GRAPH_OLD = (
    "        tIo0 = std::chrono::steady_clock::now();\n"
    "        CHECK_ACL(aclmdlRIExecuteAsync(graphModel, stream));\n"
)
GRAPH_NEW = (
    "        tIo0 = std::chrono::steady_clock::now();\n"
    "        tPipe0 = tIo0;\n"
    "        tPipe0Armed = true;\n"
    "        CHECK_ACL(aclmdlRIExecuteAsync(graphModel, stream));\n"
)

D2H_ANCHOR = "    /* 仅回传标准输出："
TPIPE1 = (
    "    if (!tPipe0Armed) {\n"
    "        tPipe0 = tIo0;\n"
    "        tPipe0Armed = true;\n"
    "    }\n"
    "    const auto tPipe1 = std::chrono::steady_clock::now();\n"
    "    /* F205_TPIPE: end before final standard-output D2H */\n"
)

TPIPE_PRINT = (
    "    const auto tpipeUs =\n"
    "        std::chrono::duration_cast<std::chrono::microseconds>(tPipe1 - tPipe0).count();\n"
    '    std::printf("[T_pipe] us=%lld /* 首段编排→设备结果就绪；含中途调度；不含构图/最终D2H */\\n",\n'
    "                static_cast<long long>(tpipeUs));\n"
)

# Non-graph branch openers where real orch begins (not graph capture).
BRANCH_RES = [
    re.compile(r"(    \} else if \(kgLeafShard\) \{\n)"),
    re.compile(r"(    \} else if \(signAuthShard\) \{\n)"),
    re.compile(r"(    \} else if \(vfShard\) \{\n)"),
    re.compile(r"(    \} else if \(leafShard\) \{\n)"),
    re.compile(
        r"(    \} else \{\n)"
        r"(        CHECK_ACL\(aclrtMemcpy\(dMeta, kMetaBytes \* nSlots,)"
    ),
]


def insert_arm_after(text: str, opener: str) -> tuple[str, int]:
    """Insert ARM once after exact opener if not already armed there."""
    idx = text.find(opener)
    if idx < 0:
        return text, 0
    at = idx + len(opener)
    if text[at : at + len(ARM)] == ARM or "tPipe0Armed" in text[at : at + 120]:
        return text, 0
    return text[:at] + ARM + text[at:], 1


def patch_main(path: Path) -> str:
    text = path.read_text(encoding="utf-8")
    if "[T_pipe]" in text and "tPipe0Armed" in text and "F205_TPIPE:" in text:
        return "skip"
    if DECL_OLD not in text:
        return "fail: missing tIo0 decl"
    if "tPipe0Armed" not in text:
        text = text.replace(DECL_OLD, DECL_NEW, 1)

    if GRAPH_OLD in text:
        text = text.replace(GRAPH_OLD, GRAPH_NEW, 1)
    elif "tPipe0 = tIo0;\n        tPipe0Armed = true;\n        CHECK_ACL(aclmdlRIExecuteAsync" not in text:
        # graph may be absent in theory; tolerate
        pass

    # Arm non-graph branches
    for pat in BRANCH_RES:
        m = pat.search(text)
        if not m:
            continue
        at = m.end()
        # for 2-group ON else, end() is after memcpy start — insert before group2
        if m.lastindex == 2:
            at = m.start(2)
        if text[at : at + 80].find("tPipe0Armed") >= 0:
            continue
        text = text[:at] + ARM + text[at:]

    if "F205_TPIPE: end before final standard-output D2H" not in text:
        if D2H_ANCHOR not in text:
            return "fail: D2H anchor missing"
        text = text.replace(D2H_ANCHOR, TPIPE1 + D2H_ANCHOR, 1)

    if 'std::printf("[T_pipe]' not in text:
        m = re.search(
            r'    std::printf\("\[T_io\].*?nCores\);\n',
            text,
            flags=re.S,
        )
        if not m:
            return "fail: T_io printf missing"
        text = text[: m.end()] + TPIPE_PRINT + text[m.end() :]

    path.write_text(text, encoding="utf-8")
    return "ok"


def main() -> int:
    if not MAINS:
        print("FATAL: no mains", file=sys.stderr)
        return 2
    ok = skip = fail = 0
    for p in MAINS:
        st = patch_main(p)
        rel = p.relative_to(ROOT)
        if st == "ok":
            ok += 1
            print(f"[OK] {rel}")
        elif st == "skip":
            skip += 1
            print(f"[SKIP] {rel}")
        else:
            fail += 1
            print(f"[FAIL] {rel}: {st}")
    print(f"done ok={ok} skip={skip} fail={fail} total={len(MAINS)}")
    return 0 if fail == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
