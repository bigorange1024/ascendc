#!/usr/bin/env python3
"""Port T23 MULTI_INST (+ T_io) from history KEM probes into examples/stable.

Why: §4 fullchip historically used ascendc-tests/history probes (gitignored).
Unified publishable metric requires stable trees to speak MULTI_INST + [T_io],
same as ML-DSA / F205.

For each of 18 trees (512/768/1024 × keygen/encaps/decaps × aiv/cube):
  - copy functionally-different device sources from history probe
  - replace Host main.cpp from probe, default MULTI_INST=1, inject [T_io]
  - copy scripts/gen_data.py + verify_result.py when present (default N=1)

Idempotent: skips if main already has MULTI_INST + [T_io].
"""
from __future__ import annotations

import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STABLE = ROOT / "examples" / "stable" / "ml-kem"
HIST = ROOT / "ascendc-tests" / "history"

OPS = ("keygen", "encaps", "decaps")
ROUTES = ("aiv", "cube")
PARAMS = {512: "-k2", 768: "-k3", 1024: ""}

KERNEL_BY = {
    ("aiv", "keygen"): "aiv_kem_keygen.cpp",
    ("aiv", "encaps"): "aiv_encaps.cpp",
    ("aiv", "decaps"): "aiv_decaps.cpp",
    ("cube", "keygen"): "kk_fused_1.cpp",
    ("cube", "encaps"): "enc_fused_1.cpp",
    ("cube", "decaps"): "dp07_decaps_fused_1.cpp",
}


def norm_code(t: str) -> str:
    t = re.sub(r"/\*.*?\*/", "", t, flags=re.S)
    t = re.sub(r"//.*?$", "", t, flags=re.M)
    return re.sub(r"\s+", " ", t).strip()


def stable_dir(param: int, route: str, op: str) -> Path:
    parent = STABLE / f"ml-kem-{param}" / f"{route}-ntt"
    matches = sorted(parent.glob(f"*kem-{op}*"))
    if not matches:
        raise FileNotFoundError(f"stable missing {param} {route} {op} under {parent}")
    return matches[0]


def probe_dir(param: int, route: str, op: str) -> Path:
    return HIST / f"probe-f203-{route}-multi-inst-kem-{op}{PARAMS[param]}"


def inject_tio(main: str) -> str:
    """Add chrono + T_io window around launch→sync→std D2H in NPU path."""
    if "[T_io]" in main:
        # still ensure N=nInst in printf
        main = re.sub(
            r"(std::printf\(\"\[T_io\].*?N=%u[^\"]*\"[^\n]*\n\s*static_cast<long long>\(tioUs\),\s*1u,\s*1u,\s*0u,\s*0u,\s*0u,\s*)1u(\);)",
            r"\1nInst\2",
            main,
            count=1,
            flags=re.S,
        )
        return main

    if "#include <chrono>" not in main:
        # before first #if / after last include in head
        mcond = re.search(r"(?m)^#(if|ifdef|ifndef)\b", main)
        head = main[: mcond.start()] if mcond else main[:2000]
        incs = list(re.finditer(r"^#include[^\n]*\n", head, re.M))
        if incs:
            at = incs[-1].end()
            main = main[:at] + "#include <chrono>\n" + main[at:]
        else:
            main = "#include <chrono>\n" + main

    # Find NPU launch
    m = re.search(r"(?m)^([ \t]*)ACLRT_LAUNCH_KERNEL\s*\(", main)
    if not m:
        raise RuntimeError("no ACLRT_LAUNCH_KERNEL in main")
    indent = m.group(1)
    # Insert tIo0 just before launch (skip if already)
    if "tIo0" not in main:
        main = main[: m.start()] + f"{indent}auto tIo0 = std::chrono::steady_clock::now();\n" + main[m.start() :]

    # After synchronize + following D2H block: insert print before first WriteFile in NPU path,
    # or right after last std D2H before WriteFile/Free.
    if "tIo1" in main and "[T_io]" in main:
        return main

    # Prefer: after std D2H, before first output commit (WriteFile / HostWritePacked)
    launch_pos = main.find("ACLRT_LAUNCH_KERNEL")
    wf = re.search(r"(?m)^([ \t]*)if\s*\(\s*!WriteFile", main[launch_pos:])
    if not wf:
        wf = re.search(r"(?m)^([ \t]*)WriteFile\s*\(", main[launch_pos:])
    if not wf:
        wf = re.search(r"(?m)^([ \t]*)if\s*\(\s*!HostWritePacked", main[launch_pos:])
    if not wf:
        wf = re.search(r"(?m)^([ \t]*)HostWritePacked\s*\(", main[launch_pos:])
    if not wf:
        raise RuntimeError("no WriteFile/HostWritePacked after launch to anchor T_io print")
    abs_start = launch_pos + wf.start()
    ind = wf.group(1)
    block = f"""{ind}const auto tIo1 = std::chrono::steady_clock::now();
{ind}const auto tioUs =
{ind}    std::chrono::duration_cast<std::chrono::microseconds>(tIo1 - tIo0).count();
{ind}std::printf("[T_io] us=%lld launches=%u syncs=%u shard=%u async=%u graph=%u N=%u /* 输入已在NPU→标准输出Host可读；不含构图 */\\n",
{ind}            static_cast<long long>(tioUs), 1u, 1u, 0u, 0u, 0u, nInst);
"""
    main = main[:abs_start] + block + main[abs_start:]
    return main


def force_default_multi_inst_one(text: str) -> str:
    """History probes default MULTI_INST=2; Ops12 needs default 1."""
    text = re.sub(
        r"(if\s*\(\s*e\s*==\s*nullptr\s*\|\|\s*e\[0\]\s*==\s*'\\0'\s*\)\s*\{\s*return\s+)2(U?;)",
        r"\g<1>1\2",
        text,
        count=1,
    )
    text = re.sub(
        r'(MULTI_INST\s*=\s*int\(os\.environ\.get\("MULTI_INST",\s*")2("\))',
        r"\g<1>1\2",
        text,
    )
    text = re.sub(
        r"(os\.environ\.get\(\s*[\"']MULTI_INST[\"']\s*,\s*[\"'])2([\"'])",
        r"\g<1>1\g<2>",
        text,
    )
    return text


def copy_functional_sources(st: Path, pr: Path, kernel_name: str) -> list[str]:
    copied: list[str] = []
    # Always take kernel + any hpp/cpp with functional diff (except keep stable CMake/run)
    names = {p.name for p in pr.glob("*.cpp")} | {p.name for p in pr.glob("*.hpp")}
    names -= {"main.cpp"}  # handled separately
    # never copy build artifacts
    for name in sorted(names):
        src, dst = pr / name, st / name
        if not src.is_file() or not dst.is_file():
            # new file from probe (rare)
            if src.is_file() and name == kernel_name:
                shutil.copy2(src, dst)
                copied.append(name + " (new)")
            continue
        if name == kernel_name or norm_code(src.read_text(errors="replace")) != norm_code(
            dst.read_text(errors="replace")
        ):
            shutil.copy2(src, dst)
            copied.append(name)
    return copied


def port_scripts(st: Path, pr: Path) -> list[str]:
    out: list[str] = []
    for name in ("gen_data.py", "verify_result.py"):
        src = pr / "scripts" / name
        if not src.is_file():
            continue
        dst_dir = st / "scripts"
        dst_dir.mkdir(exist_ok=True)
        text = force_default_multi_inst_one(src.read_text(encoding="utf-8", errors="replace"))
        (dst_dir / name).write_text(text, encoding="utf-8")
        out.append(f"scripts/{name}")
    return out


def port_one(param: int, route: str, op: str, dry: bool = False) -> str:
    st = stable_dir(param, route, op)
    pr = probe_dir(param, route, op)
    if not pr.is_dir():
        return f"FAIL missing probe {pr}"
    kernel = KERNEL_BY[(route, op)]
    main_st = st / "main.cpp"
    # idempotent
    if main_st.is_file():
        cur = main_st.read_text(encoding="utf-8", errors="replace")
        if "ParseMultiInst" in cur and "[T_io]" in cur and "nInst" in cur:
            return f"SKIP already MULTI_INST+T_io {st.relative_to(ROOT)}"

    if dry:
        return f"DRY {st.relative_to(ROOT)} <- {pr.relative_to(ROOT)}"

    copied = copy_functional_sources(st, pr, kernel)
    # Host
    main = (pr / "main.cpp").read_text(encoding="utf-8", errors="replace")
    main = force_default_multi_inst_one(main)
    main = inject_tio(main)
    # banner
    banner = (
        "/**\n"
        " * 【stable · MULTI_INST + T_io · 2026-10-26】\n"
        f" * 路径：{st.relative_to(ROOT)}\n"
        " * 自 history T23 探针迁入：blockDim=N 每核/每 AIV 一份完整算子；默认 MULTI_INST=1。\n"
        " * 主口径：[T_io]（input 已在 NPU → 标准输出 Host 可读）；与 F205/DSA 对齐。\n"
        " */\n"
    )
    if "【stable · MULTI_INST + T_io" not in main:
        main = banner + main
    main_st.write_text(main, encoding="utf-8")
    scripts = port_scripts(st, pr)
    return (
        f"OK {st.relative_to(ROOT)} files={copied + ['main.cpp'] + scripts}"
    )


def main(argv: list[str]) -> int:
    dry = "--dry" in argv
    lines = []
    fails = 0
    for param in (512, 768, 1024):
        for op in OPS:
            for route in ROUTES:
                try:
                    msg = port_one(param, route, op, dry=dry)
                except Exception as e:  # noqa: BLE001
                    msg = f"FAIL {param} {route} {op}: {e}"
                    fails += 1
                print(msg)
                lines.append(msg)
                if msg.startswith("FAIL"):
                    fails += 1
    print(f"\nDONE fails={fails} dry={dry}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
