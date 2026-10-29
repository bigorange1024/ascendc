#!/usr/bin/env python3
"""Parse last [T_io] / [T_pipe] lines from a Host/run log.

Prints: tio_us launches N tpipe_us
Missing fields become NA.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

TIO_PAT = re.compile(
    r"\[T_io\]\s+us=(\d+)\s+launches=(\d+)(?:\s+syncs=\d+\s+shard=\d+\s+async=\d+\s+graph=\d+\s+N=(\d+))?"
)
TPIPE_PAT = re.compile(r"\[T_pipe\]\s+us=(\d+)")


def main() -> int:
    if len(sys.argv) < 2:
        print("NA\tNA\tNA\tNA")
        return 0
    text = Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace")
    tio_hits = TIO_PAT.findall(text)
    tpipe_hits = TPIPE_PAT.findall(text)
    if not tio_hits:
        print(f"NA\tNA\tNA\t{tpipe_hits[-1] if tpipe_hits else 'NA'}")
        return 0
    us, launches, n = tio_hits[-1]
    tpipe = tpipe_hits[-1] if tpipe_hits else "NA"
    print(f"{us}\t{launches}\t{n or '1'}\t{tpipe}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
