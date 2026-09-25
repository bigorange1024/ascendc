#!/usr/bin/env bash
# ML-DSA-87 KeyGen 设备 · UB vs GM 实机 A/B（lean Σ Task Duration）
#
# 卡时极省：各路径 1× 正确性 npu + 1× lean msprof；主口径 e2e_compute_us=Σ Task Duration。
# 在 CANNLab / 有卡机上跑（本仓 Cloud 无卡则只作离线交付）：
#   bash scripts/cannlab/dsa87_keygen_ub_gm_ab.sh
#
# 环境：ROOT=/mnt/workspace/ascendc（或本仓根）；ASCEND_DEVICE_ID；SOC=Ascend910B3
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
CASE="${CASE:-${ROOT}/ascendc-tests/probe-f204-aiv-ntt-keygen-device}"
OUT="${OUT:-/mnt/workspace/dsa87_keygen_ub_gm_ab_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_CASE="${BUDGET_CASE:-900}"
BUDGET_PROF="${BUDGET_PROF:-600}"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
echo -e "mem\tstatus\ttask_dur_us\tlog" >"$TSV"

export LD_LIBRARY_PATH="/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}"
set +u
# shellcheck disable=SC1091
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || true
# shellcheck disable=SC1091
source "${ROOT}/scripts/env.sh" 2>/dev/null || true
set -u
export CANNLAB=1 NPU_SINGLE_CARD=1 ASCEND_DEVICE_ID ASCENDC_CASE_SUPPORTS_NPU=1
export PATH="${ASCEND_TOOLKIT_HOME:-/home/developer/Ascend/ascend-toolkit/latest}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH}"

{
  echo "# DSA-87 KeyGen UB vs GM · NPU A/B"
  echo "- stamp: $(basename "$OUT")"
  echo "- CASE=${CASE}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- 口径：Σ Task Duration（µs）；禁 host wall 冒充"
  echo
} >"$SUMMARY"

extract_taskdur() {
  local lean_case="$1"
  python3 - "$lean_case" <<'PY'
import csv, glob, os, sys
case = sys.argv[1]
paths = sorted(glob.glob(os.path.join(case, "**", "op_summary_*.csv"), recursive=True))
if not paths:
    print("NA")
    raise SystemExit(0)
total = 0.0
with open(paths[-1], newline="") as f:
    r = csv.DictReader(f)
    for row in r:
        for k in ("Task Duration(us)", "Task Duration(µs)", "Task Duration"):
            if k in row and row[k]:
                try:
                    total += float(row[k])
                except ValueError:
                    pass
                break
print(f"{total:.3f}" if total else "NA")
PY
}

run_one() {
  local mem="$1"
  local log="$OUT/${mem}.log"
  local lean="$OUT/lean/${mem}"
  mkdir -p "$lean"
  echo "===== KEYGEN_MEM=${mem} =====" | tee -a "$SUMMARY"
  set +e
  (
    cd "$CASE" || exit 91
    export KEYGEN_MEM="$mem" ASCEND_DEVICE_ID CANNLAB=1
    timeout "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  local rc=$?
  set -e
  if [[ $rc -ne 0 ]]; then
    echo -e "${mem}\tFAIL_npu\tNA\t${log}" >>"$TSV"
    echo "- ${mem}: FAIL npu rc=${rc}" >>"$SUMMARY"
    return 0
  fi
  # lean msprof：复用 bin
  set +e
  (
    cd "$CASE" || exit 91
    export KEYGEN_MEM="$mem" ASCEND_DEVICE_ID SKIP_BUILD=1 MSPROF_MODE=app
    # 若用例支持 lean 包装则走 msprof_run；否则跳过并标 NA
    if [[ -x "${ROOT}/scripts/msprof_run.sh" ]]; then
      timeout "$BUDGET_PROF" bash "${ROOT}/scripts/msprof_run.sh" \
        -o "$lean" -- bash -c "cd '$CASE' && SKIP_BUILD=1 KEYGEN_MEM=$mem bash run.sh -r npu -v $SOC"
    else
      echo "no msprof_run.sh" >"$lean/SKIP.txt"
    fi
  ) >>"$log" 2>&1
  set -e
  local td
  td="$(extract_taskdur "$lean")"
  echo -e "${mem}\tPASS\t${td}\t${log}" >>"$TSV"
  echo "- ${mem}: PASS · ΣTD≈${td} µs" >>"$SUMMARY"
}

run_one ub
run_one gm

{
  echo
  echo "## 解读"
  echo "- 预期（工程判断）：GM 中间态 spill 的搬运应使 ΣTD **≥** UB；以本表实测为准。"
  echo "- SIM tick 不可单独定案（见 probe STATUS）。"
} >>"$SUMMARY"

echo "$OUT"
cat "$TSV"
