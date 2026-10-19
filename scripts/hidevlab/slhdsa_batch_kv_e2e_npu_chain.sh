#!/usr/bin/env bash
# SLH-DSA-SHAKE-128f KeyGen + Verify · BATCH 端到端 NPU 链（HiDevLab）
#
# CONNECT_OK 后不停：两算子各自 corr + lean（含满核）。
# 禁 host wall；失败记日志继续；末尾汇总 exit。
#
#   bash scripts/hidevlab/slhdsa_batch_kv_e2e_npu_chain.sh
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/slhdsa_batch_kv_e2e_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
TREE="${TREE:-stable}"   # stable | incubating
_CASE_PREFIX="stable"
_CASE_KIND="stable"
if [[ "$TREE" == "incubating" ]]; then
  _CASE_PREFIX="exp"
  _CASE_KIND="incubating"
fi
BASE="${ROOT}/examples/${_CASE_KIND}/slh-dsa/shake/slh-dsa-shake-128f/aiv"
LEAN_SH="${ROOT}/scripts/hidevlab/slhdsa_batch_inst_lean_taskdur.sh"
CORR_PAIRS="${CORR_PAIRS:-1:1 1:4 1:8 2:2}"
# KeyGen 轻量 → 满核可跑；Verify 重 → 默认仍含 40×1/40×8
LEAN_PAIRS_KEYGEN="${LEAN_PAIRS_KEYGEN:-1:1 1:4 1:8 2:2 40:1 40:8}"
LEAN_PAIRS_VERIFY="${LEAN_PAIRS_VERIFY:-1:1 1:4 1:8 2:2 40:1 40:8}"
BUDGET_BUILD="${BUDGET_BUILD:-900}"
BUDGET_PROF="${BUDGET_PROF:-1200}"

mkdir -p "$OUT"
LOG="$OUT/chain.log"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== BATCH KeyGen+Verify e2e NPU chain start $(date -Is) ====="
echo "OUT=${OUT}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
# CANNLab: /home/developer/Ascend/ascend-toolkit；HiDevLab: /usr/local/Ascend/cann
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null   || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null   || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null   || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/home/developer/Ascend/ascend-toolkit/latest/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH

{
  echo "# SLH BATCH KeyGen+Verify e2e NPU chain"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC}"
  echo "- CORR_PAIRS=${CORR_PAIRS}"
  echo "- LEAN_PAIRS_KEYGEN=${LEAN_PAIRS_KEYGEN}"
  echo "- LEAN_PAIRS_VERIFY=${LEAN_PAIRS_VERIFY}"
  echo
} >"$SUMMARY"

fail=0
pass=0

run_corr() {
  local mode="$1" case_dir="$2"
  echo "## ${mode} correctness" >>"$SUMMARY"
  for pair in $CORR_PAIRS; do
    local n="${pair%%:*}" k="${pair##*:}"
    local tag="corr_${mode}_N${n}_K${k}"
    echo "===== ${tag} $(date -Is) ====="
    (
      cd "$case_dir" || exit 91
      export MULTI_INST="$n" BATCH_INST="$k" SLH_PARAM=128f SLH_MODE="$mode"
      export KERNEL_COMPUTE_BUDGET_SEC="$BUDGET_BUILD"
      timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
    ) >"$OUT/${tag}.log" 2>&1
    local rc=$?
    if grep -qE '\[SUCCESS\]' "$OUT/${tag}.log" && [[ $rc -eq 0 ]]; then
      echo "| ${tag} | PASS |" >>"$SUMMARY"
      echo "RESULT ${tag} PASS"
      pass=$((pass + 1))
    else
      echo "| ${tag} | FAIL rc=${rc} |" >>"$SUMMARY"
      echo "RESULT ${tag} FAIL rc=${rc}"
      tail -40 "$OUT/${tag}.log" || true
      fail=$((fail + 1))
    fi
  done
}

run_lean() {
  local mode="$1" case_dir="$2" pairs="$3"
  echo "## ${mode} lean ΣTD" >>"$SUMMARY"
  local lean_out="$OUT/lean_${mode}"
  mkdir -p "$lean_out"
  PAIRS="$pairs" OUT="$lean_out" SOC_VERSION="$SOC" \
    BUDGET_BUILD="$BUDGET_BUILD" BUDGET_PROF="$BUDGET_PROF" \
    CASE_DIR="$case_dir" SLH_MODE="$mode" OP_NAME="$mode" \
    bash "$LEAN_SH"
  local lean_rc=$?
  if [[ -f "$lean_out/SUMMARY.md" ]]; then
    {
      echo
      echo "### ${mode} lean SUMMARY"
      cat "$lean_out/SUMMARY.md"
    } >>"$SUMMARY"
  fi
  if [[ $lean_rc -eq 0 ]]; then
    pass=$((pass + 1))
    echo "RESULT lean_${mode} PASS"
  else
    fail=$((fail + 1))
    echo "RESULT lean_${mode} FAIL rc=${lean_rc}"
  fi
}

KG_DIR="${BASE}/${_CASE_PREFIX}-fips205-slhdsa-keygen-aiv-128f"
VF_DIR="${BASE}/${_CASE_PREFIX}-fips205-slhdsa-verify-aiv-128f"

run_corr keygen "$KG_DIR"
run_lean keygen "$KG_DIR" "$LEAN_PAIRS_KEYGEN"
run_corr verify "$VF_DIR"
run_lean verify "$VF_DIR" "$LEAN_PAIRS_VERIFY"

{
  echo
  echo "## counts PASS=${pass} FAIL=${fail}"
  echo "- done $(date -Is)"
} >>"$SUMMARY"
echo "===== chain done PASS=${pass} FAIL=${fail} OUT=${OUT} ====="
[[ "$fail" -eq 0 ]]
