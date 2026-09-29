#!/usr/bin/env bash
# ML-DSA-87 Wire V2 · NPU 复测（KeyGen + Sign）
#
# 目的：SIM Wire V2 / Wire V1 结论上板复核 — ACVP 正确性 + lean Σ Task Duration。
#   bash scripts/cannlab/dsa87_wire_v2_npu_retest.sh
# 仅补采：
#   SKIP_CORRECTNESS=1 bash scripts/cannlab/dsa87_wire_v2_npu_retest.sh
#
# 环境：ROOT=/mnt/workspace/ascendc；ASCEND_DEVICE_ID；SOC=Ascend910B3
# 禁止：host wall 冒充；bash msprof_run.sh -o …（无 CLI）
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/dsa87_wire_v2_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-900}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
KEYGEN_CASE="${KEYGEN_CASE:-${ROOT}/ascendc-tests/probe-f204-aiv-ntt-keygen-device}"
SIGN_CASE="${SIGN_CASE:-${ROOT}/ascendc-tests/probe-f204-aiv-ntt-sign-device}"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
echo -e "probe\tstatus\ttask_dur_us\tlog" >"$TSV"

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
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/home/developer/Ascend/ascend-toolkit/latest/tools/profiler/bin:${PATH}"

{
  echo "# DSA-87 Wire V2 · NPU 复测（KeyGen + Sign）"
  echo "- stamp: $(basename "$OUT")"
  echo "- KEYGEN=${KEYGEN_CASE}"
  echo "- SIGN=${SIGN_CASE}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- SKIP_CORRECTNESS=${SKIP_CORRECTNESS}"
  echo "- 口径：Σ Task Duration（µs）；禁 host wall"
  echo "- 期望：KeyGen≈Wire V1；Sign≈Wire V2 INTT-exit fuse（SIM 6550017 趋势）"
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

run_one() {
  local tag="$1" case="$2"
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st="FAIL" td="NA" rc=1
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Iseconds) =====" | tee -a "$SUMMARY"

  if [[ "${SKIP_CORRECTNESS}" != "1" ]]; then
    (
      cd "$case" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 KEYGEN_MEM=gm SIGN_NTT=aiv
      timeout --foreground -k 20 "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
    ) >"$log" 2>&1
    rc=$?
    if grep -qE '\[SUCCESS\]|\[OK\].*match' "$log" && [[ $rc -eq 0 ]]; then
      st="PASS"
    else
      st="FAIL"
      echo "${tag} correctness FAIL rc=${rc}" | tee -a "$SUMMARY"
      echo -e "${tag}\t${st}\t${td}\t${log}" >>"$TSV"
      return 1
    fi
  else
    st="SKIP_CORR"
    : >"$log"
  fi

  local work="$OUT/_prof_${tag}" bin
  rm -rf "$work"
  mkdir -p "$work"
  if bin="$(find_bin "$case")"; then
    (
      cd "$case" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 KEYGEN_MEM=gm SIGN_NTT=aiv
      export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
      if [[ ! -x ./ascendc_kernels_bbit ]]; then
        cp -f "$bin" ./ascendc_kernels_bbit
        chmod +x ./ascendc_kernels_bbit
      fi
      if [[ -f scripts/gen_data.py ]]; then
        mkdir -p input output
        python3 scripts/gen_data.py >/dev/null 2>&1 || true
      fi
      local prof_out="${work}/msprof_raw"
      mkdir -p "$prof_out"
      timeout --foreground -k 20 "$BUDGET_PROF" \
        msprof --application="./ascendc_kernels_bbit" --output="$prof_out" --export=on \
        >"${lean}/msprof.log" 2>&1
    )
    # find newest lean export dir
    local lean_case
    lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1)"
    if [[ -n "${lean_case}" ]]; then
      cp -a "$lean_case" "$lean/" 2>/dev/null || true
      td="$(extract_taskdur "$lean")"
    fi
  else
    echo "${tag}: no_bin for lean" | tee -a "$SUMMARY"
  fi

  echo -e "${tag}\t${st}\t${td}\t${log}" >>"$TSV"
  echo "| ${tag} | ${st} | ${td} µs |" >>"$SUMMARY"
  [[ "$st" == "PASS" || "$st" == "SKIP_CORR" ]]
}

fail=0
run_one keygen_gm "$KEYGEN_CASE" || fail=1
run_one sign_aiv "$SIGN_CASE" || fail=1

{
  echo
  echo "## results.tsv"
  echo '```'
  cat "$TSV"
  echo '```'
  echo
  echo "OUT=${OUT}"
  echo "WIRE_V2_NPU_DONE fail=${fail} $(date -Iseconds)"
} >>"$SUMMARY"

echo "WIRE_V2_NPU_DONE fail=${fail} OUT=${OUT}"
exit "${fail}"
