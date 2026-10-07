#!/usr/bin/env bash
# ML-DSA · HiDevLab NPU lean Σ Task Duration + 单实例吞吐
#
# 口径（与 qa/pqc_operators_perf.md / dsa87_*_npu_*.sh 一致）：
#   主指标 = Σ Task Duration（µs），来自 msprof op_summary*.csv
#   吞吐 ops/s = 1e6 / ΣTD（单实例 N=1）
#   **禁止**用 host [wall_sec] 冒充
#
#   bash scripts/hidevlab/mldsa_npu_lean_taskdur.sh
#   SKIP_BUILD=1 …   # 有 bin 则不重编（默认 1；缺 bin 才 run.sh 编）
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/mldsa_npu_lean_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-1800}"
BUDGET_PROF="${BUDGET_PROF:-900}"
SKIP_BUILD="${SKIP_BUILD:-1}"
LOG="${OUT}/mldsa_lean.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== ML-DSA NPU lean ΣTD start $(date -Is) ====="
echo "OUT=${OUT}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /usr/local/Ascend/cann/set_env.sh 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1 CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

if ! command -v msprof >/dev/null 2>&1; then
  echo "FATAL: msprof missing"; exit 3
fi

echo -e "tag\top\tps\troute\tstatus\ttask_dur_us\tops_per_s\tlog" >"$TSV"
{
  echo "# ML-DSA NPU lean Σ Task Duration"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- 口径：Σ Task Duration（µs）；吞吐 = 1e6/ΣTD（单实例）；**禁 host wall**"
  echo "- msprof=$(command -v msprof)"
  echo
  echo "| tag | op | ps | route | status | ΣTD (µs) | ops/s |"
  echo "|-----|----|----|-------|--------|---------:|------:|"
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

find_bin() {
  local d="$1" b
  for b in \
    "${d}/out/bin/ascendc_kernels_bbit" \
    "${d}/ascendc_kernels_bbit" \
    "${d}/build/ascendc_kernels_bbit"
  do
    [[ -x "$b" ]] && { echo "$b"; return 0; }
  done
  return 1
}

# tag op ps route probe [extra env]
run_one() {
  local tag="$1" op="$2" ps="$3" route="$4" probe="$5"
  shift 5
  local -a extra_env=("$@")
  local case="${ROOT}/ascendc-tests/${probe}"
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st="FAIL" td="NA" ops="NA" rc=1
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Is) ====="

  if [[ ! -d "$case" ]]; then
    echo "FAIL ${tag} missing ${case}"
    echo -e "${tag}\t${op}\t${ps}\t${route}\tMISS\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tag} | ${op} | ${ps} | ${route} | MISS | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  local bin=""
  if ! bin="$(find_bin "$case")"; then
    if [[ "$SKIP_BUILD" == "1" ]]; then
      echo "${tag}: no bin → build"
    fi
    (
      cd "$case" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
      for kv in "${extra_env[@]}"; do export "$kv"; done
      timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
    ) >"$log" 2>&1
    rc=$?
    if ! grep -qE '\[SUCCESS\]' "$log" || [[ $rc -ne 0 ]]; then
      echo "FAIL ${tag} build/correctness rc=${rc}"
      echo -e "${tag}\t${op}\t${ps}\t${route}\tFAIL\tNA\tNA\t${log}" >>"$TSV"
      echo "| ${tag} | ${op} | ${ps} | ${route} | FAIL | NA | NA |" >>"$SUMMARY"
      return 1
    fi
    bin="$(find_bin "$case")" || { echo "FAIL ${tag} no_bin_after_build"; return 1; }
    st="PASS"
  else
    st="BIN_OK"
    : >"$log"
  fi

  local work="$OUT/_prof_${tag}"
  rm -rf "$work"
  mkdir -p "$work"
  (
    cd "$case" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1
    for kv in "${extra_env[@]}"; do export "$kv"; done
    export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
    cp -f "$bin" ./ascendc_kernels_bbit
    chmod +x ./ascendc_kernels_bbit
    mkdir -p input output
    if [[ -f scripts/gen_data.py ]]; then
      python3 scripts/gen_data.py >>"$log" 2>&1 || true
    fi
    if [[ -f scripts/gen_cube_luts.py ]]; then
      python3 scripts/gen_cube_luts.py >>"$log" 2>&1 || true
    fi
    local prof_out="${work}/msprof_raw"
    mkdir -p "$prof_out"
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="./ascendc_kernels_bbit" --output="$prof_out" --export=on \
      >"${lean}/msprof.log" 2>&1
  )
  local lean_case
  lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  if [[ -n "${lean_case}" ]]; then
    cp -a "$lean_case" "$lean/" 2>/dev/null || true
    td="$(extract_taskdur "$lean")"
  else
    echo "${tag}: no PROF_* (see ${lean}/msprof.log)"
    tail -30 "${lean}/msprof.log" 2>/dev/null || true
  fi
  if [[ "$td" != "NA" ]]; then
    ops="$(python3 -c "print(f'{1e6/float(\"$td\"):.0f}')" 2>/dev/null || echo NA)"
    st="PASS"
  elif [[ "$st" == "BIN_OK" ]]; then
    st="PROF_FAIL"
  fi

  echo -e "${tag}\t${op}\t${ps}\t${route}\t${st}\t${td}\t${ops}\t${log}" >>"$TSV"
  echo "| ${tag} | ${op} | ${ps} | ${route} | ${st} | ${td} | ${ops} |" >>"$SUMMARY"
  echo "RESULT ${tag} ${st} ΣTD=${td} µs ops/s=${ops}"
  [[ "$st" == "PASS" ]]
}

# aiv probe names: 87 uses unsuffixed dir
ROWS=(
  "KeyGen_44_aiv KeyGen 44 aiv probe-f204-aiv-ntt-keygen-device-44"
  "KeyGen_65_aiv KeyGen 65 aiv probe-f204-aiv-ntt-keygen-device-65"
  "KeyGen_87_aiv KeyGen 87 aiv probe-f204-aiv-ntt-keygen-device"
  "Sign_44_aiv Sign 44 aiv probe-f204-aiv-ntt-sign-device-44"
  "Sign_65_aiv Sign 65 aiv probe-f204-aiv-ntt-sign-device-65"
  "Sign_87_aiv Sign 87 aiv probe-f204-aiv-ntt-sign-device"
  "Verify_44_aiv Verify 44 aiv probe-f204-aiv-ntt-verify-device-44"
  "Verify_65_aiv Verify 65 aiv probe-f204-aiv-ntt-verify-device-65"
  "Verify_87_aiv Verify 87 aiv probe-f204-aiv-ntt-verify-device"
  "KeyGen_44_cube KeyGen 44 cube probe-f204-cube-keygen-device-44"
  "KeyGen_65_cube KeyGen 65 cube probe-f204-cube-keygen-device-65"
  "KeyGen_87_cube KeyGen 87 cube probe-f204-cube-keygen-device-87"
  "Sign_44_cube Sign 44 cube probe-f204-cube-sign-device-44"
  "Sign_65_cube Sign 65 cube probe-f204-cube-sign-device-65"
  "Sign_87_cube Sign 87 cube probe-f204-cube-sign-device-87"
  "Verify_44_cube Verify 44 cube probe-f204-cube-verify-device-44"
  "Verify_65_cube Verify 65 cube probe-f204-cube-verify-device-65"
  "Verify_87_cube Verify 87 cube probe-f204-cube-verify-device-87"
)

fail=0
pass=0
for row in "${ROWS[@]}"; do
  set -- $row
  tag=$1; op=$2; ps=$3; route=$4; probe=$5
  extra=()
  if [[ "$op" == "Verify" ]]; then
    extra+=(VERIFY_TC=accept)
  fi
  if [[ "$route" == "aiv" && "$op" == "Sign" ]]; then
    extra+=(SIGN_NTT=aiv)
  fi
  if run_one "$tag" "$op" "$ps" "$route" "$probe" "${extra[@]}"; then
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
  echo "MLDSA_LEAN_DONE pass=${pass} fail=${fail} $(date -Is)"
  echo "OUT=${OUT}"
} >>"$SUMMARY"

echo "MLDSA_LEAN_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$fail"
