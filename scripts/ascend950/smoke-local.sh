#!/usr/bin/env bash
# 本地（Cloud/WSL）950 轨冒烟骨架：仅 Ascend91 + prepare；无 950 卡时 test 预期失败。
# 禁止：默认 9.0 CANN；禁止对 910 examples/stable 路径动手。
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
# shellcheck disable=SC1091
source "${REPO_ROOT}/scripts/ascend950/use-cann91.sh"

PROBE="${1:-kem}"
case "$PROBE" in
  kem|f203)
    DIR="${REPO_ROOT}/ascend950-tests/probe-f203-mlkem-batch-950"
    FLOW=(test ML-KEM encaps --parameter 768)
    ;;
  dsa|f204)
    DIR="${REPO_ROOT}/ascend950-tests/probe-f204-mldsa-batch-950"
    FLOW=(test ML-DSA sign --parameter 65)
    ;;
  *)
    echo "Usage: bash scripts/ascend950/smoke-local.sh [kem|dsa]" >&2
    exit 1
    ;;
esac

cd "$DIR"
echo "[ascend950] check @ $DIR"
python3 -B pqc.py check
echo "[ascend950] prepare-one (no device)"
bash run.sh prepare-one "${FLOW[2]}" "${FLOW[4]}" 8
echo "[ascend950] optional build-950 (device .so rebuild under Ascend91)"
echo "  → cd $DIR && source ../../scripts/ascend950/use-cann91.sh && bash run.sh build-950 ${FLOW[2]} main"
echo "[ascend950] local Host test needs Ascend 950 NPU; without /dev/davinci* expect FAIL (not ABI)."
echo "DONE_LOCAL_SKELETON"
