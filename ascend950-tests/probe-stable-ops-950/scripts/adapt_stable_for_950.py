#!/usr/bin/env python3
"""Adapt migrated stable run.sh / CMakeLists for Ascend950 + CANN 9.1.

Idempotent. Does not touch examples/stable originals.
"""
from __future__ import annotations

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEFAULT_SOC = "Ascend950PR_9599"
MARKER = "ASCEND950_STABLE_OPS_ADAPT"

RUN_SH_HEADER = f"""# [{MARKER}] Ascend950 probe copy — defaults: SOC={DEFAULT_SOC}, CANN 9.1 via use-cann91.
# 禁止用 Ascend910* 的 npu/sim 冒充本树验收。FAIL_FAST 由上层矩阵脚本保证。
"""


def find_repo_root(start: pathlib.Path) -> pathlib.Path:
    for p in [start, *start.parents]:
        if (p / "scripts" / "ascend950" / "use-cann91.sh").is_file():
            return p
    raise SystemExit("repo root with scripts/ascend950/use-cann91.sh not found")


def patch_run_sh(path: pathlib.Path, repo: pathlib.Path) -> bool:
    del repo  # REPO_ROOT inside run.sh is authoritative
    text = path.read_text(encoding="utf-8")
    orig = text

    if MARKER not in text:
        if text.startswith("#!"):
            nl = text.find("\n")
            text = text[: nl + 1] + RUN_SH_HEADER + text[nl + 1 :]
        else:
            text = "#!/bin/bash\n" + RUN_SH_HEADER + text

    # default SOC
    text = re.sub(
        r'SOC_VERSION="Ascend910B[0-9]"',
        f'SOC_VERSION="{DEFAULT_SOC}"',
        text,
    )
    text = re.sub(
        r"SOC_VERSION=\{SOC_VERSION:-Ascend910B[0-9]\}",
        f"SOC_VERSION=${{SOC_VERSION:-{DEFAULT_SOC}}}",
        text,
    )

    # Inject CANN 9.1 after REPO_ROOT is known, before env.sh
    cann_block = f"""
# --- {MARKER}: force CANN 9.1 sidecar for 950 track ---
if [[ "${{ASCENDC_TRACK:-}}" != "ascend950" ]]; then
  # shellcheck source=/dev/null
  source "${{REPO_ROOT}}/scripts/ascend950/use-cann91.sh"
fi
export ASCENDC_TRACK=ascend950
export ASCENDC_CASE_SUPPORTS_NPU=1
# Reject accidental 910 SoC on this probe (override with ALLOW_910_SOC=1)
if [[ "${{ALLOW_910_SOC:-0}}" != "1" && "${{SOC_VERSION:-}}" == Ascend910* ]]; then
  echo "[ERROR] SOC_VERSION=${{SOC_VERSION}} looks like 910; this probe defaults to {DEFAULT_SOC}." >&2
  echo "        Pass -v {DEFAULT_SOC} or set ALLOW_910_SOC=1 only for local experiments." >&2
  exit 2
fi
# --- end {MARKER} ---
"""
    if f"# --- {MARKER}: force CANN 9.1" not in text:
        m = re.search(
            r'^(\s*# shellcheck[^\n]*\n)?\s*source "\$\{{REPO_ROOT\}}/scripts/env\.sh"',
            text,
            re.M,
        )
        if not m:
            m = re.search(
                r'^(\s*# shellcheck[^\n]*\n)?\s*source "\$\{{REPO_ROOT\}}/scripts/runtime_env\.sh"',
                text,
                re.M,
            )
        if m:
            text = text[: m.start()] + cann_block + "\n" + text[m.start() :]
        else:
            m2 = re.search(r"^REPO_ROOT=.*\n", text, re.M)
            if m2:
                text = text[: m2.end()] + cann_block + text[m2.end() :]
            else:
                print(f"[warn] no insert point in {path}", file=sys.stderr)

    # Help text mentions 910 -> also note 950
    text = text.replace(
        "bash run.sh -r cpu -v Ascend910B4",
        f"bash run.sh -r npu -v {DEFAULT_SOC}   # 950PR; cpu/sim not acceptance",
    )

    if text != orig:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def patch_cmake(path: pathlib.Path) -> bool:
    text = path.read_text(encoding="utf-8")
    orig = text
    text2, n = re.subn(
        r'set\(SOC_VERSION "Ascend910B[0-9]" CACHE STRING "system on chip type"\)',
        f'set(SOC_VERSION "{DEFAULT_SOC}" CACHE STRING "system on chip type")',
        text,
        count=1,
    )
    if n and text2 != orig:
        path.write_text(text2, encoding="utf-8")
        return True
    return False


def main() -> int:
    repo = find_repo_root(ROOT)
    changed = 0
    for run in sorted(ROOT.rglob("run.sh")):
        if patch_run_sh(run, repo):
            changed += 1
            print(f"[run.sh] {run.relative_to(ROOT)}")
    for cm in sorted(ROOT.rglob("CMakeLists.txt")):
        if patch_cmake(cm):
            changed += 1
            print(f"[cmake]  {cm.relative_to(ROOT)}")
    print(f"done; files changed this pass≈{changed} (idempotent re-runs ok)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
