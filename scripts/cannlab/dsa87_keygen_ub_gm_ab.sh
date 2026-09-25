#!/usr/bin/env bash
# ML-DSA-87 KeyGen 设备 · UB vs GM 实机 A/B（lean Σ Task Duration）
#
# 卡时极省：各路径 1× 正确性 npu + 1× lean msprof；主口径 e2e_compute_us=Σ Task Duration。
#   bash scripts/cannlab/dsa87_keygen_ub_gm_ab.sh
# 仅补采（bin 已绿，SKIP_CORRECTNESS=1）：
#   SKIP_CORRECTNESS=1 bash scripts/cannlab/dsa87_keygen_ub_gm_ab.sh
#
# 环境：ROOT=/mnt/workspace/ascendc；ASCEND_DEVICE_ID；SOC=Ascend910B3
# 注意：勿用 `bash msprof_run.sh -o …`（该文件是 source 库，无 CLI）；直接 msprof --application。
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
CASE="${CASE:-${ROOT}/ascendc-tests/probe-f204-aiv-ntt-keygen-device}"
OUT="${OUT:-/mnt/workspace/dsa87_keygen_ub_gm_ab_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_CASE="${BUDGET_CASE:-900}"
BUDGET_PROF="${BUDGET_PROF:-600}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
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
# cann-9.0.0 与 toolkit/latest 都可能放 msprof
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/home/developer/Ascend/ascend-toolkit/latest/tools/profiler/bin:${PATH}"

{
  echo "# DSA-87 KeyGen UB vs GM · NPU A/B"
  echo "- stamp: $(basename "$OUT")"
  echo "- CASE=${CASE}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- SKIP_CORRECTNESS=${SKIP_CORRECTNESS}"
  echo "- 口径：Σ Task Duration（µs）；禁 host wall 冒充"
  echo "- msprof=$(command -v msprof || echo MISSING)"
  echo
} >"$SUMMARY"

extract_taskdur() {
  local lean_case="$1"
  python3 - "$lean_case" <<'PY'
import csv, glob, os, sys
case = sys.argv[1]
paths = sorted(glob.glob(os.path.join(case, "**", "op_summary*.csv"), recursive=True))
if not paths:
    print("NA"); raise SystemExit(0)
total = 0.0
with open(paths[-1], newline="") as f:
    r = csv.DictReader(f)
    for row in r:
        for k in ("Task Duration(us)", "Task Duration(µs)", "Task Duration"):
            if k in row and row[k]:
                try: total += float(row[k])
                except ValueError: pass
                break
print(f"{total:.3f}" if total else "NA")
PY
}

find_bin() {
  local d="$1"
  local b
  for b in \
    "${d}/out/bin/ascendc_kernels_bbit" \
    "${d}/ascendc_kernels_bbit" \
    "${d}/build/ascendc_kernels_bbit"
  do
    [[ -x "$b" ]] && { echo "$b"; return 0; }
  done
  return 1
}

lean_msprof() {
  local mem="$1" lean="$2" work="$OUT/_prof_${mem}"
  local bin prof_out prof_dir
  rm -rf "$work"
  mkdir -p "$work" "$lean"
  if ! bin="$(find_bin "$CASE")"; then
    echo "no_bin" >"$lean/SKIP.txt"
    return 1
  fi
  # 确保用例 cwd 下有可执行名（msprof --application 相对路径更稳）
  (
    cd "$CASE" || exit 91
    export KEYGEN_MEM="$mem" ASCEND_DEVICE_ID CANNLAB=1
    export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
    if [[ ! -x ./ascendc_kernels_bbit ]]; then
      cp -f "$bin" ./ascendc_kernels_bbit
      chmod +x ./ascendc_kernels_bbit
    fi
    # gen_data 若缺 input
    if [[ -f scripts/gen_data.py ]]; then
      mkdir -p input output
      KEYGEN_MEM="$mem" python3 scripts/gen_data.py >/dev/null 2>&1 || true
    fi
    prof_out="${work}/msprof_raw"
    mkdir -p "$prof_out"
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="./ascendc_kernels_bbit" --output="${prof_out}" \
      >"${work}/msprof.log" 2>&1
  )
  local rc=$?
  if [[ $rc -ne 0 ]]; then
    echo "msprof_rc=${rc}" >"$lean/SKIP.txt"
    tail -30 "${work}/msprof.log" >>"$SUMMARY" || true
    return "$rc"
  fi
  prof_dir="$(find "${work}/msprof_raw" -maxdepth 3 -type d -name 'PROF_*' 2>/dev/null | head -1)"
  if [[ -z "${prof_dir}" ]]; then
    echo "no_PROF" >"$lean/SKIP.txt"
    return 1
  fi
  timeout --foreground -k 10 300 msprof --export=on --output="${prof_dir}" >"${work}/export.log" 2>&1 || true
  find "${prof_dir}" -type f \( -name 'op_summary*.csv' -o -name 'op_statistic*.csv' -o -name 'task_time*.csv' \) \
    -exec cp -f {} "${lean}/" \;
  return 0
}

run_one() {
  local mem="$1"
  local log="$OUT/${mem}.log"
  local lean="$OUT/lean/${mem}"
  mkdir -p "$lean"
  echo "===== KEYGEN_MEM=${mem} =====" | tee -a "$SUMMARY"
  if [[ "${SKIP_CORRECTNESS}" != "1" ]]; then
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
  else
    echo "(SKIP_CORRECTNESS=1 — 仅 lean msprof)" | tee -a "$SUMMARY" | tee "$log"
  fi
  set +e
  lean_msprof "$mem" "$lean" >>"$log" 2>&1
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
