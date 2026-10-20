#!/usr/bin/env bash
# Sign Host · 22 层 auth 7 叶分片 · NPU lean ΣTD（整签）
# 对照：基线 WOTS_PK_BATCH=ON 单 launch（346208） vs SIGN_AUTH_SHARD Host 环 N∈{1,5,7,35}
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/sign_auth_shard_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-2400}"
BUDGET_PROF="${BUDGET_PROF:-2400}"
SIGN_BASE_US="${SIGN_BASE_US:-346208}"
SIGN_OFF_US="${SIGN_OFF_US:-407218}"
CASE_DIR="${CASE_DIR:-${ROOT}/examples/incubating/slh-dsa/shake/slh-dsa-shake-128f/aiv/exp-fips205-slhdsa-sign-aiv-128f}"
BIN_NAME="slhdsa_shake_npu"
# space-separated tags: baseline:N  or  shard:N
PAIRS="${PAIRS:-baseline:1 shard:1 shard:5 shard:7 shard:35}"

mkdir -p "$OUT/lean"
LOG="${OUT}/sign_auth_shard_npu.log"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== sign_auth_shard NPU lean start $(date -Is) ====="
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

echo -e "tag\tmode\tN\tcorr\tstatus\ttask_dur_us\teta\tpct_of_sign_on\tdelta_vs_on\tlog" >"$TSV"
{
  echo "# Sign Host · AUTH 7-leaf ×22 · NPU lean ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} SIGN_BASE_US=${SIGN_BASE_US}（WOTS_PK_BATCH=ON） SIGN_OFF_US=${SIGN_OFF_US}"
  echo "- baseline=单 launch Sign；shard=FORS+22×(SHARD→sync→REDUCE)；禁 wall"
  echo
  echo "| tag | mode | N | corr | status | ΣTD (µs) | η | %SignON | Δ vs ON |"
  echo "|-----|------|--:|------|--------|---------:|--:|--------:|---------:|"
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

N1_SHARD_TD=""
ON_TD=""
pass=0; fail=0
run_one() {
  local mode="$1" n="$2"
  local tag="sign_${mode}_N${n}"
  local log="$OUT/${tag}.log" lean="$OUT/lean/${tag}"
  local st=FAIL td=NA eta=NA pct=NA dlt=NA corr=FAIL rc=1
  local shard_flag=0
  mkdir -p "$lean"
  if [[ "$mode" == "shard" ]]; then shard_flag=1; fi
  echo "===== ${tag} SIGN_AUTH_SHARD=${shard_flag} MULTI_INST=${n} $(date -Is) ====="

  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST=1
    export SLH_MODE=sign SLH_PARAM=128f
    export SLH_FORS_PRF_BATCH=0
    export SLH_WOTS_PK_BATCH=1
    export SLH_SIGN_AUTH_SHARD="$shard_flag"
    export SLH_XMSS_AUTH_SHARD=0 SLH_WOTS_LEAF_SHARD=0
    export KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_BUILD}"
    unset PYTHONPATH
    mkdir -p input output
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  rc=$?
  if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
    corr=PASS
  else
    echo "CORR_FAIL ${tag}"; tail -40 "$log"
    fail=$((fail+1))
    echo -e "${tag}\t${mode}\t${n}\t${corr}\tFAIL\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tag} | ${mode} | ${n} | ${corr} | FAIL | — | — | — | — |" >>"$SUMMARY"
    return
  fi

  local work="$OUT/_prof_${tag}"
  rm -rf "$work"; mkdir -p "$work/msprof_raw"
  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_MODE=sign SLH_PARAM=128f
    export SLH_FORS_PRF_BATCH=0 SLH_WOTS_PK_BATCH=1
    export SLH_SIGN_AUTH_SHARD="$shard_flag"
    export SLH_XMSS_AUTH_SHARD=0 SLH_WOTS_LEAF_SHARD=0
    unset PYTHONPATH
    # gen 单槽；launch 用 N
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
    st=PASS
    pass=$((pass+1))
    pct="$(python3 -c "print(f'{100.0*float(\"$td\")/float(\"$SIGN_BASE_US\"):.2f}')")"
    if [[ "$mode" == "baseline" && "$n" == "1" ]]; then
      ON_TD="$td"
      dlt="0.00%"
      eta="1.00"
    elif [[ "$mode" == "shard" && "$n" == "1" ]]; then
      N1_SHARD_TD="$td"
      eta="1.00"
      if [[ -n "$ON_TD" && "$ON_TD" != "NA" ]]; then
        dlt="$(python3 -c "print(f'{100.0*(float(\"$td\")-float(\"$ON_TD\"))/float(\"$ON_TD\"):+.2f}%')")"
      fi
    else
      if [[ -n "$N1_SHARD_TD" && "$N1_SHARD_TD" != "NA" ]]; then
        eta="$(python3 -c "print(f'{float(\"$N1_SHARD_TD\")/float(\"$td\"):.2f}')")"
      fi
      if [[ -n "$ON_TD" && "$ON_TD" != "NA" ]]; then
        dlt="$(python3 -c "print(f'{100.0*(float(\"$td\")-float(\"$ON_TD\"))/float(\"$ON_TD\"):+.2f}%')")"
      fi
    fi
  else
    fail=$((fail+1))
  fi
  echo -e "${tag}\t${mode}\t${n}\t${corr}\t${st}\t${td}\t${eta}\t${pct}\t${dlt}\t${log}" >>"$TSV"
  echo "| ${tag} | ${mode} | ${n} | ${corr} | ${st} | ${td} | ${eta} | ${pct}% | ${dlt} |" >>"$SUMMARY"
  echo "RESULT ${tag} corr=${corr} st=${st} ΣTD=${td} η=${eta} %ON=${pct} Δ=${dlt}"
}

for pair in $PAIRS; do
  mode="${pair%%:*}"
  n="${pair##*:}"
  run_one "$mode" "$n"
done

{
  echo
  echo "## 读数"
  echo "- SIGN_BASE_US(表内 ON 名义)=${SIGN_BASE_US}；实测 baseline N1 ΣTD=${ON_TD:-NA}"
  echo "- shard N1 ΣTD=${N1_SHARD_TD:-NA}；η=shard_N1/shard_N"
  echo "- vs OFF(${SIGN_OFF_US})：若有 N35 再算整签相对旧基线"
  echo
  echo "pass=${pass} fail=${fail}"
} >>"$SUMMARY"
echo "===== done pass=${pass} fail=${fail} $(date -Is) ====="
[[ "$fail" -eq 0 ]]
