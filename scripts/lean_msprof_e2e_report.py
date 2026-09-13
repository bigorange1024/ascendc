#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""从 lean msprof CSV 汇总 2-launch 算子端到端时间。

权威口径（与 graph-tests/launch-reduce-ops/COMMON.md / npu_msprof_summarize.py 一致）：
  * 主指标 e2e_compute_us = Σ Task Duration（各 kernel Task Duration 之和）
    —— 即 msprof 打出的算子设备计算端到端，2-launch 不是只能拆开报。
  * 辅指标 e2e_span_us = L1.duration + L2.wait + L2.duration
    —— 含两 launch 之间调度空隙（Task Wait）。

用法：
  python3 scripts/lean_msprof_e2e_report.py path/to/op_summary*.csv
  python3 scripts/lean_msprof_e2e_report.py --statistic path/to/op_statistic*.csv
"""

from __future__ import annotations

import argparse
import csv
import json
import sys
from pathlib import Path
from typing import Dict, List, Optional, Tuple


def _norm(s: str) -> str:
    return " ".join(s.strip().lower().replace("µ", "u").replace("μ", "u").split())


def _f(row: Dict[str, str], *needles: str) -> Optional[float]:
    for k, v in row.items():
        nk = _norm(k)
        if any(n in nk for n in needles):
            try:
                return float(str(v).replace(",", "").split()[0])
            except (TypeError, ValueError):
                return None
    return None


def _name(row: Dict[str, str]) -> str:
    for k, v in row.items():
        nk = _norm(k)
        if nk in ("op name", "op type", "kernel name", "name") or "op name" in nk or "op type" in nk:
            return str(v).strip()
    return ""


def summarize_op_summary(path: Path) -> Dict[str, float]:
    with path.open(newline="", encoding="utf-8", errors="replace") as fh:
        rows = [{_norm(k): v for k, v in r.items()} for r in csv.DictReader(fh)]
    # restore original-ish access via helper on raw
    with path.open(newline="", encoding="utf-8", errors="replace") as fh:
        raw_rows = list(csv.DictReader(fh))

    kernels: List[Tuple[str, float, float]] = []
    for r in raw_rows:
        name = _name(r)
        if not name or name.upper() in ("N/A",):
            continue
        # skip profiling markers
        low = name.lower()
        if "profiling" in low or "place_holder" in low:
            continue
        dur = _f(r, "task duration", "duration(us)", "duration (us)")
        wait = _f(r, "task wait", "wait time") or 0.0
        if dur is None:
            continue
        kernels.append((name, dur, wait))

    if not kernels:
        raise SystemExit(f"no kernel rows in {path}")

    sigma = sum(d for _, d, _ in kernels)
    # chronological span approx: sum(dur) + sum(wait of non-first)
    span = kernels[0][1] + sum(d + w for _, d, w in kernels[1:])
    out = {
        "source": str(path),
        "num_kernels": float(len(kernels)),
        "e2e_compute_us": sigma,
        "e2e_span_us": span,
        "inter_launch_wait_us": sum(w for _, _, w in kernels),
    }
    for i, (n, d, w) in enumerate(kernels):
        out[f"k{i}_name"] = n  # type: ignore[assignment]
        out[f"k{i}_duration_us"] = d
        out[f"k{i}_wait_us"] = w
    return out  # type: ignore[return-value]


def summarize_op_statistic(path: Path) -> Dict[str, float]:
    with path.open(newline="", encoding="utf-8", errors="replace") as fh:
        raw_rows = list(csv.DictReader(fh))
    total = 0.0
    parts = []
    for r in raw_rows:
        name = _name(r)
        if not name:
            continue
        t = _f(r, "total time", "avg time", "task duration")
        if t is None:
            continue
        parts.append((name, t))
        total += t
    if not parts:
        raise SystemExit(f"no rows in {path}")
    out: Dict[str, float] = {
        "source": str(path),  # type: ignore[dict-item]
        "num_kernels": float(len(parts)),
        "e2e_compute_us": total,
    }
    for i, (n, t) in enumerate(parts):
        out[f"k{i}_name"] = n  # type: ignore[assignment]
        out[f"k{i}_duration_us"] = t
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("csv", nargs="*", help="op_summary*.csv paths")
    ap.add_argument("--statistic", action="append", default=[], help="op_statistic*.csv")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()
    reports = []
    for p in args.csv:
        reports.append(summarize_op_summary(Path(p)))
    for p in args.statistic:
        reports.append(summarize_op_statistic(Path(p)))
    if not reports:
        ap.print_help()
        return 2
    if args.json:
        print(json.dumps(reports, indent=2, ensure_ascii=False))
    else:
        for r in reports:
            print(f"=== {r.get('source')} ===")
            print(f"kernels={int(r['num_kernels'])}")
            i = 0
            while f"k{i}_name" in r:
                print(
                    f"  [{i}] {r[f'k{i}_name']}: duration={r[f'k{i}_duration_us']:.3f} us"
                    + (f" wait={r[f'k{i}_wait_us']:.3f} us" if f'k{i}_wait_us' in r else "")
                )
                i += 1
            print(f"E2E_COMPUTE_US (Σ Task Duration, 主指标) = {r['e2e_compute_us']:.3f}")
            if "e2e_span_us" in r:
                print(f"E2E_SPAN_US   (含 launch 间 wait)     = {r['e2e_span_us']:.3f}")
                print(f"INTER_LAUNCH_WAIT_US                 = {r['inter_launch_wait_us']:.3f}")
            print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
