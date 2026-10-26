#!/usr/bin/env python3
"""Parse last [T_io] line from a Host/run log. Prints: tio_us launches N  (or NA NA NA)."""
from __future__ import annotations

import re
import sys
from pathlib import Path

PAT = re.compile(
    r"\[T_io\]\s+us=(\d+)\s+launches=(\d+)(?:\s+syncs=\d+\s+shard=\d+\s+async=\d+\s+graph=\d+\s+N=(\d+))?"
)


def main() -> int:
    if len(sys.argv) < 2:
        print("NA\tNA\tNA")
        return 0
    text = Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace")
    hits = PAT.findall(text)
    if not hits:
        print("NA\tNA\tNA")
        return 0
    us, launches, n = hits[-1]
    print(f"{us}\t{launches}\t{n or '1'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
