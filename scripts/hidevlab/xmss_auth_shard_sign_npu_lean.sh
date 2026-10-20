#!/usr/bin/env bash
# Sign 树内 XMSS auth 7 叶分片 · NPU lean ΣTD（垂直切片，非整签）
# corr 开自检一次；lean 关自检重建一次后扫 N（避免标量 XmssNode 淹没 η）
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/xmss_auth_shard_sign_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-1800}"
BUDGET_PROF="${BUDGET_PROF:-1800}"
SIGN_BASE_US="${SIGN_BASE_US:-346208}"
CASE_DIR="${CASE_DIR:-${ROOT}/examples/incubating/slh-dsa/shake/slh-dsa-shake-128f/aiv/exp-fips205-slhdsa-sign-aiv-128f}"
BIN_NAME="slhdsa_shake_npu"
NS="${NS:-1 5 7 35}"

mkdir -p "$OUT/lean"
LOG="${OUT}/xmss_auth_shard_sign_npu.log"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== xmss_auth_shard_sign NPU lean start $(date -Is) ====="
export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH
command -v msprof >/dev/null || { echo FATAL:msprof; exit 3; }

echo -e "tag\tN\tcorr\tstatus\ttask_dur_us\teta\tpct_of_sign\tlog" >"$TSV"
{
  echo "# XMSS auth 7-leaf shard · Sign-tree · NPU lean ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} SIGN_BASE_US=${SIGN_BASE_US}（整签 WOTS_PK_BATCH=ON）"
  echo "- 口径：ΣTD=两段 launch 之和（**lean 关自检**）；η=ΣTD(N1)/ΣTD(N)；禁 wall"
  echo
  echo "| tag | N | corr | status | ΣTD (µs) | η | %SignON |"
  echo "|-----|--:|------|--------|---------:|--:|--------:|"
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

echo "===== corr N=1 selfcheck ON $(date -Is) ====="
CORR_LOG="$OUT/corr_n1.log"
(
  cd "$CASE_DIR" || exit 91
  export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
  export SLH_MODE=wots SLH_XMSS_AUTH_SHARD=1 SLH_WOTS_PK_BATCH=0 SLH_XMSS_AUTH_SELFCHECK=1
  export MULTI_INST=1 BATCH_INST=1
  unset PYTHONPATH
  timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
) >"$CORR_LOG" 2>&1
if ! grep -qE 'xmss_auth_shard self-check PASS|\[OK\] xmss_auth_shard' "$CORR_LOG" || ! grep -qE '\[SUCCESS\]' "$CORR_LOG"; then
  echo "FATAL corr N=1"; tail -50 "$CORR_LOG"; exit 2
fi
echo "CORR_OK"

echo "===== build lean binary selfcheck OFF $(date -Is) ====="
(
  cd "$CASE_DIR" || exit 91
  export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
  export SLH_MODE=wots SLH_XMSS_AUTH_SHARD=1 SLH_WOTS_PK_BATCH=0 SLH_XMSS_AUTH_SELFCHECK=0
  export MULTI_INST=1 BATCH_INST=1
  unset PYTHONPATH
  timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
) >"$OUT/lean_build.log" 2>&1
if ! grep -qE '\[SUCCESS\]' "$OUT/lean_build.log"; then
  echo "FATAL lean build"; tail -50 "$OUT/lean_build.log"; exit 2
fi
echo "LEAN_BIN_OK"

N1_TD=""
pass=0; fail=0
run_one() {
  local n="$1"
  local tag="xmss_auth_shard_N${n}"
  local log="$OUT/${tag}.log" lean="$OUT/lean/${tag}"
  local st=FAIL td=NA eta=NA pct=NA
  mkdir -p "$lean"
  echo "===== ${tag} lean $(date -Is) ====="
  local work="$OUT/_prof_${tag}"
  rm -rf "$work"; mkdir -p "$work/msprof_raw"
  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_MODE=wots SLH_XMSS_AUTH_SHARD=1 SLH_WOTS_LEAF_SHARD=1 SLH_WOTS_PK_BATCH=0
    export SLH_XMSS_AUTH_SELFCHECK=0
    unset PYTHONPATH
    MULTI_INST=1 BATCH_INST=1 python3 gen_data.py >"$log" 2>&1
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
    if [[ -z "$N1_TD" ]]; then N1_TD="$td"; eta="1.00"
    else eta="$(python3 -c "print(f'{float(\"${N1_TD}\")/float(\"${td}\"):.2f}')")"; fi
    pct="$(python3 -c "print(f'{100.0*float(\"${td}\")/float(\"${SIGN_BASE_US}\"):.2f}')")"
    st=PASS
  else
    st=PROF_FAIL
    tail -30 "${lean}/msprof.log" 2>/dev/null || true
  fi
  echo -e "${tag}\t${n}\tPASS\t${st}\t${td}\t${eta}\t${pct}\t${log}" >>"$TSV"
  echo "| ${tag} | ${n} | PASS | ${st} | ${td} | ${eta} | ${pct} |" >>"$SUMMARY"
  echo "RESULT ${tag} ${st} ΣTD=${td} η=${eta} %SignON=${pct}"
  [[ "$st" == "PASS" ]]
}

for n in $NS; do
  if run_one "$n"; then pass=$((pass+1)); else fail=$((fail+1)); fi
done
{
  echo; echo "## counts"; echo "- PASS=${pass} FAIL=${fail}"; echo "- N1_TD=${N1_TD:-NA}"
  echo "- note: corr N=1 selfcheck ON; lean selfcheck OFF"
  echo "- done $(date -Is)"
} >>"$SUMMARY"
echo "===== done PASS=${pass} FAIL=${fail} OUT=${OUT} ====="
[[ "$fail" -eq 0 ]]
