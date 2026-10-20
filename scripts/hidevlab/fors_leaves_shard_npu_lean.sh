#!/usr/bin/env bash
# FORS leaves shard · NPU lean ΣTD（同层 k 树 stride 分片）
# 对照：fors_leaves N=1（单核全量 ProcessInline）vs fors_leaves_shard N∈NS_SHARD
#
# 口径：ΣTD ← msprof；fors_batch/s = 1e6/ΣTD；η=ΣTD(N1)/ΣTD(N)；
#       ~HashF/s≈66/ΣTD（128f：k=33 × (PRF+F)）；禁 wall
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/fors_leaves_shard_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-900}"
BUDGET_PROF="${BUDGET_PROF:-900}"
PARAM="${PARAM:-128f}"
# 128f k=33；闸门 1/5/7 + 一路一核
NS_SHARD="${NS_SHARD:-1 5 7 33}"
RUN_BASELINE="${RUN_BASELINE:-1}"
HASHF_PER_BATCH="${HASHF_PER_BATCH:-66}"
PROBE="${ROOT}/ascendc-tests/probe-f205-slhdsa-shake-hash-batch"
BIN_NAME="slh_hash_batch_npu"
LOG="${OUT}/fors_shard_npu.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== FORS leaves shard NPU lean start $(date -Is) ====="
export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH
command -v msprof >/dev/null || { echo FATAL:msprof; exit 3; }

echo -e "tag\tprobe\tN\tcorr\tstatus\ttask_dur_us\teta_vs_n1\tfors_batch_per_s\tapprox_hashf_per_s\tcore_pass\tlog" >"$TSV"
{
  echo "# FORS leaves shard · NPU lean ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} PARAM=${PARAM} HASHF_PER_BATCH=${HASHF_PER_BATCH}"
  echo "- 口径：ΣTD µs；fors_batch/s=1e6/ΣTD；~HashF/s≈${HASHF_PER_BATCH}/ΣTD；η=ΣTD(shard_N1)/ΣTD(N)；禁 wall"
  echo
  echo "| tag | probe | N | corr | status | ΣTD (µs) | η | fors_batch/s | ~HashF/s | corePass |"
  echo "|-----|-------|--:|------|--------|---------:|--:|-------------:|---------:|----------|"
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
extract_corepass() {
  grep -E '\[main\] shard corePass:' "$1" 2>/dev/null | tail -1 \
    | sed 's/.*corePass://;s/^ *//;s/ *$//' | tr -s ' ' ',' || echo ""
}

SHARD1_TD=""
pass=0; fail=0

run_one() {
  local probe="$1" n="$2" tag="$3"
  local log="$OUT/${tag}.log" lean="$OUT/lean/${tag}"
  local st=FAIL td=NA eta=NA bps=NA hps=NA corr=FAIL cp=""
  mkdir -p "$lean"
  echo "===== ${tag} probe=${probe} MULTI_INST=${n} $(date -Is) ====="
  (
    cd "$PROBE" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_PROBE="$probe" SLH_PARAM="$PARAM" MULTI_INST="$n"
    unset PYTHONPATH
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  local rc=$?
  cp="$(extract_corepass "$log")"
  if grep -qE '\[SUCCESS\] probe-f205' "$log" && [[ $rc -eq 0 ]]; then
    corr=PASS
    local work="$OUT/_prof_${tag}"
    rm -rf "$work"; mkdir -p "$work/msprof_raw"
    (
      cd "$PROBE" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
      export SLH_PROBE="$probe" SLH_PARAM="$PARAM" MULTI_INST="$n"
      unset PYTHONPATH
      python3 gen_data.py >>"$log" 2>&1
      timeout --foreground -k 20 "$BUDGET_PROF" \
        msprof --application="./${BIN_NAME}" --output="$work/msprof_raw" --export=on \
        >"${lean}/msprof.log" 2>&1
    )
    local lean_case
    lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
    if [[ -n "$lean_case" ]]; then
      cp -a "$lean_case" "$lean/" 2>/dev/null || true
      td="$(extract_taskdur "$lean")"
    else
      tail -30 "${lean}/msprof.log" 2>/dev/null || true
    fi
  else
    echo "CORR_FAIL ${tag} rc=${rc}"
    tail -40 "$log" || true
  fi
  if [[ "$td" != "NA" ]]; then
    st=PASS
    bps="$(python3 -c "print(f'{1e6/float(\"$td\"):.3f}')")"
    hps="$(python3 -c "print(f'{float(\"$HASHF_PER_BATCH\")/(float(\"$td\")*1e-6):.3f}')")"
    if [[ "$probe" == "fors_leaves_shard" && "$n" == "1" ]]; then
      SHARD1_TD="$td"
      eta="1.000"
    elif [[ "$probe" == "fors_leaves_shard" && -n "$SHARD1_TD" ]]; then
      eta="$(python3 -c "print(f'{float(\"$SHARD1_TD\")/float(\"$td\"):.4f}')")"
    fi
    pass=$((pass+1))
  else
    fail=$((fail+1))
  fi
  echo -e "${tag}\t${probe}\t${n}\t${corr}\t${st}\t${td}\t${eta}\t${bps}\t${hps}\t${cp}\t${log}" >>"$TSV"
  echo "| ${tag} | ${probe} | ${n} | ${corr} | ${st} | ${td} | ${eta} | ${bps} | ${hps} | ${cp:-—} |" >>"$SUMMARY"
  echo "RESULT ${tag} corr=${corr} ${st} ΣTD=${td} η=${eta} fors_batch/s=${bps} ~HashF/s=${hps} corePass=${cp}"
}

if [[ "${RUN_BASELINE}" == "1" ]]; then
  run_one fors_leaves 1 base_n1
fi
for n in ${NS_SHARD}; do
  run_one fors_leaves_shard "${n}" "shard_n${n}"
done

{
  echo
  echo "## 汇总 pass=${pass} fail=${fail}"
} >>"$SUMMARY"
echo "FORS_SHARD_NPU_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$([[ $fail -eq 0 ]] && echo 0 || echo 1)"
