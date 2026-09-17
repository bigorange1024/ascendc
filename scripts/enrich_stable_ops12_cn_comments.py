#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""为 stable Ops12 补强中文注释（不改业务逻辑）。"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STABLE = ROOT / "examples/stable/ml-kem/ml-kem-1024"
OPS = (
    "pke-keygen",
    "pke-encrypt",
    "pke-decrypt",
    "kem-keygen",
    "kem-encaps",
    "kem-decaps",
)
OP_CN = {
    "pke-keygen": "PKE KeyGen（FIPS 203 Alg.13）",
    "pke-encrypt": "PKE Encrypt（FIPS 203 Alg.14）",
    "pke-decrypt": "PKE Decrypt（FIPS 203 Alg.15）",
    "kem-keygen": "KEM KeyGen（FIPS 203 Alg.16）",
    "kem-encaps": "KEM Encaps（FIPS 203 Alg.17）",
    "kem-decaps": "KEM Decaps（FIPS 203 Alg.18）",
}
MARK = "【注释补强 · 2026-09-17】"


def cases():
    for route in ("cube", "aiv"):
        for op in OPS:
            name = f"stable-fips203-mlkem-{op}-{route}-ntt-k4"
            yield route, op, STABLE / f"{route}-ntt" / name


def insert_after_comment_convention(text: str, block: str) -> str:
    if MARK in text:
        return text
    lines = text.splitlines(keepends=True)
    for i, line in enumerate(lines):
        if "注释约定" in line:
            lines.insert(i + 1, block if block.endswith("\n") else block + "\n")
            return "".join(lines)
    # fallback after coding line or line 8
    idx = 8 if len(lines) > 8 else len(lines)
    for i, line in enumerate(lines):
        if "coding" in line:
            idx = i + 1
            break
    lines.insert(idx, block if block.endswith("\n") else block + "\n")
    return "".join(lines)


def ensure_main_doc(text: str, doc: str) -> str:
    def repl(m: re.Match[str]) -> str:
        after = text[m.end() : m.end() + 80]
        if '"""' in after[:40] or "'''" in after[:40]:
            return m.group(0)
        return m.group(0) + f'    """{doc}"""\n'

    return re.sub(r"^def main\([^)]*\):\n", repl, text, count=1, flags=re.M)


def enrich_py_verify(path: Path, route: str, op: str) -> bool:
    old = path.read_text(encoding="utf-8")
    if MARK in old:
        return False
    block = (
        f"# {MARK}\n"
        f"# 本文件：{OP_CN[op]} · 路线 {route}-ntt 的 Host 对拍脚本。\n"
        f"# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。\n"
        f"# 权威：liboqs（与设备核不同源）；失败返回非 0，供 run.sh 门禁。\n"
        f"# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。\n"
    )
    text = insert_after_comment_convention(old, block)
    text = text.replace(
        '"""Walk up to ascendc repo root (AGENTS.md + scripts/)."""',
        '"""自本脚本向上定位仓库根（须含 AGENTS.md 与 scripts/）。"""',
    )
    text = ensure_main_doc(text, f"【main】对拍 {OP_CN[op]} 设备输出 vs liboqs golden；通过返回 0。")

    # 分段注释：在常见语句前插入（仅首次）
    injects = [
        (
            re.compile(r"^(\s*)(backend_path\s*=|bp\s*=|backend\s*=)", re.M),
            r"\1# —— 读交叉后端标记（防假绿）——\n\1\2",
        ),
        (
            re.compile(r"^(\s*)((?:dst|got|a|k|m_got)\s*=\s*np\.fromfile)", re.M),
            r"\1# —— 读设备产物（uint8 原始字节）——\n\1\2",
        ),
        (
            re.compile(r"^(\s*)((?:golden|kg|b|m_gold)\s*=\s*np\.fromfile)", re.M),
            r"\1# —— 读 liboqs golden——\n\1\2",
        ),
        (
            re.compile(r"^(\s*)(ok_ek,|ok_dk,|pass_io\s*=|rc\s*=\s*0)", re.M),
            r"\1# —— 开始逐项对拍——\n\1\2",
        ),
    ]
    for cre, repl in injects:
        if cre.search(text):
            text = cre.sub(repl, text, count=1)

    if text != old:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def enrich_py_gen(path: Path, route: str, op: str) -> bool:
    old = path.read_text(encoding="utf-8")
    if MARK in old:
        return False
    block = (
        f"# {MARK}\n"
        f"# 本文件：{OP_CN[op]} · 路线 {route}-ntt 的 Host 输入/golden 生成器。\n"
        f"# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。\n"
        f"# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。\n"
        f"# 调用方：run.sh（编译/执行前）；失败须非 0 退出。\n"
    )
    text = insert_after_comment_convention(old, block)
    text = text.replace(
        '"""Walk up to ascendc repo root (AGENTS.md + scripts/)."""',
        '"""自本脚本向上定位仓库根（须含 AGENTS.md 与 scripts/）。"""',
    )
    text = ensure_main_doc(text, f"【main】生成 {OP_CN[op]} 生产输入与 liboqs golden。")

    injects = [
        (
            re.compile(r"^(\s*)(fix\s*=)", re.M),
            r"\1# —— 步骤1：liboqs 夹具目录（权威种子/密钥材料）——\n\1\2",
        ),
        (
            re.compile(r"^(\s*)(generate_fixture\()", re.M),
            r"\1# —— 步骤1：生成 liboqs fixture——\n\1\2",
        ),
        (
            re.compile(r"^(\s*)(tables\s*=)", re.M),
            r"\1# —— 步骤2：从 generated/tables.hpp 抽出静态 NTT LUT——\n\1\2",
        ),
        (
            re.compile(r"^(\s*)(inp\s*=\s*CASE\s*/\s*\"input\")", re.M),
            r"\1# —— 步骤3：准备 input/output 目录——\n\1\2",
        ),
        (
            re.compile(r"^(\s*)\(\s*inp\s*/\s*\"d\.bin\"\s*\)\.write_bytes", re.M),
            r'\1# —— 步骤4：写生产输入 d[32]（禁写中间态）——\n\1(inp / "d.bin").write_bytes',
        ),
        (
            re.compile(r"^(\s*)(roots\.tofile|.*\.tofile\(\s*inp)", re.M),
            r"\1# —— 步骤5：写静态 LUT 到 input/——\n\1\2",
        ),
        (
            re.compile(r"^(\s*).*golden.*write_bytes", re.M),
            r"\1# —— 步骤6：落盘 liboqs golden（对拍权威）——\n\g<0>",
        ),
    ]
    for cre, repl in injects:
        if cre.search(text):
            text = cre.sub(repl, text, count=1)

    path.write_text(text, encoding="utf-8")
    return True


def enrich_main_cpp(path: Path, route: str, op: str) -> bool:
    old = path.read_text(encoding="utf-8")
    mark = "【注释补强 · 2026-09-17 · Host 分段】"
    if mark in old:
        return False
    block = (
        f"\n/**\n"
        f" * {mark}\n"
        f" * 算子：{OP_CN[op]} · {route}-ntt\n"
        f" * Host 只做：读生产输入+静态 LUT → H2D → launch×1 → D2H 生产输出 → 落盘。\n"
        f" * 禁止：Host 代算密码学写回 output/；中间态 bin 不作交付契约。\n"
        f" * 对拍：run.sh → scripts/verify_result.py（vs liboqs）。\n"
        f" */\n"
    )
    matches = list(re.finditer(r"\*/\n", old))
    if len(matches) >= 2:
        pos = matches[1].end()
        text = old[:pos] + block + old[pos:]
    elif matches:
        pos = matches[0].end()
        text = old[:pos] + block + old[pos:]
    else:
        text = block + old

    # one-shot body markers（注释必须在语句前独立成行，禁止插入 if (!ReadFile 中间）
    if "Host 读入生产输入" not in text and 'ReadFile("./input/' in text:
        text = text.replace(
            'ReadFile("./input/',
            '// —— Host 读入生产输入/静态 LUT ——\n    ReadFile("./input/',
            1,
        )
    if "落盘生产输出供 verify" not in text and 'WriteFile("./output/' in text:
        text = text.replace(
            'WriteFile("./output/',
            '// —— 落盘生产输出供 verify ——\n    WriteFile("./output/',
            1,
        )
    text = text.replace("aclrtMemcpyHostToDevice", "/* H2D */ aclrtMemcpyHostToDevice", 1)
    text = text.replace("aclrtMemcpyDeviceToHost", "/* D2H */ aclrtMemcpyDeviceToHost", 1)

    # 禁止对 aclrtlaunch_/ICPU_RUN_KF 做正则插入（会误伤 #include "aclrtlaunch_*.h"）

    path.write_text(text, encoding="utf-8")
    return True


def enrich_kernel(path: Path, route: str, op: str) -> bool:
    old = path.read_text(encoding="utf-8")
    mark = "【注释补强 · 核入口分段】"
    if mark in old:
        return False
    note = (
        f"\n    // {mark}{OP_CN[op]} · {route}-ntt\n"
        f"    // 单 launch 全链；中间态仅 GM/UB。分段见 *_phase.hpp / Run() 内「——」条。\n"
    )
    m = re.search(r"KERNEL_TASK_TYPE_DEFAULT\([^)]*\);\n", old)
    if m:
        text = old[: m.end()] + note + old[m.end() :]
        path.write_text(text, encoding="utf-8")
        return True
    # aiv class Run：after pipe.InitBuffer first block — skip if too risky
    if "class Aiv" in old or "class " in old:
        m2 = re.search(r"(__aicore__ inline void Run\([^{]*\{)\n", old)
        if m2:
            text = old[: m2.end()] + note + old[m2.end() :]
            path.write_text(text, encoding="utf-8")
            return True
    return False


def enrich_aiv_func(path: Path) -> bool:
    if not path.is_file():
        return False
    old = path.read_text(encoding="utf-8")
    mark = "【注释补强 · AivSplit/AivMerge】"
    if mark in old:
        return False
    block = (
        f"\n/**\n"
        f" * {mark}\n"
        f" * Vector 侧 digit 拆分 / Barrett 合并（供 cube-ntt Mmad 的 int8 平面）。\n"
        f" * AivSplit*：int32 系数 → 低位 digit；AivMerge*：乘加结果收回 q=3329 系数。\n"
        f" * 同步：DataCopy 后须 Que 或 PipeBarrier，禁止 MTE2 后立刻 Scalar GetValue。\n"
        f" * 本文件已 vendored；运行时禁止再外链 thirdparty。\n"
        f" */\n"
    )
    text = old.replace("class AivSplit {", block + "class AivSplit {", 1)
    text = text.replace(
        "__aicore__ inline void Init(",
        "/** 【Init】绑定 GM 并分配 UB 队列（长度由 n/bench 决定）。 */\n    __aicore__ inline void Init(",
        1,
    )
    text = text.replace(
        "__aicore__ inline void Process(",
        "/** 【Process】tile 循环：搬运→向量拆分或合并→写回；i 为元素下标。 */\n    __aicore__ inline void Process(",
        1,
    )
    # second class AivSplit2 / AivMerge if present
    if "class AivMerge" in text and mark in text:
        text = text.replace(
            "class AivMerge",
            "/** 【AivMerge】Barrett 合并回系数；与 Split 对称的写回路径。 */\nclass AivMerge",
            1,
        )
    if text != old:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def main() -> None:
    changed: list[str] = []
    for route, op, case in cases():
        v = case / "scripts" / "verify_result.py"
        g = case / "scripts" / "gen_data.py"
        m = case / "main.cpp"
        if v.is_file() and enrich_py_verify(v, route, op):
            changed.append(str(v.relative_to(ROOT)))
        if g.is_file() and enrich_py_gen(g, route, op):
            changed.append(str(g.relative_to(ROOT)))
        if m.is_file() and enrich_main_cpp(m, route, op):
            changed.append(str(m.relative_to(ROOT)))
        for pat in (
            "kg_fused_1.cpp",
            "enc_fused_1.cpp",
            "dn16_decrypt_fused_custom.cpp",
            "kk_fused_1.cpp",
            "dp07_decaps_fused_1.cpp",
            "aiv_pke_keygen.cpp",
            "aiv_encrypt.cpp",
            "aiv_decrypt.cpp",
            "aiv_kem_keygen.cpp",
            "aiv_encaps.cpp",
            "aiv_decaps.cpp",
        ):
            k = case / pat
            if k.is_file() and enrich_kernel(k, route, op):
                changed.append(str(k.relative_to(ROOT)))
        af = case / "aiv_func.hpp"
        if enrich_aiv_func(af):
            changed.append(str(af.relative_to(ROOT)))

    print(f"enriched {len(changed)} files")
    for c in changed:
        print(" ", c)


if __name__ == "__main__":
    main()
