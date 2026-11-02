#!/usr/bin/env bash
# Ascend 950 批处理 ML-DSA 探针包装（自包含；不 source 910 library/examples）。
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${ROOT}/../.." && pwd)"
cd "$ROOT"

detect_cann() {
  for c in "${ASCEND_HOME_PATH:-}" "${CANN_HOME:-}" \
           "${HOME}/Ascend91/cann" "${HOME}/Ascend91/cann-9.1.0" \
           /usr/local/Ascend/cann-9.1.0 /usr/local/Ascend/cann \
           "${HOME}/Ascend/cann" "${HOME}/Ascend/cann-9.0.0"; do
    if [[ -n "$c" && -f "$c/tools/tikcpp/ascendc_kernel_cmake/ascendc.cmake" ]]; then
      echo "$c"; return 0
    fi
  done
  return 1
}

cmd="${1:-help}"
shift || true

case "$cmd" in
  list)
    python3 -B pqc.py list
    ;;
  check)
    python3 -B pqc.py check
    ;;
  prepare)
    python3 -B pqc.py check --prepare-all
    ;;
  prepare-one)
    flow="${1:?flow}"; param="${2:?parameter}"; batch="${3:-8}"
    out="${ROOT}/runs/prepare-${flow}-${param}-$(date +%Y%m%d-%H%M%S)"
    python3 -B pqc.py test ML-DSA "$flow" --parameter "$param" --batch "$batch" \
      --prepare-only --warmups 0 --iterations 1 --output-dir "$out"
    echo "Prepared under $out"
    ;;
  build-sim)
    echo "[ascend950] WARN: build-sim is 910-gap probe only; NOT an acceptance path" >&2
    flow="${1:?flow}"; component="${2:-}"
    cann="$(detect_cann)" || { echo "CANN not found"; exit 1; }
    out="${ROOT}/build/sim-${flow}-$(date +%Y%m%d-%H%M%S)"
    args=(build ML-DSA "$flow" --cann "$cann" --soc-version Ascend910B4 --run-mode sim --output-dir "$out")
    if [[ -n "$component" ]]; then args+=(--component "$component"); fi
    echo "CANN=$cann → $out"
    python3 -B pqc.py "${args[@]}"
    ;;
  build-950)
    flow="${1:?flow}"; component="${2:-}"
    cann="$(detect_cann)" || { echo "CANN not found (expect ~/Ascend91)"; exit 1; }
    case "$cann" in
      *9.0*|*cann-9.0*) echo "[ascend950] WARN: CANN looks like 9.0 ($cann); prefer source scripts/ascend950/use-cann91.sh" >&2 ;;
    esac
    soc="${PQC_SOC_VERSION:-Ascend950PR_9599}"
    out="${ROOT}/build/npu950-${flow}-$(date +%Y%m%d-%H%M%S)"
    args=(build ML-DSA "$flow" --cann "$cann" --soc-version "$soc" --run-mode npu --output-dir "$out")
    if [[ -n "$component" ]]; then args+=(--component "$component"); fi
    echo "CANN=$cann SOC=$soc → $out"
    python3 -B pqc.py "${args[@]}"
    ;;
  correctness)
    exec bash "${REPO_ROOT}/scripts/ascend950/run-correctness-950pr.sh" dsa "$@"
    ;;
  perf)
    if [[ "${1:-}" == suite || -z "${1:-}" ]]; then
      exec bash "${REPO_ROOT}/scripts/ascend950/run-perf-950pr.sh" suite
    fi
    flow="${1:?flow}"; param="${2:?parameter}"
    exec bash "${REPO_ROOT}/scripts/ascend950/run-perf-950pr.sh" dsa "$flow" "$param"
    ;;
  help|*)
    cat <<EOF
Usage: bash run.sh <command>   # ascend950 track — activate Ascend91 first
  list                         List DSA flows
  check                        Path/runtime integrity (no device)
  prepare                      Prepare all 9 cases (no device)
  prepare-one <flow> <param> [batch]
  build-950 <flow> [component] Ascend950PR_* + npu rebuild (local Ascend91)
  build-sim <flow> [component] DEBUG ONLY: 910B4 sim gap probe (not acceptance)
  correctness                  950PR 正确性矩阵
  perf <flow> <param> | suite  950PR 性能扫描（csv/json/md）
详见 ../STRUCTURE.md · STATUS.md
EOF
    [[ "$cmd" == help ]] && exit 0 || exit 1
    ;;
esac
