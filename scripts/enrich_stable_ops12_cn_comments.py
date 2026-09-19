#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""为 stable Ops12（1024/768/512）补强中文注释（不改业务逻辑）。

相对 1024 已跑过的 enrich：本脚本额外覆盖 512/768，并加：
  - 文件头「stable 交付副本」横幅（kernel / phase hpp）
  - 核入口 / Host main / gen_data / verify 分段
  - aiv Run 内 Buffer 初始化与阶段条
"""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MARK = "【注释补强 · 2026-09-19】"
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
PARAM = {
    512: {"k": 2, "eta1": 3, "ek_pke": 800, "dk_pke": 768, "ek_kem": 800, "dk_kem": 1632, "c": 768},
    768: {"k": 3, "eta1": 2, "ek_pke": 1184, "dk_pke": 1152, "ek_kem": 1184, "dk_kem": 2400, "c": 1088},
    1024: {"k": 4, "eta1": 2, "ek_pke": 1568, "dk_pke": 1536, "ek_kem": 1568, "dk_kem": 3168, "c": 1568},
}
KERNEL_NAMES = (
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
)


def cases():
    for param, meta in PARAM.items():
        base = ROOT / f"examples/stable/ml-kem/ml-kem-{param}"
        if not base.is_dir():
            continue
        for route in ("cube", "aiv"):
            for op in OPS:
                name = f"stable-fips203-mlkem-{op}-{route}-ntt-k{meta['k']}"
                case = base / f"{route}-ntt" / name
                if case.is_dir():
                    yield param, meta, route, op, case


def banner(param: int, meta: dict, route: str, op: str, rel: str) -> str:
    return (
        f"/**\n"
        f" * {MARK} stable 交付副本\n"
        f" * 路径：{rel}\n"
        f" * 角色：ML-KEM-{param} {OP_CN[op]} · 路线 {route}-ntt（k={meta['k']}，η1={meta['eta1']}）。\n"
        f" * I/O 字节（FIPS 203）：ek_pke={meta['ek_pke']} dk_pke={meta['dk_pke']} "
        f"ek_kem={meta['ek_kem']} dk_kem={meta['dk_kem']} c={meta['c']}。\n"
        f" * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。\n"
        f" * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。\n"
        f" */\n"
    )


def ensure_banner(text: str, block: str) -> str:
    if MARK in text and "stable 交付副本" in text:
        return text
    # insert before first #include or keep existing leading doc and prepend
    m = re.search(r"^#include\b", text, re.M)
    if m:
        return text[: m.start()] + block + text[m.start() :]
    if text.lstrip().startswith("/**"):
        return block + text
    return block + text


def enrich_py_verify(path: Path, param: int, route: str, op: str) -> bool:
    old = path.read_text(encoding="utf-8")
    if MARK in old:
        return False
    block = (
        f"# {MARK}\n"
        f"# 本文件：ML-KEM-{param} {OP_CN[op]} · {route}-ntt 的 Host 对拍脚本。\n"
        f"# 作用：读 output/ 设备产物，与 gen_data 写入的 golden_* 做 max_abs=0 / 逐字节比较。\n"
        f"# 权威：liboqs（与设备核不同源）；失败非 0，供 run.sh 门禁。\n"
        f"# 假绿防护：若存在 cross_backend.txt，须指向 liboqs。\n"
    )
    text = old
    # after coding line
    lines = text.splitlines(keepends=True)
    idx = 0
    for i, line in enumerate(lines):
        if "coding" in line or line.startswith('"""') or line.startswith("'''"):
            idx = i + 1
            break
    lines.insert(idx, block)
    text = "".join(lines)
    text = text.replace(
        '"""Walk up to ascendc repo root (AGENTS.md + scripts/)."""',
        '"""自本脚本向上定位仓库根（须含 AGENTS.md 与 scripts/）。"""',
    )
    if re.search(r"^def main\([^)]*\):\n(?!\s*\"\"\")", text, re.M):
        text = re.sub(
            r"^(def main\([^)]*\):\n)",
            rf'\1    """【main】对拍 ML-KEM-{param} {OP_CN[op]} 设备输出 vs liboqs golden；通过返回 0。"""\n',
            text,
            count=1,
            flags=re.M,
        )
    injects = [
        (re.compile(r"^(\s*)(backend_path\s*=|bp\s*=|backend\s*=)", re.M), r"\1# —— 读交叉后端标记（防假绿）——\n\1\2"),
        (re.compile(r"^(\s*)((?:dst|got|a|k|m_got)\s*=\s*np\.fromfile)", re.M), r"\1# —— 读设备产物（uint8 原始字节）——\n\1\2"),
        (re.compile(r"^(\s*)((?:golden|kg|b|m_gold)\s*=\s*np\.fromfile)", re.M), r"\1# —— 读 liboqs golden——\n\1\2"),
        (re.compile(r"^(\s*)(ok_ek,|ok_dk,|pass_io\s*=|rc\s*=\s*0)", re.M), r"\1# —— 开始逐项对拍——\n\1\2"),
    ]
    for cre, repl in injects:
        if cre.search(text) and "——" not in text[cre.search(text).start() - 40 : cre.search(text).start()]:
            text = cre.sub(repl, text, count=1)
    if text != old:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def enrich_py_gen(path: Path, param: int, route: str, op: str) -> bool:
    old = path.read_text(encoding="utf-8")
    if MARK in old:
        return False
    block = (
        f"# {MARK}\n"
        f"# 本文件：ML-KEM-{param} {OP_CN[op]} · {route}-ntt 的 Host 输入/golden 生成器。\n"
        f"# 流水：SEED/夹具 → input/*.bin（仅生产输入+静态 LUT）→ output/golden_*（liboqs）。\n"
        f"# 禁止：把 Â/ŝ/ê/u/v/FO 中间态写成核输入；golden 必须与设备核不同源。\n"
        f"# 参数组：k={PARAM[param]['k']} η1={PARAM[param]['eta1']}；调用方 run.sh。\n"
    )
    lines = old.splitlines(keepends=True)
    idx = 0
    for i, line in enumerate(lines):
        if "coding" in line:
            idx = i + 1
            break
    lines.insert(idx, block)
    text = "".join(lines)
    text = text.replace(
        '"""Walk up to ascendc repo root (AGENTS.md + scripts/)."""',
        '"""自本脚本向上定位仓库根（须含 AGENTS.md 与 scripts/）。"""',
    )
    if re.search(r"^def main\([^)]*\):\n(?!\s*\"\"\")", text, re.M):
        text = re.sub(
            r"^(def main\([^)]*\):\n)",
            rf'\1    """【main】生成 ML-KEM-{param} {OP_CN[op]} 生产输入与 liboqs golden。"""\n',
            text,
            count=1,
            flags=re.M,
        )
    injects = [
        (re.compile(r"^(\s*)(fix\s*=)", re.M), r"\1# —— 步骤1：liboqs 夹具目录——\n\1\2"),
        (re.compile(r"^(\s*)(generate_fixture\()", re.M), r"\1# —— 步骤1：生成 liboqs fixture——\n\1\2"),
        (re.compile(r"^(\s*)(tables\s*=)", re.M), r"\1# —— 步骤2：抽出静态 NTT LUT——\n\1\2"),
        (re.compile(r"^(\s*)(inp\s*=\s*CASE\s*/\s*\"input\")", re.M), r"\1# —— 步骤3：准备 input/output——\n\1\2"),
    ]
    for cre, repl in injects:
        m = cre.search(text)
        if m and "——" not in text[max(0, m.start() - 60) : m.start()]:
            text = cre.sub(repl, text, count=1)
    path.write_text(text, encoding="utf-8")
    return True


def enrich_main_cpp(path: Path, param: int, meta: dict, route: str, op: str) -> bool:
    old = path.read_text(encoding="utf-8")
    rel = str(path.relative_to(ROOT))
    text = ensure_banner(old, banner(param, meta, route, op, rel))
    mark_h = "【注释补强 · Host 分段】"
    if mark_h not in text:
        block = (
            f"\n/**\n"
            f" * {mark_h}{MARK}\n"
            f" * 算子：ML-KEM-{param} {OP_CN[op]} · {route}-ntt\n"
            f" * Host 只做：读生产输入+静态 LUT → H2D → launch×1 → D2H 生产输出 → 落盘。\n"
            f" * 禁止：Host 代算密码学写回 output/；中间态 bin 不作交付契约。\n"
            f" * 对拍：run.sh → scripts/verify_result.py（vs liboqs）。\n"
            f" */\n"
        )
        matches = list(re.finditer(r"\*/\n", text))
        if len(matches) >= 2:
            pos = matches[1].end()
            text = text[:pos] + block + text[pos:]
        elif matches:
            pos = matches[0].end()
            text = text[:pos] + block + text[pos:]
        else:
            text = block + text
    if "Host 读入生产输入" not in text and 'ReadFile("./input/' in text:
        text = text.replace('ReadFile("./input/', '// —— Host 读入生产输入/静态 LUT ——\n    ReadFile("./input/', 1)
    if "落盘生产输出供 verify" not in text and 'WriteFile("./output/' in text:
        text = text.replace('WriteFile("./output/', '// —— 落盘生产输出供 verify ——\n    WriteFile("./output/', 1)
    if "/* H2D */" not in text:
        text = text.replace("aclrtMemcpyHostToDevice", "/* H2D */ aclrtMemcpyHostToDevice", 1)
    if "/* D2H */" not in text:
        text = text.replace("aclrtMemcpyDeviceToHost", "/* D2H */ aclrtMemcpyDeviceToHost", 1)
    if text != old:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def enrich_kernel(path: Path, param: int, meta: dict, route: str, op: str) -> bool:
    old = path.read_text(encoding="utf-8")
    rel = str(path.relative_to(ROOT))
    text = ensure_banner(old, banner(param, meta, route, op, rel))
    mark = "【注释补强 · 核入口分段】"
    if mark not in text:
        note = (
            f"\n    // {mark}ML-KEM-{param} {OP_CN[op]} · {route}-ntt\n"
            f"    // 单 launch 全链；中间态仅 GM/UB；k={meta['k']} η1={meta['eta1']}。\n"
            f"    // 分段见 *_phase.hpp / Run() 内「——」条；禁 GATE/SoftSync/Host mid-sync。\n"
        )
        m = re.search(r"KERNEL_TASK_TYPE_DEFAULT\([^)]*\);\n", text)
        if m:
            text = text[: m.end()] + note + text[m.end() :]
        else:
            m2 = re.search(r"(__aicore__ inline void Run\([^{]*\{)\n", text)
            if m2:
                text = text[: m2.end()] + note + text[m2.end() :]
    # aiv：Buffer 初始化分段
    if route == "aiv" and "—— UB/Que 缓冲池初始化" not in text and "pipe.InitBuffer" in text:
        text = text.replace(
            "pipe.InitBuffer",
            "// —— UB/Que 缓冲池初始化（单 poly / 表 / workspace；尺寸随 k 与算法变）——\n        pipe.InitBuffer",
            1,
        )
    if route == "aiv" and "—— 绑定 GlobalTensor" not in text and "SetGlobalBuffer" in text:
        text = text.replace(
            "SetGlobalBuffer",
            "// —— 绑定 GlobalTensor（GM 视图；长度按 FIPS 字节/系数）——\n        SetGlobalBuffer",
            1,
        )
    # SyncAll / CrossCore markers for cube
    if route == "cube":
        if "—— 全核 SyncAll" not in text:
            text = re.sub(
                r"^(\s*)AscendC::SyncAll\(\);",
                r"\1// —— 全核 SyncAll：prep 与 compute / 双 AIV 汇合点 ——\n\1AscendC::SyncAll();",
                text,
                count=1,
                flags=re.M,
            )
    if text != old:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def enrich_phase_hpp(path: Path, param: int, meta: dict, route: str, op: str) -> bool:
    if not path.is_file():
        return False
    old = path.read_text(encoding="utf-8")
    rel = str(path.relative_to(ROOT))
    text = ensure_banner(old, banner(param, meta, route, op, rel))
    # ensure param note if missing
    needle = f"ML-KEM-{param}"
    if needle not in text[:800]:
        text = text.replace(
            " */\n",
            f" * 本文件隶属 ML-KEM-{param}（k={meta['k']}）。\n */\n",
            1,
        )
    if "—— DataCopy / Que" not in text and "DataCopy(" in text:
        text = text.replace(
            "DataCopy(",
            "// —— DataCopy：GM↔UB；随后须 Que/PipeBarrier，禁 MTE2 后立刻 Scalar GetValue ——\n    DataCopy(",
            1,
        )
    if text != old:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def enrich_aiv_func(path: Path, param: int, meta: dict, route: str, op: str) -> bool:
    if not path.is_file():
        return False
    old = path.read_text(encoding="utf-8")
    rel = str(path.relative_to(ROOT))
    text = ensure_banner(old, banner(param, meta, route, op, rel))
    mark = "【注释补强 · AivSplit/AivMerge】"
    if mark not in text and "class AivSplit" in text:
        block = (
            f"\n/**\n"
            f" * {mark}\n"
            f" * Vector 侧 digit 拆分 / Barrett 合并（供 cube-ntt Mmad 的 int8 平面）。\n"
            f" * AivSplit*：int32 系数 → 低位 digit；AivMerge*：乘加结果收回 q=3329。\n"
            f" * 同步：DataCopy 后须 Que 或 PipeBarrier。已 vendored；禁外链 thirdparty。\n"
            f" */\n"
        )
        text = text.replace("class AivSplit {", block + "class AivSplit {", 1)
        text = text.replace(
            "__aicore__ inline void Init(",
            "/** 【Init】绑定 GM 并分配 UB 队列（长度由 n/bench 决定）。 */\n    __aicore__ inline void Init(",
            1,
        )
        text = text.replace(
            "__aicore__ inline void Process(",
            "/** 【Process】tile 循环：搬运→向量拆分或合并→写回。 */\n    __aicore__ inline void Process(",
            1,
        )
    if text != old:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def main() -> None:
    # Only thicken 512/768 by default when STABLE_PARAMS set; else all
    only = {int(x) for x in __import__("os").environ.get("STABLE_PARAMS", "512,768").split(",") if x.strip()}
    changed: list[str] = []
    for param, meta, route, op, case in cases():
        if param not in only:
            continue
        v = case / "scripts" / "verify_result.py"
        g = case / "scripts" / "gen_data.py"
        m = case / "main.cpp"
        if v.is_file() and enrich_py_verify(v, param, route, op):
            changed.append(str(v.relative_to(ROOT)))
        if g.is_file() and enrich_py_gen(g, param, route, op):
            changed.append(str(g.relative_to(ROOT)))
        if m.is_file() and enrich_main_cpp(m, param, meta, route, op):
            changed.append(str(m.relative_to(ROOT)))
        for pat in KERNEL_NAMES:
            k = case / pat
            if k.is_file() and enrich_kernel(k, param, meta, route, op):
                changed.append(str(k.relative_to(ROOT)))
        for hpp in case.glob("*_phase.hpp"):
            if enrich_phase_hpp(hpp, param, meta, route, op):
                changed.append(str(hpp.relative_to(ROOT)))
        for hpp in ("aic_func.hpp", "aiv_func.hpp", "basic.hpp", "ntt_vec.hpp", "tiling.h"):
            p = case / hpp
            if p.is_file() and enrich_phase_hpp(p, param, meta, route, op):
                changed.append(str(p.relative_to(ROOT)))
        af = case / "aiv_func.hpp"
        if enrich_aiv_func(af, param, meta, route, op):
            changed.append(str(af.relative_to(ROOT)))

    print(f"enriched {len(changed)} files (params={sorted(only)})")
    for c in changed:
        print(" ", c)


if __name__ == "__main__":
    main()
