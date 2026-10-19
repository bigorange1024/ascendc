#!/usr/bin/env bash
# 重跑 all-params NPU 链中 FAIL 的 lean/corr 单元格（勿与主链并行）。
# Usage:
#   CHAIN_OUT=/workspace/user_data/slhdsa_batch_allparams_YYYYMMDDTHHMMSSZ \
#     bash scripts/hidevlab/slhdsa_batch_allparams_retry_failed.sh
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
CHAIN_OUT="${CHAIN_OUT:?set CHAIN_OUT to allparams OUT dir}"
SOC="${SOC_VERSION:-Ascend910B3}"
TSV="$CHAIN_OUT/results.tsv"
RETRY_OUT="${RETRY_OUT:-${CHAIN_OUT}/retry_$(date -u +%Y%m%dT%H%M%SZ)}"
LEAN_SH="${ROOT}/scripts/hidevlab/slhdsa_batch_inst_lean_taskdur.sh"
mkdir -p "$RETRY_OUT"
LOG="$RETRY_OUT/retry.log"
exec > >(tee -a "$LOG") 2>&1

echo "===== retry failed from ${CHAIN_OUT} ====="
[[ -f "$TSV" ]] || { echo "FATAL: missing $TSV"; exit 3; }

TREE="${TREE:-stable}"   # stable | incubating
case_dir() {
  local hash="$1" p="$2" mode="$3"
  local prefix="stable" kind="stable"
  if [[ "$TREE" == "incubating" ]]; then
    prefix="exp"
    kind="incubating"
  fi
  echo "${ROOT}/examples/${kind}/slh-dsa/${hash}/slh-dsa-${hash}-${p}/aiv/${prefix}-fips205-slhdsa-${mode}-aiv-${p}"
}

pass=0
fail=0
while IFS=$'\t' read -r hash param mode kind n k status note; do
  [[ "$hash" == "hash" ]] && continue
  [[ "$status" == "FAIL" ]] || continue
  cdir="$(case_dir "$hash" "$param" "$mode")"
  echo "===== RETRY ${hash}-${param}-${mode} kind=${kind} N=${n} K=${k} ====="
  if [[ "$kind" == "corr" ]]; then
    tag="retry_corr_${hash}_${param}_${mode}_N${n}_K${k}"
    (
      cd "$cdir" || exit 91
      export MULTI_INST="$n" BATCH_INST="$k" SLH_PARAM="$param" SLH_MODE="$mode"
      export ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}" CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
      mkdir -p input output
      timeout --foreground -k 20 1200 bash run.sh -r npu -v "$SOC"
    ) >"$RETRY_OUT/${tag}.log" 2>&1
    if grep -qE '\[SUCCESS\]' "$RETRY_OUT/${tag}.log"; then
      echo "RESULT ${tag} PASS"; pass=$((pass + 1))
    else
      echo "RESULT ${tag} FAIL"; fail=$((fail + 1)); tail -20 "$RETRY_OUT/${tag}.log" || true
    fi
  elif [[ "$kind" == "lean" ]]; then
    pairs="1:1 1:8"
    if [[ "$mode" == "keygen" || "$mode" == "verify" ]]; then
      pairs="${pairs} 40:1"
    fi
    lean_out="$RETRY_OUT/lean_${hash}_${param}_${mode}"
    mkdir -p "$lean_out"
    PAIRS="$pairs" OUT="$lean_out" SOC_VERSION="$SOC" \
      CASE_DIR="$cdir" SLH_MODE="$mode" OP_NAME="${hash}_${param}_${mode}" \
      bash "$LEAN_SH"
    if [[ $? -eq 0 ]]; then
      echo "RESULT lean_${hash}_${param}_${mode} PASS"; pass=$((pass + 1))
    else
      echo "RESULT lean_${hash}_${param}_${mode} FAIL"; fail=$((fail + 1))
    fi
  else
    echo "SKIP unknown kind=${kind}"
  fi
done <"$TSV"

echo "===== retry done PASS=${pass} FAIL=${fail} OUT=${RETRY_OUT} ====="
[[ "$fail" -eq 0 ]]
