#!/usr/bin/env bash
# P2a · bridge_oneshot_shard · NPU lean ΣTD
#
# 命题：WOTS 同一步形参短消息 batch=35，N AIV stride 分片是否真并行。
# 矩阵：oneshot N=1（对照）+ shard N∈{1,5,7} · 128f
#
# 口径：ΣTD ← msprof op_summary Task Duration；禁 host wall。
#   shard：总工作量固定 35 HashF → HashF/s = 35/(ΣTD×1e-6)
#   oneshot N=1：同上（单核串行 35）
#   η = ΣTD(shard_N1) / ΣTD(shard_N)（相对单核分片串行的加速）
#
# CANNLab:
#   ROOT=/mnt/workspace/ascendc SOC_VERSION=Ascend910B3 ASCENDC_CASE_SUPPORTS_NPU=1 \
#     bash scripts/hidevlab/p2a_oneshot_shard_npu_lean.sh
#
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/p2a_oneshot_shard_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-600}"
BUDGET_PROF="${BUDGET_PROF:-600}"
BATCH="${BATCH:-35}"
PARAM="${PARAM:-128f}"
# 默认：对照 oneshot_n1 + shard 分片矩阵；可 OVERRIDE：NS_SHARD="1 5 7"
NS_SHARD="${NS_SHARD:-1 2 4 5 7 8 10 20 40}"
RUN_ONESHOT_N1="${RUN_ONESHOT_N1:-1}"
PROBE="${ROOT}/ascendc-tests/probe-f205-slhdsa-shake-hash-batch"
BIN_NAME="slh_hash_batch_npu"
LOG="${OUT}/p2a_npu.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== P2a oneshot_shard NPU lean ΣTD start $(date -Is) ====="
echo "OUT=${OUT} PROBE=${PROBE} SOC=${SOC}"

export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${HOME}/Ascend/cann/tools/profiler/bin:/usr/local/python3.12.13/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null \
  || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
export CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"
unset PYTHONPATH

if ! command -v msprof >/dev/null 2>&1; then
  echo "FATAL: msprof missing"; exit 3
fi
if [[ ! -d "$PROBE" ]]; then
  echo "FATAL: missing probe ${PROBE}"; exit 3
fi

echo -e "tag\tprobe\tN\tbatch\tcorr\tstatus\ttask_dur_us\teta_vs_shard1\thashf_per_s\tcore_pass\tlog" >"$TSV"
{
  echo "# P2a bridge_oneshot_shard · NPU lean ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID} PARAM=${PARAM} BATCH=${BATCH}"
  echo "- 口径：ΣTD µs ← msprof；HashF/s = ${BATCH}/(ΣTD×1e-6)；η=ΣTD(shard_N1)/ΣTD(N)；禁 wall"
  echo
  echo "| tag | probe | N | corr | status | ΣTD (µs) | η | HashF/s | corePass |"
  echo "|-----|-------|--:|------|--------|---------:|--:|--------:|----------|"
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
with open(paths[-1], newline="", encoding="utf-8", errors="replace") as f:
    r = csv.DictReader(f)
    for row in r:
        for k in ("Task Duration(us)", "Task Duration(µs)", "Task Duration"):
            if k in row and row[k]:
                try:
                    total += float(str(row[k]).replace(",", "").split()[0])
                except ValueError:
                    pass
                break
print(f"{total:.3f}" if total > 0 else "NA")
PY
}

extract_corepass() {
  local log="$1"
  # [main] shard corePass: 1 1 1 ...
  grep -E '\[main\] shard corePass:' "$log" 2>/dev/null | tail -1 \
    | sed 's/.*corePass://;s/^ *//;s/ *$//' | tr -s ' ' ',' || echo ""
}

SHARD1_TD=""
pass=0
fail=0

run_one() {
  local probe="$1"
  local n="$2"
  local tag="$3"
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st="FAIL" td="NA" eta="NA" hps="NA" corr="FAIL" cp=""
  mkdir -p "$lean"
  echo "===== ${tag} probe=${probe} MULTI_INST=${n} $(date -Is) ====="
  (
    cd "$PROBE" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export SLH_PROBE="$probe" SLH_PARAM="$PARAM" SLH_BATCH="$BATCH" MULTI_INST="$n"
    export KERNEL_COMPUTE_BUDGET_SEC="$BUDGET_BUILD"
    unset PYTHONPATH
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  local rc=$?
  cp="$(extract_corepass "$log")"
  if grep -qE '\[SUCCESS\] probe-f205' "$log" && [[ $rc -eq 0 ]]; then
    corr="PASS"
  else
    echo "CORR_FAIL ${tag} rc=${rc}"
    tail -40 "$log" || true
  fi

  if [[ "$corr" == "PASS" ]]; then
    local work="$OUT/_prof_${tag}"
    rm -rf "$work"; mkdir -p "$work/msprof_raw"
    (
      cd "$PROBE" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
      export SLH_PROBE="$probe" SLH_PARAM="$PARAM" SLH_BATCH="$BATCH" MULTI_INST="$n"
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
      echo "PROF_FAIL ${tag}"
      tail -30 "${lean}/msprof.log" 2>/dev/null || true
    fi
  fi

  if [[ "$td" != "NA" ]]; then
    st="PASS"
    hps="$(python3 -c "print(f'{float(\"$BATCH\")/(float(\"$td\")*1e-6):.3f}')")"
    if [[ "$probe" == "bridge_oneshot_shard" && "$n" == "1" ]]; then
      SHARD1_TD="$td"
      eta="1.000"
    elif [[ "$probe" == "bridge_oneshot_shard" && -n "$SHARD1_TD" ]]; then
      eta="$(python3 -c "print(f'{float(\"$SHARD1_TD\")/float(\"$td\"):.4f}')")"
    fi
    pass=$((pass + 1))
  else
    fail=$((fail + 1))
  fi

  echo -e "${tag}\t${probe}\t${n}\t${BATCH}\t${corr}\t${st}\t${td}\t${eta}\t${hps}\t${cp}\t${log}" >>"$TSV"
  echo "| ${tag} | ${probe} | ${n} | ${corr} | ${st} | ${td} | ${eta} | ${hps} | ${cp:-—} |" >>"$SUMMARY"
  echo "RESULT ${tag} corr=${corr} ${st} ΣTD=${td} η=${eta} HashF/s=${hps} corePass=${cp}"
}

# 对照：单核完整 batch OneShot
if [[ "${RUN_ONESHOT_N1}" == "1" ]]; then
  run_one bridge_oneshot 1 oneshot_n1
fi
# 分片矩阵（默认含 1/5/7 + 扩扫）
for n in ${NS_SHARD}; do
  run_one bridge_oneshot_shard "${n}" "shard_n${n}"
done

{
  echo
  echo "## 汇总"
  echo "- pass=${pass} fail=${fail}"
  echo "- P2a_NPU_DONE $(date -Is)"
} >>"$SUMMARY"

echo "P2a_NPU_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
echo "SUMMARY=${SUMMARY}"
exit "$([[ $fail -eq 0 ]] && echo 0 || echo 1)"
