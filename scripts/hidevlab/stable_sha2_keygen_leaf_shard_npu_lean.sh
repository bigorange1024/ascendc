#!/usr/bin/env bash
# stable SHA2 KeyGen V2 · SLH_KEYGEN_LEAF_SHARD · NPU lean T_io + ΣTD（PARAM=128f|192f|256f|128s|192s|256s）
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
PARAM="${PARAM:-128f}"
OUT="${OUT:-/mnt/workspace/user_data/stable_sha2_keygen_leaf_shard_${PARAM}_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
# s 族叶数大（512/512/256），编译+基线更久
BUDGET_BUILD="${BUDGET_BUILD:-3600}"
BUDGET_PROF="${BUDGET_PROF:-3600}"
CASE_DIR="${CASE_DIR:-${ROOT}/examples/stable/slh-dsa/sha2/slh-dsa-sha2-${PARAM}/aiv/stable-fips205-slhdsa-keygen-aiv-${PARAM}}"
BIN_NAME="slhdsa_sha2_npu"
PAIRS="${PAIRS:-baseline:1 shard:1 shard:5 shard:8 shard:35}"

mkdir -p "$OUT/lean"
LOG="${OUT}/keygen_leaf_shard_npu.log"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== stable keygen_leaf_shard ${PARAM} NPU lean start $(date -Is) ====="
export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH
command -v msprof >/dev/null || { echo FATAL:msprof; exit 3; }
[[ -d "$CASE_DIR" ]] || { echo FATAL:missing "$CASE_DIR"; exit 3; }

echo -e "tag\tmode\tN\tcorr\tstatus\tt_io_us\tt_pipe_us\tlaunches\ttask_dur_us\teta\tdelta_vs_on\tlog" >"$TSV"
{
  echo "# stable SHA2 KeyGen V2 · LEAF_SHARD · ${PARAM}"
  echo "- stamp: $(basename "$OUT") tip=$(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null)"
  echo "| tag | mode | N | corr | status | T_io (µs) | T_pipe (µs) | launches | ΣTD (µs) | η | Δ vs ON |"
  echo "|-----|------|--:|------|--------|----------:|-----------:|---------:|---------:|--:|---------:|"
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

N1_SHARD_TD=""; ON_TD=""; pass=0; fail=0
run_one() {
  local mode="$1"
  local n="$2"
  local tag="kg_${mode}_N${n}"
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st=FAIL td=NA tio=NA tpipe=NA launches=NA eta=NA dlt=NA corr=FAIL shard_flag=0
  mkdir -p "$lean"
  [[ "$mode" == "shard" ]] && shard_flag=1
  echo "===== ${tag} KEYGEN_LEAF_SHARD=${shard_flag} MULTI_INST=${n} $(date -Is) ====="
  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST=1 SLH_MODE=keygen SLH_PARAM="$PARAM"
    export SLH_FORS_PRF_BATCH=0 SLH_WOTS_PK_BATCH=1
    export SLH_KEYGEN_LEAF_SHARD="$shard_flag"
    export KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_BUILD}"
    unset PYTHONPATH
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  if grep -qE '\[SUCCESS\]' "$log"; then
    corr=PASS
    IFS=$'\t' read -r tio tpipe launches < <(extract_tio "$log")
  else
    echo "CORR_FAIL"; tail -30 "$log"; fail=$((fail+1))
    echo -e "${tag}\t${mode}\t${n}\t${corr}\tFAIL\tNA\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tag} | ${mode} | ${n} | ${corr} | FAIL | — | — | — | — | — | — |" >>"$SUMMARY"; return
  fi
  local work="$OUT/_prof_${tag}"; rm -rf "$work"; mkdir -p "$work/msprof_raw"
  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_MODE=keygen SLH_PARAM="$PARAM" SLH_FORS_PRF_BATCH=0 SLH_WOTS_PK_BATCH=1
    export SLH_KEYGEN_LEAF_SHARD="$shard_flag"; unset PYTHONPATH
    MULTI_INST=1 BATCH_INST=1 python3 gen_data.py >/dev/null 2>&1 || true
    export MULTI_INST="$n" BATCH_INST=1
    timeout --foreground -k 20 "$BUDGET_PROF" msprof --application="${CASE_DIR}/${BIN_NAME}" \
      --output="$work/msprof_raw" --export=on >"${lean}/msprof.log" 2>&1
  )
  td="$(extract_taskdur "$work")"
  [[ "$td" == "NA" ]] && td="$(extract_taskdur "$lean")"
  if [[ "$td" != "NA" ]]; then
    st=PASS; pass=$((pass+1))
    if [[ "$mode" == "baseline" && "$n" == "1" ]]; then ON_TD="$td"; dlt="0.00%"; eta="1.00"
    elif [[ "$mode" == "shard" && "$n" == "1" ]]; then N1_SHARD_TD="$td"; eta="1.00"
      [[ -n "$ON_TD" ]] && dlt="$(python3 -c "print(f'{100.0*(float(\"$td\")-float(\"$ON_TD\"))/float(\"$ON_TD\"):+.2f}%')")"
    else
      [[ -n "$N1_SHARD_TD" ]] && eta="$(python3 -c "print(f'{float(\"$N1_SHARD_TD\")/float(\"$td\"):.2f}')")"
      [[ -n "$ON_TD" ]] && dlt="$(python3 -c "print(f'{100.0*(float(\"$td\")-float(\"$ON_TD\"))/float(\"$ON_TD\"):+.2f}%')")"
    fi
  else fail=$((fail+1)); fi
  echo -e "${tag}\t${mode}\t${n}\t${corr}\t${st}\t${tio}\t${tpipe}\t${launches}\t${td}\t${eta}\t${dlt}\t${log}" >>"$TSV"
  echo "| ${tag} | ${mode} | ${n} | ${corr} | ${st} | ${tio} | ${tpipe} | ${launches} | ${td} | ${eta} | ${dlt} |" >>"$SUMMARY"
  echo "RESULT ${tag} T_io=${tio} T_pipe=${tpipe} launches=${launches} ΣTD=${td} η=${eta} Δ=${dlt}"
}
for pair in $PAIRS; do run_one "${pair%%:*}" "${pair##*:}"; done
echo "pass=${pass} fail=${fail}" >>"$SUMMARY"
echo "===== done pass=${pass} fail=${fail} ====="
[[ "$fail" -eq 0 ]]
