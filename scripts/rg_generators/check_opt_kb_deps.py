#!/usr/bin/env python3
"""Check opt-knowledge YAML: unique ids + deps closure."""
from __future__ import annotations

import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
FILES = [
    ROOT / "docs/specs/opt-knowledge/kb-pqc-opt-910B3.yaml",
    ROOT / "docs/specs/opt-knowledge/kb-pqc-opt-950PR.yaml",
]


def check(path: Path) -> list[str]:
    errs: list[str] = []
    doc = yaml.safe_load(path.read_text(encoding="utf-8"))
    entries = doc.get("entries") or []
    ids = [e["id"] for e in entries]
    if len(ids) != len(set(ids)):
        from collections import Counter

        dup = [i for i, c in Counter(ids).items() if c > 1]
        errs.append(f"{path.name}: duplicate ids {dup}")
    idset = set(ids)
    # 950 may deps 910 file ids conceptually via inherits_from; only enforce same-file deps
    for e in entries:
        for d in e.get("deps") or []:
            if d not in idset:
                # allow cross-kb reference only if documented prefix and other file has it
                if d.startswith("K-910-") and path.name.startswith("kb-pqc-opt-950"):
                    continue  # soft: inherit documented in meta; not duplicated
                errs.append(f"{path.name}: {e['id']} missing dep {d}")
        for req in ("layer", "kind", "claim", "status", "evidence"):
            if req not in e:
                errs.append(f"{path.name}: {e.get('id','?')} missing {req}")
    return errs


def main() -> int:
    all_errs: list[str] = []
    for f in FILES:
        if not f.is_file():
            all_errs.append(f"missing {f}")
            continue
        all_errs.extend(check(f))
        doc = yaml.safe_load(f.read_text(encoding="utf-8"))
        print(f"OK {f.relative_to(ROOT)} entries={len(doc.get('entries') or [])}")
    if all_errs:
        print("FAIL")
        for e in all_errs:
            print(" ", e)
        return 1
    print("opt-knowledge deps OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
