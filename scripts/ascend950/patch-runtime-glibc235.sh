#!/usr/bin/env bash
# 将 ascend950-tests 两个探针的 runtime.tar.gz 内 Host ELF 重绑到 GLIBC≤2.35。
# 设备 .so 不动；可重复执行（已兼容则 no-op）。
#
# Usage:
#   bash scripts/ascend950/patch-runtime-glibc235.sh
#   bash scripts/ascend950/patch-runtime-glibc235.sh --check
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
REBIND="${REPO_ROOT}/scripts/ascend950/host_glibc235_rebind.py"
CHECK_ONLY=0
[[ "${1:-}" == "--check" ]] && CHECK_ONLY=1

TARBALLS=(
  "${REPO_ROOT}/ascend950-tests/probe-f203-mlkem-batch-950/ML-KEM/common/runtime.tar.gz"
  "${REPO_ROOT}/ascend950-tests/probe-f204-mldsa-batch-950/ML-DSA/common/runtime.tar.gz"
)

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT

patch_one() {
  local tar_path="$1"
  local work="$tmpdir/$(echo "$tar_path" | sha256sum | awk '{print $1}')"
  mkdir -p "$work"
  echo "==> $tar_path"
  python3 - "$tar_path" "$work" "$REBIND" "$CHECK_ONLY" <<'PY'
import sys, tarfile, tempfile, os
from pathlib import Path

tar_path, work, rebind, check_only = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4] == "1"

# 保留原成员顺序与路径（无 ./ 前缀）
with tarfile.open(tar_path, "r:gz") as archive:
    members = [m for m in archive.getmembers() if m.isfile()]
    names = [m.name for m in members]
    archive.extractall(work)

hosts = []
for name in names:
    base = Path(name).name
    if base in {
        "pqc_mlkem_npu_throughput_benchmark",
        "pqc_mldsa_npu_throughput_benchmark",
        "pqc_mldsa_npu_batch_benchmark",
    }:
        hosts.append(work / name)

if not hosts:
    raise SystemExit(f"ERROR: no Host ELF in {tar_path}")

import subprocess
cmd = [sys.executable, str(rebind)]
if check_only:
    cmd.append("--check")
cmd += [str(h) for h in hosts]
rc = subprocess.call(cmd)
if check_only:
    sys.exit(rc)

# 重打包：同名成员、原顺序
out = work.parent / (work.name + "-out.tar.gz")
with tarfile.open(out, "w:gz") as archive:
    for name in names:
        archive.add(work / name, arcname=name)
os.replace(out, tar_path)
print(f"patched {tar_path}")
# 再 check 解出的副本
sys.exit(subprocess.call([sys.executable, str(rebind), "--check"] + [str(h) for h in hosts]))
PY
}

rc=0
for t in "${TARBALLS[@]}"; do
  if [[ ! -f "$t" ]]; then
    echo "ERROR: missing $t" >&2
    rc=1
    continue
  fi
  if ! patch_one "$t"; then
    rc=1
  fi
done
exit "$rc"
