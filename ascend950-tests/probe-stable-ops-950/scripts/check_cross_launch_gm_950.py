#!/usr/bin/env python3
"""Ascend950PR · 跨 Host launch GM 可见性静态门禁。

背景：950PR 上 launch A 用标量 `__gm__` / 逐元素 CopyLocalToGm 写入、
Host sync 后 launch B 再读，B 常读到空/旧数据（sign 挂死 / verify false-reject /
keygen pk mismatch）。跨 launch 落盘必须走 DataCopy（CopyWordsToGm / StorePolyToGm）。

本脚本扫描 probe-stable-ops-950 下「多 launch」用例，对 Prep/Shard/Store* 辅助函数中
仍用标量 GM 写且未见 CopyWordsToGm 的路径报 FAIL。

Usage:
  python3 scripts/check_cross_launch_gm_950.py
  python3 scripts/check_cross_launch_gm_950.py --root ml-dsa
  python3 scripts/check_cross_launch_gm_950.py --json
Exit 0 = clean；1 = 发现问题。
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

PROBE = Path(__file__).resolve().parents[1]

MULTI_LAUNCH_HINTS = re.compile(
    r"kPhasePrep|kPhaseAPoly|APolyShard|PrepSShard|kPhaseAuth|"
    r"kPhaseFors|kPhaseVf|multi-launch|DSA_SIGN_A_SHARD|DSA_VERIFY_A_SHARD|"
    r"DSA_KEYGEN_POLY_SHARD|DSA_KEYGEN_ROW_SHARD|SLH_GRAPH_ORCH",
    re.I,
)

# 跨 launch 写端：函数名启发式
CROSS_WRITE_FN = re.compile(
    r"^(?:__\w+\s+)*"
    r"(?:inline\s+)?"
    r"(?:void|bool|int32_t|uint32_t)\s+"
    r"(?P<name>(?:Sign|Verify|KeyGen|Store|Load)?"
    r"(?:Prep\w*|APolyShard\w*|RowMatvec\w*|Shard\w*|Seed\w*|Rho\w*|"
    r"StoreSeed\w*|StoreRho\w*|StorePoly\w*|UnpackSk\w*|UnpackPk\w*))"
    r"\s*\(",
)

SCALAR_GM_WRITE = re.compile(
    r"CopyLocalToGm\s*\(|"
    r"wsBytes\s*\[[^\]]+\]\s*=|"
    r"__gm__\s+uint8_t\s*\*[^=]+=.*"  # weak; paired with assign below
)

SCALAR_ASSIGN = re.compile(r"\*[a-zA-Z_][\w]*\s*=|[a-zA-Z_][\w]*\[[^\]]+\]\s*=")

SAFE_MARK = re.compile(r"CopyWordsToGm\s*\(|StorePolyToGm\s*\(")

FN_SPLIT = re.compile(
    r"(?=^__aicore__\s+inline\s+void\s+\w+|^inline\s+void\s+\w+|"
    r"^__aicore__\s+inline\s+\w+|^void\s+\w+\s*\()",
    re.M,
)


def is_multi_launch_case(case_dir: Path) -> bool:
    texts: list[str] = []
    for name in ("main.cpp", "README.md", "STATUS.md"):
        p = case_dir / name
        if p.is_file():
            texts.append(p.read_text(encoding="utf-8", errors="ignore"))
    for p in case_dir.glob("*.cpp"):
        texts.append(p.read_text(encoding="utf-8", errors="ignore")[:8000])
    blob = "\n".join(texts)
    if not MULTI_LAUNCH_HINTS.search(blob):
        return False
    # Prefer real multi Launch / phase usage in host
    main = case_dir / "main.cpp"
    if main.is_file():
        mt = main.read_text(encoding="utf-8", errors="ignore")
        launches = len(re.findall(r"\bLaunch\s*\(", mt))
        if launches >= 2 or "kPhase" in mt:
            return True
        # env-gated shard still counts even if Launch count hard to see
        if re.search(r"A_SHARD|POLY_SHARD|ROW_SHARD|GRAPH_ORCH", mt):
            return True
    return bool(MULTI_LAUNCH_HINTS.search(blob))


def iter_functions(text: str) -> list[tuple[str, str, int]]:
    """Return list of (name, body, start_line)."""
    out: list[tuple[str, str, int]] = []
    # crude: split on __aicore__ inline void Name(
    for m in re.finditer(
        r"^((?:__aicore__\s+)?(?:inline\s+)?void\s+(\w+)\s*\([^;]*\)\s*\{)",
        text,
        re.M,
    ):
        name = m.group(2)
        start = m.start()
        # brace match
        i = m.end() - 1
        depth = 0
        j = i
        while j < len(text):
            if text[j] == "{":
                depth += 1
            elif text[j] == "}":
                depth -= 1
                if depth == 0:
                    j += 1
                    break
            j += 1
        body = text[start:j]
        line = text.count("\n", 0, start) + 1
        out.append((name, body, line))
    return out


def _rel(path: Path, root: Path) -> str:
    try:
        return str(path.relative_to(root))
    except ValueError:
        try:
            return str(path.relative_to(PROBE))
        except ValueError:
            return str(path)


def check_case(case_dir: Path, root: Path | None = None) -> list[dict]:
    findings: list[dict] = []
    if not is_multi_launch_case(case_dir):
        return findings
    base = root or PROBE
    headers = list(case_dir.glob("include/*.hpp")) + list(case_dir.glob("*.hpp"))
    for hpp in headers:
        text = hpp.read_text(encoding="utf-8", errors="ignore")
        for name, body, line in iter_functions(text):
            # Only care about write-side / prep / shard helpers
            if not re.search(
                r"Prep|Shard|StoreSeed|StoreRho|StorePoly|UnpackSk|UnpackPk|APoly|RowMatvec",
                name,
                re.I,
            ):
                continue
            # Load* are readers
            if name.startswith("Load"):
                continue
            has_scalar = bool(
                re.search(r"CopyLocalToGm\s*\(", body)
                or re.search(r"wsBytes\s*\[[^\]]+\]\s*=", body)
            )
            has_safe = bool(SAFE_MARK.search(body))
            if has_scalar and not has_safe:
                findings.append(
                    {
                        "case": _rel(case_dir, base),
                        "file": _rel(hpp, base),
                        "function": name,
                        "line": line,
                        "issue": "multi-launch helper uses scalar GM write without CopyWordsToGm/StorePolyToGm",
                    }
                )
    return findings


def discover_cases(root: Path) -> list[Path]:
    cases: list[Path] = []
    for run in root.rglob("run.sh"):
        cases.append(run.parent)
    return sorted(cases)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--root", type=Path, default=PROBE, help="scan root (default: probe root)")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()
    root = args.root if args.root.is_absolute() else (PROBE / args.root)
    if not root.exists():
        print(f"[FATAL] root missing: {root}", file=sys.stderr)
        return 2

    all_findings: list[dict] = []
    multi = 0
    for case in discover_cases(root):
        if not is_multi_launch_case(case):
            continue
        multi += 1
        all_findings.extend(check_case(case, root=root))

    report = {
        "root": str(root),
        "multi_launch_cases": multi,
        "findings": all_findings,
        "ok": len(all_findings) == 0,
    }
    if args.json:
        print(json.dumps(report, indent=2, ensure_ascii=False))
    else:
        print(f"[cross-launch-gm] root={root}")
        print(f"[cross-launch-gm] multi_launch_cases={multi} findings={len(all_findings)}")
        for f in all_findings:
            print(
                f"  FAIL {f['case']} :: {f['file']}:{f['line']} {f['function']} — {f['issue']}"
            )
        if not all_findings:
            print("[cross-launch-gm] PASS")
        else:
            print("[cross-launch-gm] FAIL — fix scalar GM stores or waive with StorePolyToGm/CopyWordsToGm")
    return 0 if not all_findings else 1


if __name__ == "__main__":
    sys.exit(main())
