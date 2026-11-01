#!/usr/bin/env bash
# stable SHA2 Sign V2 · SLH_SIGN_AUTH_SHARD · NPU lean T_io + ΣTD（PARAM=128f|192f|256f|128s|192s|256s）
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
PARAM="${PARAM:-128f}"
OUT="${OUT:-/mnt/workspace/user_data/stable_sha2_sign_auth_shard_${PARAM}_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-3600}"
BUDGET_PROF="${BUDGET_PROF:-3600}"
CASE_DIR="${CASE_DIR:-${ROOT}/examples/stable/slh-dsa/sha2/slh-dsa-sha2-${PARAM}/aiv/stable-fips205-slhdsa-sign-aiv-${PARAM}}"
BIN_NAME="slhdsa_sha2_npu"
PAIRS="${PAIRS:-baseline:1 shard:1 shard:5 shard:7 shard:35}"
# 名义基线（µs）；未知时用实测 baseline
case "$PARAM" in
  128f) SIGN_BASE_US="${SIGN_BASE_US:-346208}" ;;
  192f) SIGN_BASE_US="${SIGN_BASE_US:-900000}" ;;
  256f) SIGN_BASE_US="${SIGN_BASE_US:-1500000}" ;;
  *) SIGN_BASE_US="${SIGN_BASE_US:-346208}" ;;
esac

mkdir -p "$OUT/lean"
LOG="${OUT}/sign_auth_shard_npu.log"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== stable sign_auth_shard ${PARAM} NPU lean start $(date -Is) ====="
echo "OUT=${OUT} CASE=${CASE_DIR}"

export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH

command -v msprof >/dev/null || { echo FATAL:msprof; exit 3; }
[[ -d "$CASE_DIR" ]] || { echo FATAL:missing "$CASE_DIR"; exit 3; }

echo -e "tag\tmode\tN\tcorr\tstatus\tt_io_us\tt_pipe_us\tlaunches\ttask_dur_us\teta\tpct_of_sign_on\tdelta_vs_on\tlog" >"$TSV"
{
  echo "# stable SHA2 Sign V2 · AUTH_SHARD · ${PARAM} · T_io + ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} SIGN_BASE_US=${SIGN_BASE_US}"
  echo
  echo "| tag | mode | N | corr | status | T_io (µs) | T_pipe (µs) | launches | ΣTD (µs) | η | %ON | Δ vs ON |"
  echo "|-----|------|--:|------|--------|----------:|-----------:|---------:|---------:|--:|----:|---------:|"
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

extract_tio() {
  # prints: tio_us  t_pipe_us  launches
  python3 "${ROOT}/scripts/cannlab/parse_tio_from_log.py" "$1" | awk -F"	" '{printf "%s	%s	%s
", $1, $4, $2}'
}

N1_SHARD_TD=""; ON_TD=""; ON_TIO=""
pass=0; fail=0
run_one() {
  local mode="$1" n="$2"
  local tag="sign_${mode}_N${n}"
  local log="$OUT/${tag}.log" lean="$OUT/lean/${tag}"
  local st=FAIL td=NA tio=NA tpipe=NA launches=NA eta=NA pct=NA dlt=NA corr=FAIL rc=1
  local shard_flag=0
  mkdir -p "$lean"
  [[ "$mode" == "shard" ]] && shard_flag=1
  echo "===== ${tag} SIGN_AUTH_SHARD=${shard_flag} MULTI_INST=${n} $(date -Is) ====="
  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST=1
    export SLH_MODE=sign SLH_PARAM="$PARAM"
    export SLH_FORS_PRF_BATCH=0 SLH_WOTS_PK_BATCH=1
    export SLH_SIGN_AUTH_SHARD="$shard_flag"
    export KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_BUILD}"
    unset PYTHONPATH
    mkdir -p input output
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  rc=$?
  if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
    corr=PASS
    IFS=$'\t' read -r tio tpipe launches < <(extract_tio "$log")
  else
    echo "CORR_FAIL ${tag}"; tail -40 "$log"
    fail=$((fail+1))
    echo -e "${tag}\t${mode}\t${n}\t${corr}\tFAIL\tNA\tNA\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tag} | ${mode} | ${n} | ${corr} | FAIL | — | — | — | — | — | — | — |" >>"$SUMMARY"
    return
  fi
  local work="$OUT/_prof_${tag}"
  rm -rf "$work"; mkdir -p "$work/msprof_raw"
  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_MODE=sign SLH_PARAM="$PARAM"
    export SLH_FORS_PRF_BATCH=0 SLH_WOTS_PK_BATCH=1
    export SLH_SIGN_AUTH_SHARD="$shard_flag"
    unset PYTHONPATH
    MULTI_INST=1 BATCH_INST=1 python3 gen_data.py >/dev/null 2>&1 || true
    export MULTI_INST="$n" BATCH_INST=1
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="${CASE_DIR}/${BIN_NAME}" \
        --output="$work/msprof_raw" --export=on \
      >"${lean}/msprof.log" 2>&1
  )
  td="$(extract_taskdur "$work")"
  lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  [[ -n "$lean_case" ]] && cp -a "$lean_case" "$lean/" 2>/dev/null || true
  [[ "$td" == "NA" ]] && td="$(extract_taskdur "$lean")"
  if [[ "$td" != "NA" ]]; then
    st=PASS; pass=$((pass+1))
    pct="$(python3 -c "print(f'{100.0*float(\"$td\")/float(\"$SIGN_BASE_US\"):.2f}')")"
    if [[ "$mode" == "baseline" && "$n" == "1" ]]; then
      ON_TD="$td"; ON_TIO="$tio"; dlt="0.00%"; eta="1.00"
      SIGN_BASE_US="$td"
    elif [[ "$mode" == "shard" && "$n" == "1" ]]; then
      N1_SHARD_TD="$td"; eta="1.00"
      [[ -n "$ON_TD" && "$ON_TD" != "NA" ]] && dlt="$(python3 -c "print(f'{100.0*(float(\"$td\")-float(\"$ON_TD\"))/float(\"$ON_TD\"):+.2f}%')")"
    else
      [[ -n "$N1_SHARD_TD" && "$N1_SHARD_TD" != "NA" ]] && eta="$(python3 -c "print(f'{float(\"$N1_SHARD_TD\")/float(\"$td\"):.2f}')")"
      [[ -n "$ON_TD" && "$ON_TD" != "NA" ]] && dlt="$(python3 -c "print(f'{100.0*(float(\"$td\")-float(\"$ON_TD\"))/float(\"$ON_TD\"):+.2f}%')")"
    fi
  else
    fail=$((fail+1))
  fi
  echo -e "${tag}\t${mode}\t${n}\t${corr}\t${st}\t${tio}\t${tpipe}\t${launches}\t${td}\t${eta}\t${pct}\t${dlt}\t${log}" >>"$TSV"
  echo "| ${tag} | ${mode} | ${n} | ${corr} | ${st} | ${tio} | ${tpipe} | ${launches} | ${td} | ${eta} | ${pct}% | ${dlt} |" >>"$SUMMARY"
  echo "RESULT ${tag} corr=${corr} st=${st} T_io=${tio} T_pipe=${tpipe} launches=${launches} ΣTD=${td} η=${eta} %ON=${pct} Δ=${dlt}"
}

for pair in $PAIRS; do
  mode="${pair%%:*}"; n="${pair##*:}"
  run_one "$mode" "$n"
done
{
  echo; echo "## 读数"
  echo "- 实测 baseline N1 T_io=${ON_TIO:-NA} µs，ΣTD=${ON_TD:-NA} µs；shard N1 ΣTD=${N1_SHARD_TD:-NA} µs"
  echo "pass=${pass} fail=${fail}"
} >>"$SUMMARY"
echo "===== done pass=${pass} fail=${fail} $(date -Is) ====="
[[ "$fail" -eq 0 ]]
