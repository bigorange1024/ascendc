#!/usr/bin/env bash
# SIM：六参数 WOTS leaf0（轻量路径；全量 keygen/sign 很重）
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
LOG="${1:-/opt/cursor/artifacts/sha2-sim-wots-matrix.log}"
: >"$LOG"
export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-3600}"
for P in 128f 192s 128s 192f 256s 256f; do
  echo "===== SIM wots $P $(date -u +%H:%M:%S) =====" | tee -a "$LOG"
  SLH_PARAM=$P SLH_MODE=wots bash run.sh -r sim -v Ascend910B4 2>&1 | tee -a "$LOG" | tail -20
done
echo "===== DONE $(date -u +%H:%M:%S) =====" | tee -a "$LOG"
