#!/usr/bin/env python3
"""把 36 个 FIPS205 stable Host 树接到 internal I/O 契约：长度拒绝、精确 D2H、共享头。"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TREES = sorted(ROOT.glob("examples/stable/slh-dsa/*/*/aiv/stable-fips205-slhdsa-*/"))

INCLUDE_SNIP = '#include "f205_slhdsa_internal/host_io.hpp"\n'
MSGLEN_SNIP = """
    if ((mode == 2U || mode == 3U) && !f205_slhdsa_internal::MsgLenOk(meta0[2])) {
        f205_slhdsa_internal::PrintIoError(f205_slhdsa_internal::IoError::BadMsgLen);
        return static_cast<int>(f205_slhdsa_internal::IoError::BadMsgLen);
    }
"""

D2H_OLD = re.compile(
    r"    CHECK_ACL\(aclrtMemcpy\(metaAll\.data\(\), kMetaBytes \* nSlots, dMeta, kMetaBytes \* nSlots,\n"
    r"                          ACL_MEMCPY_DEVICE_TO_HOST\)\);\n"
    r"    CHECK_ACL\(aclrtMemcpy\(sigHost\.data\(\), kMaxSig \* nSlots, dSig, kMaxSig \* nSlots,\n"
    r"                          ACL_MEMCPY_DEVICE_TO_HOST\)\);\n"
    r"    CHECK_ACL\(aclrtMemcpy\(auxHost\.data\(\), kAuxBytes \* nSlots, dAux, kAuxBytes \* nSlots,\n"
    r"                          ACL_MEMCPY_DEVICE_TO_HOST\)\);\n"
    r"    const auto tIo1 = std::chrono::steady_clock::now\(\);",
    re.M,
)

D2H_NEW = """    /* 仅回传标准输出：KeyGen=pk/sk；Sign=sig(+sig_len)；Verify=ok。计入 input-on-NPU→Host 可读耗时。 */
    if (mode == 0U || mode == 1U) {
        for (uint32_t i = 0; i < nSlots; ++i) {
            CHECK_ACL(aclrtMemcpy(sigHost.data() + i * kMaxSig, g.pk, dSig + i * kMaxSig, g.pk,
                                  ACL_MEMCPY_DEVICE_TO_HOST));
            CHECK_ACL(aclrtMemcpy(auxHost.data() + i * kAuxBytes, g.sk, dAux + i * kAuxBytes, g.sk,
                                  ACL_MEMCPY_DEVICE_TO_HOST));
        }
    } else if (mode == 2U) {
        for (uint32_t i = 0; i < nSlots; ++i) {
            CHECK_ACL(aclrtMemcpy(sigHost.data() + i * kMaxSig, g.sig, dSig + i * kMaxSig, g.sig,
                                  ACL_MEMCPY_DEVICE_TO_HOST));
            CHECK_ACL(aclrtMemcpy(metaAll.data() + i * kMetaBytes + 12, 4,
                                  dMeta + i * kMetaBytes + 12, 4, ACL_MEMCPY_DEVICE_TO_HOST));
        }
    } else if (mode == 3U) {
        for (uint32_t i = 0; i < nSlots; ++i) {
            CHECK_ACL(aclrtMemcpy(metaAll.data() + i * kMetaBytes + 12, 4,
                                  dMeta + i * kMetaBytes + 12, 4, ACL_MEMCPY_DEVICE_TO_HOST));
        }
    }
    const auto tIo1 = std::chrono::steady_clock::now();"""

TIO_OLD = re.compile(
    r'    std::printf\("\[T_io\] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u\\n",\n'
    r"                static_cast<long long>\(tioUs\), launches, syncs, ([^,\n]+),\n"
    r"                asyncOrch \? 1U : 0U, graphOrch \? 1U : 0U, nCores\);",
    re.M,
)


def patch_main(path: Path) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    if 'f205_slhdsa_internal/host_io.hpp' not in text:
        text = text.replace('#include "data_utils.h"\n', '#include "data_utils.h"\n' + INCLUDE_SNIP, 1)
    if "MsgLenOk(meta0[2])" not in text:
        # insert after ParamGeom g = Geom(...); const uint32_t htD = ...
        m = re.search(
            r"(    const ParamGeom g = Geom\(meta0\[0\]\);\n    const uint32_t htD = HtLayers\(meta0\[0\]\);\n)",
            text,
        )
        if not m:
            # some trees may order differently
            m = re.search(r"(    const ParamGeom g = Geom\(meta0\[0\]\);\n)", text)
            if not m:
                print(f"[FAIL] geom anchor missing: {path}")
                return False
            text = text[: m.end()] + MSGLEN_SNIP + text[m.end() :]
        else:
            text = text[: m.end()] + MSGLEN_SNIP + text[m.end() :]
    if "仅回传标准输出" not in text:
        text2, n = D2H_OLD.subn(D2H_NEW, text, count=1)
        if n != 1:
            print(f"[FAIL] D2H block missing: {path}")
            return False
        text = text2
    # clarify T_io print
    def _tio_repl(m: re.Match[str]) -> str:
        shard_expr = m.group(1)
        return (
            '    std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u '
            '/* 输入已在NPU→标准输出Host可读；不含构图 */\\n",\n'
            f"                static_cast<long long>(tioUs), launches, syncs, {shard_expr},\n"
            "                asyncOrch ? 1U : 0U, graphOrch ? 1U : 0U, nCores);"
        )

    text2, n = TIO_OLD.subn(_tio_repl, text, count=1)
    if n == 1:
        text = text2
    # verify also writes ok.bin
    if "WriteFile(\"./output/verify.bin\"" in text and 'WriteFile("./output/ok.bin"' not in text:
        text = text.replace(
            '        WriteFile("./output/verify.bin", vOut.data(), vOut.size());\n',
            '        WriteFile("./output/verify.bin", vOut.data(), vOut.size());\n'
            '        WriteFile("./output/ok.bin", vOut.data(), vOut.size());\n',
        )
    # file header note
    if "KeyGen_internal / Sign_internal / Verify_internal" not in text:
        text = text.replace(
            "@brief Host：",
            "@brief Host（FIPS 205 internal）：KeyGen_internal / Sign_internal / Verify_internal · ",
            1,
        )
    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def patch_cmake(path: Path) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    if "F205_SHARED_INC" not in text:
        text = text.replace(
            'set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../../../../../../..")\n',
            'set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../../../../../../..")\n'
            'set(F205_SHARED_INC "${REPO_ROOT}/library/shared")\n',
            1,
        )
    if '"-I${F205_SHARED_INC}"' not in text:
        text = text.replace(
            '  "-I${CMAKE_SOURCE_DIR}/include"\n  "-I${CMAKE_SOURCE_DIR}"\n)',
            '  "-I${CMAKE_SOURCE_DIR}/include"\n  "-I${CMAKE_SOURCE_DIR}"\n'
            '  "-I${F205_SHARED_INC}"\n)',
            1,
        )
    # cpu includes: insert F205_SHARED_INC after existing first include token patterns
    text = re.sub(
        r"(target_include_directories\([^\n]+ PRIVATE\n\s+)(\$\{SHAKE_XOF_INC\}|\$\{SHA2_INC\})",
        r"\1${F205_SHARED_INC} \2",
        text,
    )
    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


VERIFY_PY_OLD = """    elif mode == "verify":
        got = (ROOT / "output/verify.bin").read_bytes()
        exp = (ROOT / "input/golden_verify.bin").read_bytes()
        if len(got) != 4 * n_slots or len(exp) != 4 * n_slots:
            print("[FAIL] verify size")
            return 1
        for i in range(n_slots):
            gv = struct.unpack("<I", got[i * 4 : (i + 1) * 4])[0]
            ev = struct.unpack("<I", exp[i * 4 : (i + 1) * 4])[0]
            if gv != ev or gv != 1:
                print(f"[FAIL] verify slot{i} got={gv} exp={ev}")
                return 1
        print(f"[OK] verify accept ×{n_slots}")
"""

VERIFY_PY_NEW = """    elif mode == "verify":
        got_path = ROOT / "output/ok.bin"
        if not got_path.is_file():
            got_path = ROOT / "output/verify.bin"
        got = got_path.read_bytes()
        exp = (ROOT / "input/golden_verify.bin").read_bytes()
        if len(got) != 4 * n_slots or len(exp) != 4 * n_slots:
            print("[FAIL] verify size")
            return 1
        for i in range(n_slots):
            gv = struct.unpack("<I", got[i * 4 : (i + 1) * 4])[0]
            ev = struct.unpack("<I", exp[i * 4 : (i + 1) * 4])[0]
            if gv != ev:
                print(f"[FAIL] verify slot{i} got={gv} exp={ev}")
                return 1
        label = "accept" if all(
            struct.unpack("<I", exp[i * 4 : (i + 1) * 4])[0] == 1 for i in range(n_slots)
        ) else "reject"
        print(f"[OK] verify {label} ×{n_slots}")
"""


def patch_verify_py(path: Path) -> bool:
    text = path.read_text(encoding="utf-8")
    if "output/ok.bin" in text and 'label = "accept"' in text:
        return False
    if VERIFY_PY_OLD not in text:
        # tolerate slight whitespace differences via regex fallback
        pat = re.compile(
            r'    elif mode == "verify":\n'
            r'        got = \(ROOT / "output/verify\.bin"\)\.read_bytes\(\)\n'
            r'        exp = \(ROOT / "input/golden_verify\.bin"\)\.read_bytes\(\)\n'
            r"        if len\(got\) != 4 \* n_slots or len\(exp\) != 4 \* n_slots:\n"
            r'            print\("\[FAIL\] verify size"\)\n'
            r"            return 1\n"
            r"        for i in range\(n_slots\):\n"
            r'            gv = struct\.unpack\("<I", got\[i \* 4 : \(i \+ 1\) \* 4\]\)\[0\]\n'
            r'            ev = struct\.unpack\("<I", exp\[i \* 4 : \(i \+ 1\) \* 4\]\)\[0\]\n'
            r"            if gv != ev or gv != 1:\n"
            r'                print\(f"\[FAIL\] verify slot\{i\} got=\{gv\} exp=\{ev\}"\)\n'
            r"                return 1\n"
            r'        print\(f"\[OK\] verify accept ×\{n_slots\}"\)\n',
            re.M,
        )
        text2, n = pat.subn(VERIFY_PY_NEW, text, count=1)
        if n != 1:
            print(f"[WARN] verify_result pattern miss: {path}")
            return False
        path.write_text(text2, encoding="utf-8")
        return True
    path.write_text(text.replace(VERIFY_PY_OLD, VERIFY_PY_NEW), encoding="utf-8")
    return True


GEN_REJECT_SNIP = '''
    # VERIFY_TC=reject：篡改签名末字节，期望设备返回 0
    if MODE == "verify" and os.environ.get("VERIFY_TC", "accept").strip().lower() == "reject":
        sig = bytearray((inp / "sig.bin").read_bytes())
        if not sig:
            print("[FAIL] empty sig for reject case", file=sys.stderr)
            return 1
        sig[-1] ^= 0xFF
        (inp / "sig.bin").write_bytes(bytes(sig))
        (inp / "golden_verify.bin").write_bytes(bytes([0, 0, 0, 0]) * n_slots)
        print(f"[gen_data] VERIFY_TC=reject slots={n_slots}")
'''


def patch_gen_data(path: Path) -> bool:
    text = path.read_text(encoding="utf-8")
    if "VERIFY_TC=reject" in text:
        return False
    # insert before final print in main()
    anchor = '    print(\n        f"[gen_data]'
    if anchor not in text:
        # SHAKE/SHA2 variants
        m = re.search(r'    print\(\n        f"\[gen_data\]', text)
        if not m:
            print(f"[WARN] gen_data anchor miss: {path}")
            return False
        text = text[: m.start()] + GEN_REJECT_SNIP + "\n" + text[m.start() :]
    else:
        text = text.replace(anchor, GEN_REJECT_SNIP + "\n" + anchor, 1)
    if "import os" not in text:
        text = text.replace("import os\n", "", 1)
        text = text.replace("from __future__ import annotations\n\n", "from __future__ import annotations\n\nimport os\n", 1)
        if "import os" not in text:
            text = "import os\n" + text
    path.write_text(text, encoding="utf-8")
    return True


def main() -> int:
    if not TREES:
        print("no trees")
        return 2
    n_main = n_cm = n_vr = n_gd = 0
    for tree in TREES:
        main_cpp = tree / "main.cpp"
        cmake = tree / "CMakeLists.txt"
        vpy = tree / "verify_result.py"
        gpy = tree / "gen_data.py"
        if main_cpp.is_file() and patch_main(main_cpp):
            n_main += 1
            print(f"main {tree.name}")
        if cmake.is_file() and patch_cmake(cmake):
            n_cm += 1
        if vpy.is_file() and patch_verify_py(vpy):
            n_vr += 1
        if "verify" in tree.name and gpy.is_file() and patch_gen_data(gpy):
            n_gd += 1
    print(f"done trees={len(TREES)} main={n_main} cmake={n_cm} verify_py={n_vr} gen_data={n_gd}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
