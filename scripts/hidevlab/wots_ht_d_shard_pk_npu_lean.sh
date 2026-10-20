#!/usr/bin/env bash
# HT d=22 × WOTS shard_pk 两段 Host launch · NPU lean（含归约的稀释上界）
# 对照：可与 wots_ht_d_shard（仅 chain、单 launch×d）比 ΣTD / %Sign
#
# 口径：ΣTD←msprof（22×两段=44 kernel 合计）；η=ΣTD(N1)/ΣTD(N)；%Sign=ΣTD/SIGN_BASE；禁 wall
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/wots_ht_d_shard_pk_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-1200}"
BUDGET_PROF="${BUDGET_PROF:-1800}"
PARAM="${PARAM:-128f}"
NS_SHARD="${NS_SHARD:-1 5 7 35}"
HT_D="${HT_D:-22}"
SIGN_BASE_US="${SIGN_BASE_US:-407195}"
PROBE="${ROOT}/ascendc-tests/probe-f205-slhdsa-shake-hash-batch"
BIN_NAME="slh_hash_batch_npu"
LOG="${OUT}/wots_ht_d_shard_pk_npu.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== wots_ht_d_shard_pk NPU lean start $(date -Is) ====="
export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH
command -v msprof >/dev/null || { echo FATAL:msprof; exit 3; }

echo -e "tag\tprobe\tN\tcorr\tstatus\ttask_dur_us\teta_vs_n1\tht_pkg_per_s\tpct_of_sign\tcore_pass\tlog" >"$TSV"
{
  echo "# wots_ht_d_shard_pk · NPU lean ΣTD（d=${HT_D} × shard_pk 两段 launch）"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} PARAM=${PARAM} HT_D=${HT_D} SIGN_BASE_US=${SIGN_BASE_US}"
  echo "- 口径：ΣTD µs（${HT_D}×两段合计）；η=ΣTD(N1)/ΣTD(N)；%Sign=ΣTD/SIGN_BASE；禁 wall"
  echo "- 注：层间无真 HT 消息链；每层 = leaf0 全长 chain + ShakeT PK（WotsSign 上界+归约）"
  echo
  echo "| tag | N | corr | status | ΣTD (µs) | η | ht_pkg/s | %Sign | corePass |"
  echo "|-----|--:|------|--------|---------:|--:|---------:|------:|----------|"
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

N1_TD=""
pass=0; fail=0
run_one() {
  local n="$1" tag="$2"
  local probe=wots_leaf0_shard_pk
  local log="$OUT/${tag}.log" lean="$OUT/lean/${tag}"
  local st=FAIL td=NA eta=NA pps=NA pct=NA corr=FAIL cp=""
  mkdir -p "$lean"
  echo "===== ${tag} MULTI_INST=${n} SLH_HT_D=${HT_D} $(date -Is) ====="
  (
    cd "$PROBE" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_PROBE="$probe" SLH_PARAM="$PARAM" MULTI_INST="$n" SLH_HT_D="$HT_D"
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
      export SLH_PROBE="$probe" SLH_PARAM="$PARAM" MULTI_INST="$n" SLH_HT_D="$HT_D"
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
    echo "CORR_FAIL ${tag} rc=${rc}"; tail -40 "$log" || true
  fi
  if [[ "$td" != "NA" ]]; then
    st=PASS
    pps="$(python3 -c "print(f'{1e6/float(\"$td\"):.3f}')")"
    pct="$(python3 -c "print(f'{100.0*float(\"$td\")/float(\"$SIGN_BASE_US\"):.3f}')")"
    if [[ "$n" == "1" ]]; then N1_TD="$td"; eta="1.000"
    elif [[ -n "$N1_TD" ]]; then
      eta="$(python3 -c "print(f'{float(\"$N1_TD\")/float(\"$td\"):.4f}')")"
    fi
    pass=$((pass+1))
  else
    fail=$((fail+1))
  fi
  echo -e "${tag}\t${probe}\t${n}\t${corr}\t${st}\t${td}\t${eta}\t${pps}\t${pct}\t${cp}\t${log}" >>"$TSV"
  echo "| ${tag} | ${n} | ${corr} | ${st} | ${td} | ${eta} | ${pps} | ${pct}% | ${cp:-—} |" >>"$SUMMARY"
  echo "RESULT ${tag} corr=${corr} ${st} ΣTD=${td} η=${eta} %Sign=${pct} corePass=${cp}"
}
for n in ${NS_SHARD}; do
  run_one "${n}" "htpk_n${n}"
done
{
  echo
  echo "## 读数"
  echo "- 对照仅 chain 的 \`wots_ht_d_shard\`：本刀多 Host 同步×${HT_D} + ShakeT×${HT_D}"
  echo "- N=1 的 %Sign ≈ 含归约的 HT-WOTS 上界占整签比例"
  echo
  echo "## 汇总 pass=${pass} fail=${fail}"
} >>"$SUMMARY"
echo "WOTS_HT_D_SHARD_PK_NPU_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$([[ $fail -eq 0 ]] && echo 0 || echo 1)"
