#!/usr/bin/env python3
"""静态检查：36 树 Host 是否接入 FIPS205 internal 契约。"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TREES = sorted(ROOT.glob("examples/stable/slh-dsa/*/*/aiv/stable-fips205-slhdsa-*/"))
NEED_MAIN = [
    'f205_slhdsa_internal/host_io.hpp',
    'MsgLenOk(meta0[2])',
    '仅回传标准输出',
    '输入已在NPU→标准输出Host可读',
    'F205_INTERNAL_OP',
]
NEED_CMAKE = ['F205_SHARED_INC', 'F205_INTERNAL_OP']
FORBIDDEN = [
    '(msgLen > slh_shake::kMaxMsg) ? slh_shake::kMaxMsg : msgLen',
    '(msgLen > slh_sha2::kMaxMsg) ? slh_sha2::kMaxMsg : msgLen',
    '(msgLen > kMaxMsg) ? kMaxMsg : msgLen',
]


def main() -> int:
    fail = 0
    if len(TREES) != 36:
        print(f"[FAIL] tree count {len(TREES)} != 36")
        return 2
    for tree in TREES:
        main_cpp = (tree / "main.cpp").read_text(encoding="utf-8", errors="replace")
        cmake = (tree / "CMakeLists.txt").read_text(encoding="utf-8", errors="replace")
        for needle in NEED_MAIN:
            if needle not in main_cpp:
                print(f"[FAIL] {tree.name}: missing in main: {needle}")
                fail += 1
        for needle in NEED_CMAKE:
            if needle not in cmake:
                print(f"[FAIL] {tree.name}: missing in cmake: {needle}")
                fail += 1
        for cpp in tree.glob("aiv_slh_*.cpp"):
            body = cpp.read_text(encoding="utf-8", errors="replace")
            for bad in FORBIDDEN:
                if bad in body:
                    print(f"[FAIL] {tree.name}: silent truncate remains in {cpp.name}")
                    fail += 1
            if "F205_INTERNAL_OP ==" not in body:
                print(f"[FAIL] {tree.name}: kernel missing operator gate")
                fail += 1
        if "verify" in tree.name:
            gpy = (tree / "gen_data.py").read_text(encoding="utf-8", errors="replace")
            vpy = (tree / "verify_result.py").read_text(encoding="utf-8", errors="replace")
            if "VERIFY_TC=reject" not in gpy:
                print(f"[FAIL] {tree.name}: gen_data missing reject path")
                fail += 1
            if "for i in range(n_slots):" not in gpy or "sig[off] ^= 0xFF" not in gpy:
                print(f"[FAIL] {tree.name}: reject must tamper each slot sig")
                fail += 1
            if 'label = "accept"' not in vpy:
                print(f"[FAIL] {tree.name}: verify_result missing reject-tolerant check")
                fail += 1
    for tree in TREES:
        main_cpp = (tree / "main.cpp").read_text(encoding="utf-8", errors="replace")
        if "F205_FACE_HOST" not in main_cpp or "F205_HOST_LAYER" not in main_cpp:
            print(f"[FAIL] {tree.name}: missing host face/layer markers")
            fail += 1
        for cpp in tree.glob("aiv_slh_*.cpp"):
            body = cpp.read_text(encoding="utf-8", errors="replace")
            if "F205_FACE_WRAP" not in body:
                print(f"[FAIL] {tree.name}: kernel missing F205_FACE_WRAP")
                fail += 1
            if cpp.name.endswith("keygen.cpp") and "F205_FACE_SERIAL" not in body:
                print(f"[FAIL] {tree.name}: shake kernel missing F205_FACE_SERIAL")
                fail += 1
    shared = ROOT / "library/shared/f205_slhdsa_internal"
    for f in ("params.hpp", "host_io.hpp", "host_layers.hpp", "README.md"):
        if not (shared / f).is_file():
            print(f"[FAIL] missing {shared / f}")
            fail += 1
    if fail:
        print(f"FAIL count={fail}")
        return 1
    print("PASS 36/36 Host internal contract static checks")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
