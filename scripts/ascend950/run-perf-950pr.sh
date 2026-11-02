#!/usr/bin/env bash
# Ascend 950PR（28 AIC / 56 AIV）性能扫描：复用 pqc.py test，扫 batch，产出 csv/json/md。
#
# Usage:
#   bash scripts/ascend950/run-perf-950pr.sh kem encaps 768
#   bash scripts/ascend950/run-perf-950pr.sh dsa sign 65
#   bash scripts/ascend950/run-perf-950pr.sh kem all 768          # keygen+encaps+decaps
#   bash scripts/ascend950/run-perf-950pr.sh suite                # 推荐：KEM768 encaps + DSA65 sign/verify
#   DRY_RUN=1 bash scripts/ascend950/run-perf-950pr.sh suite
#
# Env:
#   BATCHES   空格分隔 batch 列表（默认见下）
#   WARMUPS   默认 3；ITERS 默认 10（比上游 5/30 略短，适合远程拉回）
#   OUT_ROOT  覆盖输出根目录
#
# 默认 BATCHES（面向 28-core 缩放可读）：
#   8 28 56 112 448 896 1792 3584（KEM）；Sign/Verify 另加 4096
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
if [[ -f "${REPO_ROOT}/scripts/ascend950/use-cann91.sh" ]]; then
  # shellcheck disable=SC1091
  source "${REPO_ROOT}/scripts/ascend950/use-cann91.sh" 2>/dev/null || true
fi

DRY_RUN="${DRY_RUN:-0}"
WARMUPS="${WARMUPS:-3}"
ITERS="${ITERS:-10}"
TS="$(date +%Y%m%d-%H%M%S)"
COLLECTOR="${REPO_ROOT}/scripts/ascend950/collect-950pr-results.py"

usage() {
  sed -n '1,25p' "$0"
  exit "${1:-0}"
}

[[ "${1:-}" == help || "${1:-}" == -h || "${1:-}" == --help ]] && usage 0

KEM_DIR="${REPO_ROOT}/ascend950-tests/probe-f203-mlkem-batch-950"
DSA_DIR="${REPO_ROOT}/ascend950-tests/probe-f204-mldsa-batch-950"

run_sweep() {
  local dir="$1" family="$2" flow="$3" param="$4"
  local batches="$5"
  local out_root="${OUT_ROOT:-${dir}/runs/950pr-perf-${TS}}"
  mkdir -p "$out_root"
  local meta="${out_root}/meta-${family}-${flow}-${param}.txt"
  {
    echo "family=$family flow=$flow parameter=$param"
    echo "warmups=$WARMUPS iterations=$ITERS"
    echo "batches=$batches"
    echo "hostname=$(hostname 2>/dev/null || true)"
    echo "date=$(date -Is)"
    echo "ASCEND_HOME_PATH=${ASCEND_HOME_PATH:-}"
    echo "ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID:-}"
    command -v npu-smi >/dev/null 2>&1 && npu-smi info 2>/dev/null | head -40 || echo "npu-smi=N/A"
  } >"$meta"
  echo "[perf] meta → $meta"

  local fail=0
  for b in $batches; do
    local out="${out_root}/${family}-${flow}-${param}-B${b}"
    local args=(python3 -B pqc.py test "$family" "$flow" --parameter "$param" --batch "$b"
                --warmups "$WARMUPS" --iterations "$ITERS" --output-dir "$out")
    echo "[perf] ${args[*]}"
    if [[ "$DRY_RUN" == "1" ]]; then
      continue
    fi
    if ! (cd "$dir" && "${args[@]}"); then
      fail=1
      echo "[perf] FAILED B=$b (continue sweep)" >&2
    fi
  done

  if [[ "$DRY_RUN" != "1" && -f "$COLLECTOR" ]]; then
    python3 -B "$COLLECTOR" --root "$out_root" --label "${family}-${flow}-${param}" \
      --out-csv "${out_root}/perf-${family}-${flow}-${param}.csv" \
      --out-json "${out_root}/perf-${family}-${flow}-${param}.json" \
      --out-md "${out_root}/perf-${family}-${flow}-${param}.md" || true
  fi
  echo "[perf] sweep dir: $out_root fail=$fail"
  return "$fail"
}

default_batches_kem() { echo "${BATCHES:-8 28 56 112 448 896 1792 3584}"; }
default_batches_dsa_sign() { echo "${BATCHES:-8 28 56 112 448 896 1792 4096}"; }

fail=0
cmd="${1:-suite}"
case "$cmd" in
  suite)
    run_sweep "$KEM_DIR" ML-KEM encaps 768 "$(default_batches_kem)" || fail=1
    run_sweep "$DSA_DIR" ML-DSA sign 65 "$(default_batches_dsa_sign)" || fail=1
    run_sweep "$DSA_DIR" ML-DSA verify 65 "$(default_batches_dsa_sign)" || fail=1
    ;;
  kem|f203)
    flow="${2:?flow}"; param="${3:?parameter}"
    if [[ "$flow" == all ]]; then
      for f in keygen encaps decaps; do
        run_sweep "$KEM_DIR" ML-KEM "$f" "$param" "$(default_batches_kem)" || fail=1
      done
    else
      run_sweep "$KEM_DIR" ML-KEM "$flow" "$param" "$(default_batches_kem)" || fail=1
    fi
    ;;
  dsa|f204)
    flow="${2:?flow}"; param="${3:?parameter}"
    batches="$(default_batches_dsa_sign)"
    [[ "$flow" == keygen ]] && batches="$(default_batches_kem)"
    if [[ "$flow" == all ]]; then
      for f in keygen sign verify; do
        b="$batches"; [[ "$f" == keygen ]] && b="$(default_batches_kem)"
        run_sweep "$DSA_DIR" ML-DSA "$f" "$param" "$b" || fail=1
      done
    else
      run_sweep "$DSA_DIR" ML-DSA "$flow" "$param" "$batches" || fail=1
    fi
    ;;
  *)
    usage 2
    ;;
esac

echo "PERF_DONE fail=$fail ts=$TS"
exit "$fail"
