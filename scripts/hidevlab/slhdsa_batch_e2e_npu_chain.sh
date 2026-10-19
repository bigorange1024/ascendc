#!/usr/bin/env bash
# SLH-DSA-SHAKE-128f Sign · BATCH 端到端 NPU 一气呵成链（HiDevLab）
#
# 设计意图：机时稀缺时 CONNECT_OK 后**不停顿**跑完正确性 + lean ΣTD + 满核。
# 禁 host wall；失败写日志继续下一项（末尾汇总 exit）。
#
#   bash scripts/hidevlab/slhdsa_batch_e2e_npu_chain.sh
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/slhdsa_batch_e2e_chain_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
TREE="${TREE:-stable}"   # stable | incubating
_CASE_PREFIX="stable"
_CASE_KIND="stable"
if [[ "$TREE" == "incubating" ]]; then
  _CASE_PREFIX="exp"
  _CASE_KIND="incubating"
fi
CASE_DIR="${CASE_DIR:-${ROOT}/examples/${_CASE_KIND}/slh-dsa/shake/slh-dsa-shake-128f/aiv/${_CASE_PREFIX}-fips205-slhdsa-sign-aiv-128f}"
LEAN_SH="${ROOT}/scripts/hidevlab/slhdsa_batch_inst_lean_taskdur.sh"
# 正确性对拍
CORR_PAIRS="${CORR_PAIRS:-1:1 1:4 1:8 2:2}"
# lean：单核 + 双核 + 满核
LEAN_PAIRS="${LEAN_PAIRS:-1:1 1:4 1:8 2:2 40:1 40:8}"
BUDGET_BUILD="${BUDGET_BUILD:-900}"
BUDGET_PROF="${BUDGET_PROF:-1200}"

mkdir -p "$OUT"
LOG="$OUT/chain.log"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== BATCH e2e NPU chain start $(date -Is) ====="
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
  echo "# SLH BATCH e2e NPU chain"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} CASE=$(basename "$CASE_DIR")"
  echo "- CORR_PAIRS=${CORR_PAIRS}"
  echo "- LEAN_PAIRS=${LEAN_PAIRS}"
  echo
} >"$SUMMARY"

fail=0
pass=0

echo "## 1) correctness" >>"$SUMMARY"
for pair in $CORR_PAIRS; do
  n="${pair%%:*}"; k="${pair##*:}"
  tag="corr_N${n}_K${k}"
  echo "===== ${tag} $(date -Is) ====="
  (
    cd "$CASE_DIR" || exit 91
    export MULTI_INST="$n" BATCH_INST="$k" SLH_PARAM=128f SLH_MODE=sign
    export KERNEL_COMPUTE_BUDGET_SEC="$BUDGET_BUILD"
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$OUT/${tag}.log" 2>&1
  rc=$?
  if grep -qE '\[SUCCESS\]' "$OUT/${tag}.log" && [[ $rc -eq 0 ]]; then
    echo "| ${tag} | PASS |" >>"$SUMMARY"
    echo "RESULT ${tag} PASS"
    pass=$((pass + 1))
  else
    echo "| ${tag} | FAIL rc=${rc} |" >>"$SUMMARY"
    echo "RESULT ${tag} FAIL rc=${rc}"
    tail -30 "$OUT/${tag}.log" || true
    fail=$((fail + 1))
  fi
done

echo "## 2) lean ΣTD" >>"$SUMMARY"
if [[ -x "$LEAN_SH" || -f "$LEAN_SH" ]]; then
  LEAN_OUT="$OUT/lean_run"
  mkdir -p "$LEAN_OUT"
  PAIRS="$LEAN_PAIRS" OUT="$LEAN_OUT" SOC_VERSION="$SOC" \
    BUDGET_BUILD="$BUDGET_BUILD" BUDGET_PROF="$BUDGET_PROF" \
    CASE_DIR="$CASE_DIR" bash "$LEAN_SH"
  lean_rc=$?
  if [[ -f "$LEAN_OUT/SUMMARY.md" ]]; then
    {
      echo
      echo "### lean SUMMARY"
      cat "$LEAN_OUT/SUMMARY.md"
    } >>"$SUMMARY"
  fi
  if [[ $lean_rc -eq 0 ]]; then
    pass=$((pass + 1))
    echo "RESULT lean PASS"
  else
    fail=$((fail + 1))
    echo "RESULT lean FAIL rc=${lean_rc}"
  fi
else
  echo "FATAL missing ${LEAN_SH}"
  fail=$((fail + 1))
fi

{
  echo
  echo "## counts PASS=${pass} FAIL=${fail}"
  echo "- done $(date -Is)"
} >>"$SUMMARY"
echo "===== chain done PASS=${pass} FAIL=${fail} OUT=${OUT} ====="
[[ "$fail" -eq 0 ]]
