#!/usr/bin/env bash
# Ascend 950PR 正确性骨架：复用 pqc.py test（Host 内 portable 交叉 + execute PASS）。
# 设计给 28 AI Core 真机；本机无卡 / glibc 不足时会 FAILED（勿标绿）。
#
# Usage:
#   bash scripts/ascend950/run-correctness-950pr.sh              # kem+dsa 默认矩阵
#   bash scripts/ascend950/run-correctness-950pr.sh kem           # 仅 KEM
#   bash scripts/ascend950/run-correctness-950pr.sh dsa
#   DRY_RUN=1 bash scripts/ascend950/run-correctness-950pr.sh    # 只打印命令
#   PREPARE_ONLY=1 …                                            # 不解 NPU，只解包
#
# 输出：<probe>/runs/950pr-correctness-<ts>/ 下 summary.json + 各 case run.json
# 拉回：整目录 scp/rsync 即可（机器可解析 JSON）。
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

if [[ -f "${REPO_ROOT}/scripts/ascend950/use-cann91.sh" ]]; then
  # shellcheck disable=SC1091
  source "${REPO_ROOT}/scripts/ascend950/use-cann91.sh" 2>/dev/null || true
fi

SCOPE="${1:-all}"
DRY_RUN="${DRY_RUN:-0}"
PREPARE_ONLY="${PREPARE_ONLY:-0}"
BATCHES_KEM="${BATCHES_KEM:-8 56}"
BATCHES_DSA="${BATCHES_DSA:-8 56}"
WARMUPS="${WARMUPS:-0}"
ITERS="${ITERS:-1}"
TS="$(date +%Y%m%d-%H%M%S)"

run_one() {
  local dir="$1" family="$2" flow="$3" param="$4" batch="$5"
  local out="${dir}/runs/950pr-correctness-${TS}/${family}-${flow}-${param}-B${batch}"
  local -a args=(python3 -B pqc.py test "$family" "$flow" --parameter "$param" --batch "$batch"
              --warmups "$WARMUPS" --iterations "$ITERS" --output-dir "$out")
  if [[ "$PREPARE_ONLY" == "1" ]]; then
    args+=(--prepare-only)
  fi
  echo "[correctness] cd $dir && ${args[*]}"
  if [[ "$DRY_RUN" == "1" ]]; then
    return 0
  fi
  (cd "$dir" && "${args[@]}")
}

# 单 case 失败不中断矩阵（继续扫完再汇总）；与 run-perf-950pr 一致。
run_kem() {
  local dir="${REPO_ROOT}/ascend950-tests/probe-f203-mlkem-batch-950"
  local flow param b
  local fail=0
  for flow in keygen encaps decaps; do
    for param in 512 768 1024; do
      for b in $BATCHES_KEM; do
        if ! run_one "$dir" ML-KEM "$flow" "$param" "$b"; then
          fail=1
          echo "[correctness] FAILED ML-KEM $flow $param B=$b (continue)" >&2
        fi
      done
    done
  done
  return "$fail"
}

run_dsa() {
  local dir="${REPO_ROOT}/ascend950-tests/probe-f204-mldsa-batch-950"
  local flow param b
  local fail=0
  for flow in keygen sign verify; do
    for param in 44 65 87; do
      for b in $BATCHES_DSA; do
        if ! run_one "$dir" ML-DSA "$flow" "$param" "$b"; then
          fail=1
          echo "[correctness] FAILED ML-DSA $flow $param B=$b (continue)" >&2
        fi
      done
    done
  done
  return "$fail"
}

case "$SCOPE" in
  help|-h|--help)
    sed -n '1,20p' "$0"
    exit 0
    ;;
  kem|f203)
    fail=0; run_kem || fail=1
    ;;
  dsa|f204)
    fail=0; run_dsa || fail=1
    ;;
  all)
    fail=0
    run_kem || fail=1
    run_dsa || fail=1
    ;;
  *)
    echo "Usage: $0 [all|kem|dsa|help]" >&2
    exit 2
    ;;
esac

echo "CORRECTNESS_DONE scope=$SCOPE dry_run=$DRY_RUN prepare_only=$PREPARE_ONLY fail=$fail ts=$TS"
exit "$fail"
