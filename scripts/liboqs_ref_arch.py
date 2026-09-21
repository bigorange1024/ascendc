#!/usr/bin/env python3
"""Ensure scripts/liboqs_{pke,kem}_ref match host ELF arch (x86_64 vs aarch64).

Cursor Cloud builds are x86_64; CANNLab is aarch64. Ignored binaries rsynced
from the agent overwrite good remote bins → Exec format error. Call this before
any subprocess to those refs.
"""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
ENSURE_SH = REPO_ROOT / "scripts" / "ensure_host_arch_liboqs_refs.sh"


def ensure_host_arch_liboqs_refs() -> None:
    if not ENSURE_SH.is_file():
        raise SystemExit(f"[liboqs_ref_arch] missing {ENSURE_SH}")
    subprocess.check_call(["bash", str(ENSURE_SH)], cwd=str(REPO_ROOT))


if __name__ == "__main__":
    ensure_host_arch_liboqs_refs()
    sys.exit(0)
