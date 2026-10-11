#!/usr/bin/env bash
# SHA2 toy · HiDevLab NPU lean Σ Task Duration（单核 batch 矩阵）
#
# 口径：主指标 = Σ Task Duration（µs）← msprof op_summary*.csv
#       吞吐 ops/s = 1e6 / ΣTD；**禁止** host wall_sec 冒充性能
# 产品约束：单核 only（不做多核分片）
#
#   bash scripts/hidevlab/sha2_npu_lean_taskdur.sh
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/sha2_npu_lean_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-900}"
BUDGET_PROF="${BUDGET_PROF:-900}"
LOG="${OUT}/sha2_lean.log"
PROBE="${ROOT}/ascendc-tests/probe-f205-sha2-toy"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== SHA2 NPU lean ΣTD start $(date -Is) ====="
echo "OUT=${OUT}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /usr/local/Ascend/cann/set_env.sh 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
export CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"
unset PYTHONPATH

if ! command -v msprof >/dev/null 2>&1; then
  echo "FATAL: msprof missing"; exit 3
fi
if [[ ! -d "$PROBE" ]]; then
  echo "FATAL: missing probe ${PROBE}"; exit 3
fi

echo -e "mode\tcase\tstatus\ttask_dur_us\tops_per_s\tlog" >"$TSV"
{
  echo "# SHA2 NPU lean Σ Task Duration（单核）"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- probe: probe-f205-sha2-toy"
  echo "- 口径：ΣTD µs ← msprof；ops/s=1e6/ΣTD；**禁 wall_sec**"
  echo "- 行：s0/s1/b0/mb4/mb8/pi + 公平对照 s0@seed_rest、b0@batch32"
  echo
  echo "| mode | case | status | ΣTD (µs) | ops/s |"
  echo "|------|------|--------|---------:|------:|"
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
with open(paths[-1], newline="", encoding="utf-8", errors="replace") as f:
    r = csv.DictReader(f)
    for row in r:
        for k in ("Task Duration(us)", "Task Duration(µs)", "Task Duration"):
            if k in row and row[k]:
                try:
                    total += float(str(row[k]).replace(",", "").split()[0])
                except ValueError:
                    pass
                break
print(f"{total:.3f}" if total > 0 else "NA")
PY
}

# mode:optional_case
ROWS=(
  "s0:"
  "s1:"
  "s0:seed_rest"
  "s3:"
  "s4:"
  "b0:"
  "b0:batch32_short"
  "mb4:"
  "mb8:"
  "pi:"
  "h512:"
)

run_one() {
  local mode="$1" case_override="$2"
  local tag="${mode}"
  if [[ -n "${case_override}" ]]; then
    tag="${mode}_${case_override}"
  fi
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st="FAIL" td="NA" ops="NA" rc=1
  local bin="${PROBE}/sha2_toy_npu"
  local case_name="${case_override:-auto}"
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Is) ====="

  (
    cd "$PROBE" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SHA2_MODE="$mode"
    if [[ -n "${case_override}" ]]; then
      export SHA2_CASE="${case_override}"
    else
      unset SHA2_CASE || true
    fi
    export KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_BUILD}"
    unset PYTHONPATH
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  rc=$?
  case_name="$(grep -E '\[gen_data\] SHA2_MODE=' "$log" 2>/dev/null | tail -1 | sed -n 's/.*SHA2_CASE=\([^ ]*\).*/\1/p')"
  [[ -n "${case_name}" ]] || case_name="${case_override:-?}"

  if ! grep -qE '\[SUCCESS\]' "$log" || [[ $rc -ne 0 ]]; then
    echo "FAIL ${tag} correctness rc=${rc}"
    tail -40 "$log" || true
    echo -e "${mode}\t${case_name}\tFAIL\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${mode} | ${case_name} | FAIL | NA | NA |" >>"$SUMMARY"
    return 1
  fi
  if [[ ! -x "$bin" ]]; then
    echo "FAIL ${tag} no_bin"
    echo -e "${mode}\t${case_name}\tNO_BIN\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${mode} | ${case_name} | NO_BIN | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  local work="$OUT/_prof_${tag}"
  rm -rf "$work"
  mkdir -p "$work/msprof_raw"
  (
    cd "$PROBE" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SHA2_MODE="$mode"
    if [[ -n "${case_override}" ]]; then
      export SHA2_CASE="${case_override}"
    else
      unset SHA2_CASE || true
    fi
    unset PYTHONPATH
    python3 gen_data.py >>"$log" 2>&1
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="./sha2_toy_npu" \
        --output="$work/msprof_raw" --export=on \
      >"${lean}/msprof.log" 2>&1
  )
  local lean_case
  lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  if [[ -n "${lean_case}" ]]; then
    cp -a "$lean_case" "$lean/" 2>/dev/null || true
    td="$(extract_taskdur "$lean")"
  else
    echo "${tag}: no PROF_* (see ${lean}/msprof.log)"
    tail -40 "${lean}/msprof.log" 2>/dev/null || true
  fi

  if [[ "$td" != "NA" ]]; then
    ops="$(python3 -c "print(f'{1e6/float(\"$td\"):.3f}')" 2>/dev/null || echo NA)"
    st="PASS"
  else
    st="PROF_FAIL"
  fi

  echo -e "${mode}\t${case_name}\t${st}\t${td}\t${ops}\t${log}" >>"$TSV"
  echo "| ${mode} | ${case_name} | ${st} | ${td} | ${ops} |" >>"$SUMMARY"
  echo "RESULT ${tag} ${st} case=${case_name} ΣTD=${td} µs ops/s=${ops}"
  [[ "$st" == "PASS" ]]
}

fail=0
pass=0
for row in "${ROWS[@]}"; do
  mode="${row%%:*}"
  case_override="${row#*:}"
  if run_one "${mode}" "${case_override}"; then
    pass=$((pass + 1))
  else
    fail=$((fail + 1))
  fi
done

{
  echo
  echo "## results.tsv"
  echo '```'
  cat "$TSV"
  echo '```'
  echo
  echo "SHA2_LEAN_DONE pass=${pass} fail=${fail} $(date -Is)"
  echo "OUT=${OUT}"
} >>"$SUMMARY"

echo "SHA2_LEAN_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$fail"
