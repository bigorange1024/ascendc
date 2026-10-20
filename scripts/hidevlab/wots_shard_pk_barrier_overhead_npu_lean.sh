#!/usr/bin/env bash
# WOTS leaf0 shard_pk · SyncAll vs Host 两段 launch 开销隔离 · NPU lean
#
# 命题：cannbot 说软 SyncAll（轻量）也有开销——到底多大？
# 口径：ΣTD ← msprof；禁 wall。
#   MI=1：none / soft / hard / host 同算量 A/B
#     Δ(soft−none) = 软 SyncAll 开销
#     Δ(hard−none) = 硬 SyncAll 开销（若 PASS）
#     Δ(host−none) = 第二段 launch + aclrtSynchronizeStream 开销
#   MI=5：host PASS 对照；soft/hard 短超时烟测（预期挂/507015）
#
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/wots_pk_barrier_overhead_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-900}"
BUDGET_PROF="${BUDGET_PROF:-900}"
BUDGET_SMOKE_FAIL="${BUDGET_SMOKE_FAIL:-90}"
PARAM="${PARAM:-128f}"
PROBE="${ROOT}/ascendc-tests/probe-f205-slhdsa-shake-hash-batch"
BIN_NAME="slh_hash_batch_npu"
LOG="${OUT}/barrier_overhead_npu.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== WOTS shard_pk barrier overhead NPU lean start $(date -Is) ====="
export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH
command -v msprof >/dev/null || { echo FATAL:msprof; exit 3; }

echo -e "tag\tbarrier\tN\tcorr\tstatus\ttask_dur_us\tdelta_vs_none_us\tleaf0_per_s\tcore_pass\tnote\tlog" >"$TSV"
{
  echo "# WOTS leaf0 shard_pk · SyncAll vs Host 两段 · 开销隔离"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} PARAM=${PARAM} device=${ASCEND_DEVICE_ID}"
  echo "- 口径：ΣTD µs；Δ=ΣTD−ΣTD(none@同N)；禁 wall"
  echo
  echo "| tag | barrier | N | corr | status | ΣTD (µs) | Δ vs none | leaf0/s | corePass | note |"
  echo "|-----|---------|--:|------|--------|---------:|----------:|--------:|----------|------|"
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

declare -A NONE_TD
pass=0; fail=0

run_one() {
  local barrier="$1" n="$2" tag="$3" expect_ok="${4:-1}" budget="${5:-$BUDGET_BUILD}"
  local log="$OUT/${tag}.log" lean="$OUT/lean/${tag}"
  local st=FAIL td=NA dlt=NA lps=NA corr=FAIL cp="" note=""
  mkdir -p "$lean"
  echo "===== ${tag} barrier=${barrier} MULTI_INST=${n} expect_ok=${expect_ok} $(date -Is) ====="
  (
    cd "$PROBE" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_PROBE=wots_leaf0_shard_pk SLH_PARAM="$PARAM" MULTI_INST="$n"
    export SLH_WOTS_PK_BARRIER="$barrier"
    unset PYTHONPATH
    # 强制重配：barrier 改编译宏
    rm -rf build
    timeout --foreground -k 20 "$budget" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  local rc=$?
  cp="$(extract_corepass "$log")"
  # 编译宏是否真正进了 NPU 二进制（防 ccec 漏 -D）
  if [[ "$barrier" == "host" ]]; then
    grep -qE 'barrier=host|phase-shard OK' "$log" || note="macro_miss"
  else
    grep -qE "barrier=${barrier}" "$log" || note="macro_miss"
  fi
  if grep -qE '\[SUCCESS\] probe-f205' "$log" && [[ $rc -eq 0 ]]; then
    corr=PASS
    if [[ "$expect_ok" == "1" ]]; then
      local work="$OUT/_prof_${tag}"
      rm -rf "$work"; mkdir -p "$work/msprof_raw"
      (
        cd "$PROBE" || exit 91
        export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
        export SLH_PROBE=wots_leaf0_shard_pk SLH_PARAM="$PARAM" MULTI_INST="$n"
        export SLH_WOTS_PK_BARRIER="$barrier"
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
        note="${note:+$note;}msprof_miss"
      fi
    else
      note="${note:+$note;}unexpected_PASS"
    fi
  else
    if [[ "$expect_ok" == "0" ]]; then
      corr=FAIL_EXPECTED
      st=PASS
      note="rc=${rc}"
      if grep -qE '507015' "$log"; then note="${note};507015"; fi
      if [[ $rc -eq 124 ]]; then note="${note};timeout"; fi
      pass=$((pass+1))
      echo -e "${tag}\t${barrier}\t${n}\t${corr}\t${st}\t${td}\t${dlt}\t${lps}\t${cp}\t${note}\t${log}" >>"$TSV"
      echo "| ${tag} | ${barrier} | ${n} | ${corr} | ${st} | ${td} | ${dlt} | ${lps} | ${cp:-—} | ${note} |" >>"$SUMMARY"
      echo "RESULT ${tag} corr=${corr} ${st} note=${note}"
      return 0
    fi
    echo "CORR_FAIL ${tag} rc=${rc}"
    tail -40 "$log" || true
    note="rc=${rc}"
  fi
  if [[ "$note" == *macro_miss* ]]; then
    st=FAIL
    td=NA
    fail=$((fail+1))
    echo -e "${tag}\t${barrier}\t${n}\t${corr}\t${st}\t${td}\t${dlt}\t${lps}\t${cp}\t${note}\t${log}" >>"$TSV"
    echo "| ${tag} | ${barrier} | ${n} | ${corr} | ${st} | ${td} | ${dlt} | ${lps} | ${cp:-—} | ${note} |" >>"$SUMMARY"
    echo "RESULT ${tag} corr=${corr} ${st} note=${note} (abort lean: macro miss)"
    return 0
  fi
  if [[ "$td" != "NA" ]]; then
    st=PASS
    lps="$(python3 -c "print(f'{1e6/float(\"$td\"):.3f}')")"
    if [[ "$barrier" == "none" ]]; then
      NONE_TD["$n"]="$td"
      dlt="0.000"
    elif [[ -n "${NONE_TD[$n]:-}" ]]; then
      dlt="$(python3 -c "print(f'{float(\"$td\")-float(\"${NONE_TD[$n]}\"):.3f}')")"
    fi
    pass=$((pass+1))
  else
    if [[ "$expect_ok" == "1" ]]; then
      fail=$((fail+1))
    fi
  fi
  echo -e "${tag}\t${barrier}\t${n}\t${corr}\t${st}\t${td}\t${dlt}\t${lps}\t${cp}\t${note}\t${log}" >>"$TSV"
  echo "| ${tag} | ${barrier} | ${n} | ${corr} | ${st} | ${td} | ${dlt} | ${lps} | ${cp:-—} | ${note:-—} |" >>"$SUMMARY"
  echo "RESULT ${tag} corr=${corr} ${st} ΣTD=${td} Δ=${dlt} leaf0/s=${lps} corePass=${cp} note=${note}"
}

# —— MI=1 开销隔离（主命题）——
run_one none 1 mi1_none 1
run_one soft 1 mi1_soft 1
run_one hard 1 mi1_hard 0 "$BUDGET_SMOKE_FAIL"
run_one host 1 mi1_host 1

# —— MI=5：host 对照 + soft/hard 烟测（预期失败）——
run_one host 5 mi5_host 1
run_one soft 5 mi5_soft 0 "$BUDGET_SMOKE_FAIL"
run_one hard 5 mi5_hard 0 "$BUDGET_SMOKE_FAIL"

{
  echo
  echo "## 读数要点"
  echo "- **软 SyncAll 开销** = ΣTD(soft@MI1) − ΣTD(none@MI1)"
  echo "- **硬 SyncAll 开销** = ΣTD(hard@MI1) − ΣTD(none@MI1)（若 hard PASS）"
  echo "- **Host 两段开销** = ΣTD(host@MI1) − ΣTD(none@MI1)"
  echo "- MI>1 设备 SyncAll 不可用时，签内归约仍走 host 两段；开销用 Host Δ 估"
  echo
  echo "## 汇总 pass=${pass} fail=${fail}"
} >>"$SUMMARY"
echo "WOTS_PK_BARRIER_OVERHEAD_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$([[ $fail -eq 0 ]] && echo 0 || echo 1)"
