#!/usr/bin/env bash
# P2b · bridge_oneshot vs bridge_oneshot_mb(L=2/4) · NPU lean ΣTD
# 口径：HashF/s = 35/(ΣTD×1e-6)；相对 oneshot 的加速比 = ΣTD_oneshot/ΣTD_mb
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/p2b_oneshot_mb_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-600}"
BUDGET_PROF="${BUDGET_PROF:-600}"
BATCH="${BATCH:-35}"
PARAM="${PARAM:-128f}"
PROBE="${ROOT}/ascendc-tests/probe-f205-slhdsa-shake-hash-batch"
BIN_NAME="slh_hash_batch_npu"
LOG="${OUT}/p2b_npu.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== P2b oneshot_mb NPU lean ΣTD start $(date -Is) ====="
export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH
command -v msprof >/dev/null || { echo FATAL:msprof; exit 3; }

echo -e "tag\tprobe\tL\tcorr\tstatus\ttask_dur_us\tvs_oneshot\thashf_per_s\tlog" >"$TSV"
{
  echo "# P2b bridge_oneshot_mb · NPU lean ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} PARAM=${PARAM} BATCH=${BATCH}"
  echo "- 口径：ΣTD µs；HashF/s=BATCH/(ΣTD×1e-6)；vs_oneshot=ΣTD_oneshot/ΣTD；禁 wall"
  echo
  echo "| tag | probe | L | corr | status | ΣTD (µs) | vs_oneshot | HashF/s |"
  echo "|-----|-------|--:|------|--------|---------:|-----------:|--------:|"
} >"$SUMMARY"

extract_taskdur() {
  python3 - "$1" <<'PY'
import csv,glob,os,sys
paths=sorted(glob.glob(os.path.join(sys.argv[1],"**","op_summary*.csv"),recursive=True))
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

ONESHOT_TD=""
pass=0; fail=0

run_one() {
  local probe="$1" L="$2" tag="$3"
  local log="$OUT/${tag}.log" lean="$OUT/lean/${tag}"
  local st=FAIL td=NA vs=NA hps=NA corr=FAIL
  mkdir -p "$lean"
  echo "===== ${tag} probe=${probe} L=${L} $(date -Is) ====="
  (
    cd "$PROBE" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_PROBE="$probe" SLH_PARAM="$PARAM" SLH_BATCH="$BATCH" MULTI_INST=1
    export SLH_MB_L="$L"
    unset PYTHONPATH
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  local rc=$?
  if grep -qE '\[SUCCESS\] probe-f205' "$log" && [[ $rc -eq 0 ]]; then
    corr=PASS
    local work="$OUT/_prof_${tag}"
    rm -rf "$work"; mkdir -p "$work/msprof_raw"
    (
      cd "$PROBE" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
      export SLH_PROBE="$probe" SLH_PARAM="$PARAM" SLH_BATCH="$BATCH" MULTI_INST=1 SLH_MB_L="$L"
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
      tail -20 "${lean}/msprof.log" 2>/dev/null || true
    fi
  else
    tail -40 "$log" || true
  fi
  if [[ "$td" != "NA" ]]; then
    st=PASS
    hps="$(python3 -c "print(f'{float(\"$BATCH\")/(float(\"$td\")*1e-6):.3f}')")"
    if [[ "$probe" == "bridge_oneshot" ]]; then
      ONESHOT_TD="$td"
      vs="1.000"
    elif [[ -n "$ONESHOT_TD" ]]; then
      vs="$(python3 -c "print(f'{float(\"$ONESHOT_TD\")/float(\"$td\"):.4f}')")"
    fi
    pass=$((pass+1))
  else
    fail=$((fail+1))
  fi
  echo -e "${tag}\t${probe}\t${L}\t${corr}\t${st}\t${td}\t${vs}\t${hps}\t${log}" >>"$TSV"
  echo "| ${tag} | ${probe} | ${L} | ${corr} | ${st} | ${td} | ${vs} | ${hps} |" >>"$SUMMARY"
  echo "RESULT ${tag} corr=${corr} ${st} ΣTD=${td} vs=${vs} HashF/s=${hps}"
}

run_one bridge_oneshot 1 oneshot_l1
run_one bridge_oneshot_mb 2 mb_l2
run_one bridge_oneshot_mb 4 mb_l4

{
  echo
  echo "## 汇总 pass=${pass} fail=${fail}"
  if [[ -n "$ONESHOT_TD" ]]; then
    echo "- 判据：vs_oneshot≥1.05 才值得继续加深 SoA；否则 kill（同 SHA2 MB）"
  fi
} >>"$SUMMARY"
echo "P2b_NPU_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$([[ $fail -eq 0 ]] && echo 0 || echo 1)"
