#!/usr/bin/env bash
# stable shake-256f Sign · SLH_WOTS_PK_BATCH A/B NPU lean ΣTD
#
# 对照：XmssNode 内 67 链 ProcessInline（ON, kN=32） vs 标量 OneShot WotsChain（OFF）
# 口径：ΣTD µs ← msprof；相对 Sign 基线 SIGN_BASE_US；禁 host wall
#
#   ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 \
#     bash scripts/hidevlab/stable_stable_sign_256f_wots_pk_batch_npu_lean.sh
#
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/stable_sign_256f_wots_pk_batch_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-2400}"
BUDGET_PROF="${BUDGET_PROF:-2400}"
# stable 满核表 A 单核 Sign-192f ≈739033 µs（对照用；本刀以 OFF 为 Δ 基线）
SIGN_BASE_US="${SIGN_BASE_US:-1594027}"
CASE_DIR="${CASE_DIR:-${ROOT}/examples/stable/slh-dsa/shake/slh-dsa-shake-256f/aiv/stable-fips205-slhdsa-sign-aiv-256f}"
BIN_NAME="slhdsa_shake_npu"
PAIRS="${PAIRS:-0:1:1 1:1:1}"

mkdir -p "$OUT/lean"
LOG="${OUT}/sign_192f_wots_pk_batch_npu.log"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== sign_192f_wots_pk_batch NPU lean start $(date -Is) ====="
echo "OUT=${OUT} CASE=${CASE_DIR}"

export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH

command -v msprof >/dev/null || { echo FATAL:msprof; exit 3; }
[[ -d "$CASE_DIR" ]] || { echo FATAL:missing "$CASE_DIR"; exit 3; }

echo -e "tag\twots_pk\tN\tK\tcorr\tstatus\ttask_dur_us\tops_per_s\tpct_of_sign\tdelta_vs_off\tlog" >"$TSV"
{
  echo "# stable shake-256f Sign · SLH_WOTS_PK_BATCH A/B · NPU lean ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} SIGN_BASE_US=${SIGN_BASE_US}"
  echo "- case: $(basename "$CASE_DIR") N1K1；kN=32 kLen=67 XmssNode batch vs 标量"
  echo "- 口径：ΣTD µs；ops/s=(N×K)/(ΣTD×1e-6)；%Sign=ΣTD/SIGN_BASE；禁 wall"
  echo
  echo "| tag | WOTS_PK | N | K | corr | status | ΣTD (µs) | ops/s | %Sign | Δ vs OFF |"
  echo "|-----|---------|---|---|------|--------|---------:|------:|------:|----------:|"
} >"$SUMMARY"

extract_taskdur() {
  python3 - "$1" <<'PY'
import csv,glob,sys
paths=sorted(glob.glob(__import__("os").path.join(sys.argv[1],"**","op_summary*.csv"),recursive=True))
if not paths: print("NA"); raise SystemExit
t=0.0
with open(paths[-1],newline="",encoding="utf-8",errors="replace") as f:
  for row in csv.DictReader(f):
    for k in ("Task Duration(us)","Task Duration(µs)","Task Duration"):
      if k in row and row[k]:
        try: t+=float(str(row[k]).replace(",","").split()[0])
        except: pass
        break
print(f"{t:.3f}" if t>0 else "NA")
PY
}

OFF_TD=""
pass=0; fail=0
run_one() {
  local flag="$1" n="$2" k="$3"
  local slots=$((n * k))
  local tag="st256f_wots_pk${flag}_N${n}_K${k}"
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st=FAIL td=NA ops=NA pct=NA dlt=NA corr=FAIL rc=1
  mkdir -p "$lean"
  echo "===== ${tag} WOTS_PK=${flag} MULTI_INST=${n} BATCH_INST=${k} $(date -Is) ====="

  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST="$k"
    export SLH_WOTS_PK_BATCH="$flag"
    export SLH_FORS_PRF_BATCH=0
    export SLH_MODE=sign SLH_PARAM=256f
    export KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_BUILD}"
    unset PYTHONPATH
    mkdir -p input output
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  rc=$?
  if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
    corr=PASS
  else
    echo "FAIL ${tag} correctness rc=${rc}"
    tail -80 "$log" || true
    echo -e "${tag}\t${flag}\t${n}\t${k}\tFAIL\tFAIL\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tag} | ${flag} | ${n} | ${k} | FAIL | FAIL | NA | NA | NA | NA |" >>"$SUMMARY"
    return 1
  fi
  if [[ ! -x "${CASE_DIR}/${BIN_NAME}" ]]; then
    echo "FAIL ${tag} no_bin"
    echo -e "${tag}\t${flag}\t${n}\t${k}\t${corr}\tNO_BIN\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tag} | ${flag} | ${n} | ${k} | ${corr} | NO_BIN | NA | NA | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  local work="$OUT/_prof_${tag}"
  rm -rf "$work"
  mkdir -p "$work/msprof_raw"
  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST="$k"
    export SLH_WOTS_PK_BATCH="$flag"
    export SLH_MODE=sign SLH_PARAM=256f
    unset PYTHONPATH
    mkdir -p input output
    python3 gen_data.py >>"$log" 2>&1
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="${CASE_DIR}/${BIN_NAME}" \
        --output="$work/msprof_raw" --export=on \
      >"${lean}/msprof.log" 2>&1
  )
  td="$(extract_taskdur "$work")"
  local lean_case
  lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  if [[ -n "${lean_case}" ]]; then
    cp -a "$lean_case" "$lean/" 2>/dev/null || true
  else
    echo "${tag}: no PROF_*"
    tail -40 "${lean}/msprof.log" 2>/dev/null || true
  fi
  [[ "$td" == "NA" ]] && td="$(extract_taskdur "$lean")"

  if [[ "$td" != "NA" ]]; then
    ops="$(python3 -c "print(f'{float(\"${slots}\")/(float(\"${td}\")*1e-6):.3f}')")"
    pct="$(python3 -c "print(f'{100.0*float(\"${td}\")/float(\"${SIGN_BASE_US}\"):.2f}')")"
    if [[ "$flag" == "0" ]]; then
      OFF_TD="$td"
      dlt="0.00"
    elif [[ -n "$OFF_TD" ]]; then
      dlt="$(python3 -c "print(f'{float(\"${td}\")-float(\"${OFF_TD}\"):.3f}')")"
    fi
    st=PASS
  else
    st=PROF_FAIL
  fi

  echo -e "${tag}\t${flag}\t${n}\t${k}\t${corr}\t${st}\t${td}\t${ops}\t${pct}\t${dlt}\t${log}" >>"$TSV"
  echo "| ${tag} | ${flag} | ${n} | ${k} | ${corr} | ${st} | ${td} | ${ops} | ${pct} | ${dlt} |" >>"$SUMMARY"
  echo "RESULT ${tag} corr=${corr} ${st} ΣTD=${td} ops/s=${ops} %Sign=${pct} Δ=${dlt}"
  [[ "$st" == "PASS" ]]
}

for pair in $PAIRS; do
  IFS=':' read -r flag n k <<<"$pair"
  if run_one "$flag" "$n" "$k"; then
    pass=$((pass + 1))
  else
    fail=$((fail + 1))
  fi
done

{
  echo
  echo "## counts"
  echo "- PASS=${pass} FAIL=${fail}"
  echo "- OFF_TD=${OFF_TD:-NA}"
  echo "- done $(date -Is)"
} >>"$SUMMARY"
echo "===== done PASS=${pass} FAIL=${fail} OUT=${OUT} ====="
[[ "$fail" -eq 0 ]]
