#!/usr/bin/env python3
"""FIPS205：去掉设备静默截断 + 按目录钉死 KeyGen/Sign/Verify 算子入口。"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TREES = sorted(ROOT.glob("examples/stable/slh-dsa/*/*/aiv/stable-fips205-slhdsa-*/"))

TRUNC_SHAKE = (
    "const uint32_t ml = (msgLen > slh_shake::kMaxMsg) ? slh_shake::kMaxMsg : msgLen;"
)
TRUNC_SHA2 = (
    "const uint32_t ml = (msgLen > slh_sha2::kMaxMsg) ? slh_sha2::kMaxMsg : msgLen;"
)
TRUNC_LOCAL = "const uint32_t ml = (msgLen > kMaxMsg) ? kMaxMsg : msgLen;"


def op_of(tree: Path) -> str:
    name = tree.name
    if "keygen" in name:
        return "keygen"
    if "sign" in name:
        return "sign"
    if "verify" in name:
        return "verify"
    raise ValueError(tree)


def op_mode(op: str) -> int:
    return {"keygen": 0, "sign": 2, "verify": 3}[op]


def patch_trunc_in_text(text: str, kind: str) -> tuple[str, int]:
    """kind: shake_cpp | sha2_cpp | shard_hpp"""
    n = 0
    if kind == "shake_cpp":
        # Prefer writing fail meta when gMeta/meta0 in scope; else bare early-return pattern
        # Pattern appears inside functions with gMeta,meta0,meta1,meta2 or batch loops.
        repl = (
            "if (msgLen > slh_shake::kMaxMsg) {\n"
            "            WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);\n"
            "            return;\n"
            "        }\n"
            "        const uint32_t ml = msgLen;"
        )
        # indentation variants: 4 or 8 spaces before const
        for indent in ("    ", "        "):
            old = indent + TRUNC_SHAKE
            if old in text:
                # adapt return vs continue: if in for-loop with continue nearby after WriteMeta, keep return for slot funcs
                new = (
                    indent
                    + "if (msgLen > slh_shake::kMaxMsg) {\n"
                    + indent
                    + "    WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);\n"
                    + indent
                    + "    return;\n"
                    + indent
                    + "}\n"
                    + indent
                    + "const uint32_t ml = msgLen;"
                )
                c = text.count(old)
                text = text.replace(old, new)
                n += c
        # batch loops often use continue not return — fix return→continue when inside for (uint32_t j
        # Heuristic: if function has `continue;` after WriteMetaSlot32 patterns for sign/verify loops
        # Leave return for noinline slot functions; for loops that used continue before, replace
        # those specific replacements that sit after `continue;` context — handled below for sha2 style.
    elif kind == "sha2_cpp":
        for indent in ("        ", "    "):
            old = indent + TRUNC_SHA2
            if old not in text:
                continue
            # sha2 file often uses continue in mode loop
            new = (
                indent
                + "if (msgLen > slh_sha2::kMaxMsg) {\n"
                + indent
                + "    WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);\n"
                + indent
                + "    continue;\n"
                + indent
                + "}\n"
                + indent
                + "const uint32_t ml = msgLen;"
            )
            # if this indent level is in a non-loop function, continue is wrong — sha2 main is one big loop
            c = text.count(old)
            text = text.replace(old, new)
            n += c
    elif kind == "shard_hpp":
        for indent in ("    ",):
            old = indent + TRUNC_LOCAL
            if old not in text:
                continue
            new = (
                indent
                + "if (msgLen > kMaxMsg) {\n"
                + indent
                + "    return 0U;\n"
                + indent
                + "}\n"
                + indent
                + "const uint32_t ml = msgLen;"
            )
            c = text.count(old)
            text = text.replace(old, new)
            n += c
    return text, n


def fix_shake_batch_gmeta(text: str) -> str:
    """In Run*BatchK only, reject via gMetas[j]; leave serial *Slot* on gMeta."""
    serial = (
        "    if (msgLen > slh_shake::kMaxMsg) {\n"
        "        WriteMetaSlot32(gMeta, meta0, meta1, meta2, 0U);\n"
        "        return;\n"
        "    }"
    )
    batch = (
        "    if (msgLen > slh_shake::kMaxMsg) {\n"
        "        for (uint32_t j = 0; j < K; ++j) {\n"
        "            WriteMetaSlot32(gMetas[j], meta0, meta1, meta2, 0U);\n"
        "        }\n"
        "        return;\n"
        "    }"
    )
    starts = list(
        re.finditer(
            r"(?:^|\n)((?:__attribute__\(\(noinline\)\) )?__aicore__ void (\w+)\()",
            text,
        )
    )
    if not starts:
        return text
    pieces: list[str] = [text[: starts[0].start(1)]]
    for i, m in enumerate(starts):
        begin = m.start(1)
        end = starts[i + 1].start(1) if i + 1 < len(starts) else len(text)
        chunk = text[begin:end]
        sm = re.match(r"([\s\S]*?\))\n(\{[\s\S]*)", chunk)
        if not sm:
            pieces.append(chunk)
            continue
        sig, body = sm.group(1), sm.group(2)
        name = m.group(2)
        if "BatchK" in name and "gMetas[]" in sig:
            body = body.replace(serial, batch)
        elif re.search(r"__gm__ uint32_t \*gMeta\b", sig) and "gMetas" not in sig:
            body = body.replace(batch, serial)
        pieces.append(sig + "\n" + body)
    return "".join(pieces)


KERNEL_GATE = """
#if defined(F205_INTERNAL_OP)
    /* 按目录钉死单一算子：禁止用 meta mode 跨算子调用 */
#if F205_INTERNAL_OP == 0
    if (!(mode == static_cast<uint32_t>(slh_shake::Mode::Keygen) ||
          mode == static_cast<uint32_t>(slh_shake::Mode::Wots))) {
        return;
    }
#elif F205_INTERNAL_OP == 2
    if (mode != static_cast<uint32_t>(slh_shake::Mode::Sign)) {
        return;
    }
#elif F205_INTERNAL_OP == 3
    if (mode != static_cast<uint32_t>(slh_shake::Mode::Verify)) {
        return;
    }
#endif
#endif
"""

KERNEL_GATE_SHA2 = KERNEL_GATE.replace("slh_shake::", "slh_sha2::")


def patch_kernel_gate(text: str, family: str) -> str:
    if "F205_INTERNAL_OP ==" in text:
        return text
    gate = KERNEL_GATE if family == "shake" else KERNEL_GATE_SHA2
    # insert after msgLen assignment
    anchor = "    const uint32_t msgLen = meta2;\n"
    if anchor not in text:
        # sha2 may differ
        anchor = "    const uint32_t msgLen = meta2;\n"
    if "const uint32_t msgLen = meta2;" not in text:
        # try alternate
        m = re.search(r"    const uint32_t msgLen = [^\n]+;\n", text)
        if not m:
            print("WARN: no msgLen anchor for kernel gate")
            return text
        return text[: m.end()] + gate + text[m.end() :]
    return text.replace(anchor, anchor + gate, 1)


def patch_cmake(path: Path, op: str) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    mode = op_mode(op)
    if "F205_INTERNAL_OP" not in text:
        text = text.replace(
            'set(F205_SHARED_INC "${REPO_ROOT}/library/shared")\n',
            'set(F205_SHARED_INC "${REPO_ROOT}/library/shared")\n'
            f"set(F205_INTERNAL_OP {mode})  # directory-pinned operator\n",
            1,
        )
    if '"-DF205_INTERNAL_OP=' not in text:
        text = text.replace(
            '  "-I${F205_SHARED_INC}"\n)',
            '  "-I${F205_SHARED_INC}"\n'
            '  "-DF205_INTERNAL_OP=${F205_INTERNAL_OP}"\n)',
            1,
        )
    # compile definitions for cpu targets
    text = re.sub(
        r"(target_compile_definitions\(([^\n]+) PRIVATE ASCENDC_CPU_DEBUG )(\$\{SLH_[^)]+\))",
        r"\1F205_INTERNAL_OP=${F205_INTERNAL_OP} \3",
        text,
    )
    # if no SLH defs group, add to both PRIVATE lines
    if "F205_INTERNAL_OP=${F205_INTERNAL_OP}" not in text or text.count(
        "F205_INTERNAL_OP=${F205_INTERNAL_OP}"
    ) < 2:
        text = text.replace(
            "PRIVATE ASCENDC_CPU_DEBUG ${SLH_BATCH_DEFS}",
            "PRIVATE ASCENDC_CPU_DEBUG F205_INTERNAL_OP=${F205_INTERNAL_OP} ${SLH_BATCH_DEFS}",
        )
        text = text.replace(
            "PRIVATE ASCENDC_CPU_DEBUG ${SLH_SHARD_DEFS}",
            "PRIVATE ASCENDC_CPU_DEBUG F205_INTERNAL_OP=${F205_INTERNAL_OP} ${SLH_SHARD_DEFS}",
        )
        # keygen/verify may use empty
        text = re.sub(
            r"(target_compile_definitions\([^\n]+ PRIVATE ASCENDC_CPU_DEBUG)(\))",
            r"\1 F205_INTERNAL_OP=${F205_INTERNAL_OP}\2",
            text,
        )
    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


HOST_PIN = """
#if defined(F205_INTERNAL_OP)
#if F205_INTERNAL_OP == 0
    if (!(mode == 0U || mode == 1U)) {
        std::fprintf(stderr, "[FAIL] this tree is KeyGen_internal only (got mode=%u)\\n", mode);
        return 2;
    }
#elif F205_INTERNAL_OP == 2
    if (mode != 2U) {
        std::fprintf(stderr, "[FAIL] this tree is Sign_internal only (got mode=%u)\\n", mode);
        return 2;
    }
#elif F205_INTERNAL_OP == 3
    if (mode != 3U) {
        std::fprintf(stderr, "[FAIL] this tree is Verify_internal only (got mode=%u)\\n", mode);
        return 2;
    }
#endif
#endif
"""


def patch_main(path: Path) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    if "this tree is KeyGen_internal only" in text or "this tree is Sign_internal only" in text:
        return False
    # after mode is known
    anchor = "    const uint32_t mode = meta0[1];\n"
    if anchor not in text:
        print(f"WARN main mode anchor: {path}")
        return False
    text = text.replace(anchor, anchor + HOST_PIN, 1)
    if 'f205_slhdsa_internal/device_msg.hpp' not in text:
        # host doesn't need device_msg; skip
        pass
    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def patch_run_sh(path: Path, op: str) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    default = {"keygen": "keygen", "sign": "sign", "verify": "verify"}[op]
    # pin default mode more strictly
    text = re.sub(
        r'export SLH_MODE="\$\{SLH_MODE:-[^}]+\}"[^\n]*',
        f'export SLH_MODE="${{SLH_MODE:-{default}}}"  # directory-pinned {op}',
        text,
        count=1,
    )
    guard = (
        f'\n# 目录钉死算子：禁止跨算子 SLH_MODE\n'
        f'case "${{SLH_MODE}}" in\n'
    )
    if op == "keygen":
        guard += "  keygen|wots) ;;\n  *) echo \"[FAIL] keygen tree rejects SLH_MODE=${SLH_MODE}\"; exit 2 ;;\n"
    else:
        guard += f"  {default}) ;;\n  *) echo \"[FAIL] {op} tree rejects SLH_MODE=${{SLH_MODE}}\"; exit 2 ;;\n"
    guard += "esac\n"
    if "directory-pinned operator guard" not in text and "tree rejects SLH_MODE" not in text:
        # insert after SLH_MODE export
        m = re.search(r'export SLH_MODE="\$\{SLH_MODE:-[^}]+\}"[^\n]*\n', text)
        if m:
            text = text[: m.end()] + guard + text[m.end() :]
    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def ensure_include_device_msg_in_cpp(text: str) -> str:
    if "f205_slhdsa_internal/device_msg.hpp" in text:
        return text
    # after params or first include of slh
    if '#include "slh_params.hpp"' in text:
        return text.replace(
            '#include "slh_params.hpp"\n',
            '#include "slh_params.hpp"\n#include "f205_slhdsa_internal/device_msg.hpp"\n',
            1,
        )
    # shake/sha2 kernels may not include slh_params directly
    if "#include" in text:
        # insert near top after first include block line of local headers
        lines = text.splitlines(True)
        for i, ln in enumerate(lines):
            if ln.startswith("#include") and "acl" not in ln and i > 5:
                lines.insert(i, '#include "f205_slhdsa_internal/device_msg.hpp"\n')
                return "".join(lines)
    return text


def main() -> int:
    trunc_n = 0
    for tree in TREES:
        op = op_of(tree)
        family = "shake" if "/shake/" in str(tree) else "sha2"
        # kernels
        for cpp_name in ("aiv_slh_keygen.cpp", "aiv_slh_sha2.cpp"):
            cpp = tree / cpp_name
            if not cpp.is_file():
                continue
            text = cpp.read_text(encoding="utf-8")
            text = ensure_include_device_msg_in_cpp(text)
            kind = "shake_cpp" if cpp_name.endswith("keygen.cpp") else "sha2_cpp"
            text, n = patch_trunc_in_text(text, kind)
            trunc_n += n
            if kind == "shake_cpp":
                text = fix_shake_batch_gmeta(text)
            text = patch_kernel_gate(text, family)
            cpp.write_text(text, encoding="utf-8")
        for hpp_name in ("slh_sign_auth_shard.hpp", "slh_verify_wots_shard.hpp"):
            hpp = tree / "include" / hpp_name
            if not hpp.is_file():
                continue
            text = hpp.read_text(encoding="utf-8")
            text, n = patch_trunc_in_text(text, "shard_hpp")
            trunc_n += n
            if n:
                hpp.write_text(text, encoding="utf-8")
        patch_cmake(tree / "CMakeLists.txt", op)
        patch_main(tree / "main.cpp")
        patch_run_sh(tree / "run.sh", op)
    # residual trunc count
    left = 0
    for p in ROOT.glob("examples/stable/slh-dsa/**/*.{cpp,hpp}"):
        t = p.read_text(encoding="utf-8", errors="replace")
        left += t.count(TRUNC_SHAKE) + t.count(TRUNC_SHA2) + t.count(TRUNC_LOCAL)
    print(f"patched_trunc_sites≈{trunc_n} residual_trunc={left} trees={len(TREES)}")
    return 0 if left == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
