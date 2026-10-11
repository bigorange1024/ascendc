#!/usr/bin/env bash
# CPU：六参数 × {wots,keygen,sign,verify} vs liboqs
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
LOG="${1:-/opt/cursor/artifacts/sha2-cpu-six-param-full.log}"
: >"$LOG"
for MODE in wots keygen sign verify; do
  for P in 128s 128f 192s 192f 256s 256f; do
    echo "===== CPU $MODE $P $(date -u +%H:%M:%S) =====" | tee -a "$LOG"
    SLH_PARAM=$P SLH_MODE=$MODE bash run.sh -r cpu -v Ascend910B4 2>&1 | tee -a "$LOG" | tail -5
  done
done
echo "===== DONE $(date -u +%H:%M:%S) =====" | tee -a "$LOG"
