#!/usr/bin/env python3
"""按 F205_INTERNAL_OP 裁掉各树无关 Run*/mode 编译面（KernelLaunch 收口）。

保守策略：
- 包装 Run* 函数定义（无定义则无链接/无编译）
- 将 kernel 内「三 mode 调度」改成按 OP 分面的单 mode 调度（保留原 shard 分支文本）
- Host main：输入/D2H/输出三臂改成仅保留本 OP 一臂
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TREES = sorted(ROOT.glob("examples/stable/slh-dsa/*/*/aiv/stable-fips205-slhdsa-*/"))

IF0 = "#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 0)\n"
IF2 = "#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 2)\n"
IF3 = "#if !defined(F205_INTERNAL_OP) || (F205_INTERNAL_OP == 3)\n"
ENDIF = "#endif /* F205_INTERNAL_OP face */\n"


def op_of(tree: Path) -> int:
    name = tree.name
    if "keygen" in name:
        return 0
    if "sign" in name:
        return 2
    if "verify" in name:
        return 3
    raise ValueError(tree)


def wrap_fn_block(text: str, fn_name: str, guard: str) -> str:
    marker = f"F205_FACE_WRAP:{fn_name}"
    if marker in text:
        return text
    pat = re.compile(
        rf"(#if defined\(SLH_[A-Z0-9_]+\)\n)?"
        rf"(__attribute__\(\(noinline\)\) __aicore__ (?:void|uint32_t) {re.escape(fn_name)}\()"
    )
    m = pat.search(text)
    if not m:
        return text
    start = m.start()
    brace_at = text.find("{", m.end() - 1)
    if brace_at < 0:
        return text
    depth = 0
    end = None
    i = brace_at
    while i < len(text):
        c = text[i]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                end = i + 1
                if end < len(text) and text[end] == "\n":
                    end += 1
                if m.group(1):
                    em = re.match(r"#endif\n", text[end:])
                    if em:
                        end += em.end()
                break
        i += 1
    if end is None:
        return text
    body = text[start:end]
    wrapped = f"/* {marker} */\n{guard}{body}{ENDIF}"
    return text[:start] + wrapped + text[end:]


SHAKE_FNS = [
    ("RunKeygenLeafShardPhase", IF0),
    ("RunKeygenSlot", IF0),
    ("RunKeygenBatchK", IF0),
    ("RunWotsSlot", IF0),
    ("RunSignAuthShardPhase", IF2),
    ("RunSignSlotSerial", IF2),
    ("RunSignBatchK", IF2),
    ("RunVerifyWotsShardPhase", IF3),
    ("RunVerifySlot", IF3),
    ("RunVerifyBatchK", IF3),
]


def gate_shake_dispatch(text: str) -> str:
    """Wrap mode arms inside batch + serial dispatch; tighten batch predicate."""
    if "F205_FACE_DISPATCH" in text:
        return text

    old_pred = (
        "    if (batchK > 1U &&\n"
        "        (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen) ||\n"
        "         mode == static_cast<uint32_t>(slh_shake::Mode::Sign) ||\n"
        "         mode == static_cast<uint32_t>(slh_shake::Mode::Verify))) {"
    )
    new_pred = (
        "    /* F205_FACE_DISPATCH */\n"
        "    if (batchK > 1U &&\n"
        "#if defined(F205_INTERNAL_OP) && (F205_INTERNAL_OP == 0)\n"
        "        (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen))\n"
        "#elif defined(F205_INTERNAL_OP) && (F205_INTERNAL_OP == 2)\n"
        "        (mode == static_cast<uint32_t>(slh_shake::Mode::Sign))\n"
        "#elif defined(F205_INTERNAL_OP) && (F205_INTERNAL_OP == 3)\n"
        "        (mode == static_cast<uint32_t>(slh_shake::Mode::Verify))\n"
        "#else\n"
        "        (mode == static_cast<uint32_t>(slh_shake::Mode::Keygen) ||\n"
        "         mode == static_cast<uint32_t>(slh_shake::Mode::Sign) ||\n"
        "         mode == static_cast<uint32_t>(slh_shake::Mode::Verify))\n"
        "#endif\n"
        "        ) {"
    )
    if old_pred not in text:
        return text
    text = text.replace(old_pred, new_pred, 1)

    # Inside batch body: three-way if/else if/else → independent OP-gated ifs
    batch_arm = re.compile(
        r"        if \(mode == static_cast<uint32_t>\(slh_shake::Mode::Keygen\)\) \{\n"
        r"            RunKeygenBatchK\([\s\S]*?\n"
        r"        \} else if \(mode == static_cast<uint32_t>\(slh_shake::Mode::Sign\)\) \{\n"
        r"            RunSignBatchK\([\s\S]*?\n"
        r"        \} else \{\n"
        r"            RunVerifyBatchK\([\s\S]*?\n"
        r"        \}\n",
        re.M,
    )

    def repl_batch(m: re.Match[str]) -> str:
        block = m.group(0)
        kg_m = re.search(
            r"if \(mode == static_cast<uint32_t>\(slh_shake::Mode::Keygen\)\) \{[\s\S]*?\n        \}",
            block,
        )
        sg_m = re.search(
            r"else if \(mode == static_cast<uint32_t>\(slh_shake::Mode::Sign\)\) \{[\s\S]*?\n        \}",
            block,
        )
        vf_m = re.search(r"else \{\n            RunVerifyBatchK[\s\S]*?\n        \}", block)
        if not (kg_m and sg_m and vf_m):
            return block
        kg = "        " + kg_m.group(0) + "\n"
        sg = "        " + sg_m.group(0).replace("else if", "if", 1) + "\n"
        vf = (
            "        "
            + vf_m.group(0).replace(
                "else {",
                "if (mode == static_cast<uint32_t>(slh_shake::Mode::Verify)) {",
                1,
            )
            + "\n"
        )
        return IF0 + kg + ENDIF + IF2 + sg + ENDIF + IF3 + vf + ENDIF

    text, _n = batch_arm.subn(repl_batch, text, count=1)
    return text


def gate_serial_for_loop(text: str) -> str:
    """Replace serial for-loop mode chain with OP-gated independent ifs."""
    if "F205_FACE_SERIAL" in text:
        return text
    # Find the for (uint32_t j = 0; j < batchK; ++j) { ... mode chain ... } just before kernel end
    pat = re.compile(
        r"(    for \(uint32_t j = 0; j < batchK; \+\+j\) \{\n"
        r"        __gm__ uint8_t \*gKey = gKey0 \+ j \* kKeyStride;\n"
        r"        __gm__ uint8_t \*gSig = gSig0 \+ j \* slh_shake::kMaxSig;\n"
        r"        __gm__ uint8_t \*gAux = gAux0 \+ j \* kAuxStride;\n"
        r"        __gm__ uint32_t \*gMeta = gMeta0 \+ j \* kMetaStrideWords;\n"
        r"\n"
        r")([\s\S]*?)(\n    \}\n\})",
        re.M,
    )
    m = pat.search(text)
    if not m:
        return text
    head, body, tail = m.group(1), m.group(2), m.group(3)
    # Arms may be `if (...) {` or `} else if (...) {` (brace-else-if on one line).
    arms: dict[str, str] = {}
    for mm in re.finditer(
        r"(?:^|\n)(?P<prefix>[ \t]*\} else if|[ \t]*if) "
        r"\(mode == static_cast<uint32_t>\(slh_shake::Mode::(?P<name>Keygen|Wots|Sign|Verify)\)\) "
        r"(?P<br>\{)",
        body,
    ):
        name = mm.group("name")
        brace_at = mm.start("br")
        depth = 0
        end = None
        for i in range(brace_at, len(body)):
            c = body[i]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    end = i + 1
                    break
        if end is None:
            continue
        arm_body = body[brace_at:end]
        arms[name] = (
            f"        if (mode == static_cast<uint32_t>(slh_shake::Mode::{name})) "
            f"{arm_body}\n"
        )

    if not arms:
        return text
    out = ["    /* F205_FACE_SERIAL */\n", head]
    for name, guard in (("Keygen", IF0), ("Wots", IF0), ("Sign", IF2), ("Verify", IF3)):
        if name in arms:
            out.append(guard + arms[name] + ENDIF)
    out.append(tail)
    return text[: m.start()] + "".join(out) + text[m.end() :]


def strip_sha2_modes(text: str) -> str:
    if "F205_FACE_WRAP:sha2_keygen" in text:
        return text

    def wrap_mode(body: str, mode_name: str, guard: str, marker: str) -> str:
        pat = re.compile(
            rf"(    if \(mode == static_cast<uint32_t>\(slh_sha2::Mode::{mode_name}\)\) \{{[\s\S]*?\n    \}}\n)",
            re.M,
        )
        m = pat.search(body)
        if not m or marker in m.group(1):
            return body
        wrapped = f"/* {marker} */\n{guard}{m.group(1)}{ENDIF}"
        return body[: m.start()] + wrapped + body[m.end() :]

    text = wrap_mode(text, "Keygen", IF0, "F205_FACE_WRAP:sha2_keygen")
    text = wrap_mode(text, "Wots", IF0, "F205_FACE_WRAP:sha2_wots")
    text = wrap_mode(text, "Sign", IF2, "F205_FACE_WRAP:sha2_sign")
    text = wrap_mode(text, "Verify", IF3, "F205_FACE_WRAP:sha2_verify")
    return text


def _split_three_mode_chain(block: str, u_suffix: bool) -> tuple[str, str, str] | None:
    """Split `if (mode==0||1){} else if (mode==2){} else if (mode==3){}` into three standalone if(true) arms."""
    z = "U" if u_suffix else ""
    # Use regex to find the three braces
    pat = re.compile(
        rf"if \(mode == 0{z} \|\| mode == 1{z}\) (\{{[\s\S]*?\n    \}}) "
        rf"else if \(mode == 2{z}\) (\{{[\s\S]*?\n    \}}) "
        rf"else if \(mode == 3{z}\) (\{{[\s\S]*?\n    \}})",
        re.M,
    )
    m = pat.search(block.strip())
    if not m:
        return None
    kg = f"    if (true) {m.group(1)}\n"
    sg = f"    if (true) {m.group(2)}\n"
    vf = f"    if (true) {m.group(3)}\n"
    return kg, sg, vf


def strip_main_mode_branches(text: str, op: int) -> str:
    if "F205_FACE_HOST" in text:
        return text

    def apply_chain(label: str, u_suffix: bool, after_marker: str | None = None) -> None:
        nonlocal text
        z = "U" if u_suffix else ""
        pat = re.compile(
            rf"(    if \(mode == 0{z} \|\| mode == 1{z}\) \{{[\s\S]*?\n    \}} "
            rf"else if \(mode == 2{z}\) \{{[\s\S]*?\n    \}} "
            rf"else if \(mode == 3{z}\) \{{[\s\S]*?\n    \}}\n)",
            re.M,
        )
        m = pat.search(text)
        if not m:
            return
        parts = _split_three_mode_chain(m.group(1), u_suffix)
        if not parts:
            return
        kg, sg, vf = parts
        piece = f"    /* F205_FACE_HOST: {label} */\n"
        if op == 0:
            piece += IF0 + kg + ENDIF
        elif op == 2:
            piece += IF2 + sg + ENDIF
        else:
            piece += IF3 + vf + ENDIF
        text = text[: m.start()] + piece + text[m.end() :]

    apply_chain("input load", False)
    apply_chain("exact D2H", True)
    apply_chain("pack standard outputs", False)
    return text


def patch_shake_cpp(path: Path) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    for fn, guard in SHAKE_FNS:
        text = wrap_fn_block(text, fn, guard)
    text = gate_shake_dispatch(text)
    text = gate_serial_for_loop(text)
    if "编译面按 F205_INTERNAL_OP 裁剪" not in text:
        text = text.replace(
            " * @brief AscendC AIV：SLH-DSA-SHAKE 六参数 KeyGen / WOTS / Sign / Verify。\n",
            " * @brief AscendC AIV：SLH-DSA-SHAKE internal 算子（编译面按 F205_INTERNAL_OP 裁剪）。\n",
            1,
        )
    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def patch_sha2_cpp(path: Path) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    text = strip_sha2_modes(text)
    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def patch_main(path: Path, op: int) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    if "F205_HOST_LAYER" not in text:
        text = text.replace(
            "int32_t main(",
            "/* F205_HOST_LAYER: [host_api]=I/O+契约；[orch]=graph/shard/async/T_io — KernelLaunch，非 CANN op_host */\n"
            "int32_t main(",
            1,
        )
    text = strip_main_mode_branches(text, op)
    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def main() -> int:
    n_shake = n_sha2 = n_main = 0
    for tree in TREES:
        op = op_of(tree)
        sk = tree / "aiv_slh_keygen.cpp"
        if sk.is_file() and patch_shake_cpp(sk):
            n_shake += 1
        s2 = tree / "aiv_slh_sha2.cpp"
        if s2.is_file() and patch_sha2_cpp(s2):
            n_sha2 += 1
        main_cpp = tree / "main.cpp"
        if main_cpp.is_file() and patch_main(main_cpp, op):
            n_main += 1
    print(f"patched shake_cpp={n_shake} sha2_cpp={n_sha2} main={n_main} trees={len(TREES)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
