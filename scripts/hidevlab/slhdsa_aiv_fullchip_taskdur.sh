#!/usr/bin/env bash
# SLH-DSA stable AIV · N 核每核 K=1（表 A）· 主口径 T_io + 次指标 ΣTD
#
# 语义：blockDim=N；每 AIV 1 份完整 KeyGen/Sign/Verify（BATCH_INST=1）
# 口径：**主=T_io**（正确性日志 `[T_io]`）；op/s=N/(T_io×1e-6)；η=T1/TN
#       ΣTD 仍采 msprof，仅分解；**禁** host wall；**禁**用 ΣTD 冒充主栏
#
#   HASH=shake bash scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh
#   HASH=sha2  bash scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh
#   PARAMS="128f 128s" OPS="keygen sign verify" NS_AIV="1 40"
#
set -uo pipefail
if [[ -z "${ROOT:-}" ]]; then
  if [[ -d /mnt/workspace/ascendc ]]; then ROOT="/mnt/workspace/ascendc"
  elif [[ -d /workspace/ascendc ]]; then ROOT="/workspace/ascendc"
  else ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"; fi
fi
HASH="${HASH:-shake}"   # shake | sha2
if [[ -d /mnt/workspace ]]; then
  OUT="${OUT:-/mnt/workspace/slhdsa_${HASH}_aiv_fullchip_$(date -u +%Y%m%dT%H%M%SZ)}"
else
  OUT="${OUT:-${ROOT}/user_data/slhdsa_${HASH}_aiv_fullchip_$(date -u +%Y%m%dT%H%M%SZ)}"
fi
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-1800}"
BUDGET_PROF="${BUDGET_PROF:-1800}"
FULLCHIP_N="${FULLCHIP_N:-40}"
NS_AIV="${NS_AIV:-1 ${FULLCHIP_N}}"
PARAMS="${PARAMS:-128s 128f 192s 192f 256s 256f}"
OPS="${OPS:-keygen sign verify}"
TREE="${TREE:-stable}"
case "$HASH" in
  shake) BIN_NAME="slhdsa_shake_npu" ;;
  sha2)  BIN_NAME="slhdsa_sha2_npu" ;;
  *) echo "FATAL: HASH must be shake|sha2 (got ${HASH})"; exit 2 ;;
esac
HASH_U="$(printf '%s' "$HASH" | tr '[:lower:]' '[:upper:]')"
LOG="${OUT}/slhdsa_fullchip.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== SLH-DSA-${HASH_U} AIV fullchip T_io start $(date -Is) ====="
echo "OUT=${OUT} HASH=${HASH} BIN=${BIN_NAME}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
export CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"
unset PYTHONPATH

if ! command -v msprof >/dev/null 2>&1; then
  echo "FATAL: msprof missing"; exit 3
fi

echo -e "tree\thash\tparam\top\tN\tstatus\ttio_us\ttpipe_us\tlaunches\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"
{
  echo "# SLH-DSA-${HASH_U} AIV · N 核每核 K=1 · 主口径 T_io + 次指标 ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- HASH=${HASH} TREE=${TREE} PARAMS=${PARAMS} OPS=${OPS}"
  echo "- NS_AIV=${NS_AIV} FULLCHIP_N=${FULLCHIP_N} BATCH_INST=1"
  echo "- 语义：blockDim=N → N 个 AIV 各跑 1 份完整用例"
  echo "- 口径：**T_io** µs（正确性日志）；op/s=N/(T_io×1e-6)；η=T1/TN；ΣTD 旁注；**禁 host wall**"
  echo
  echo "| tree | hash | param | op | N | status | T_io (µs) | T_pipe (µs) | launches | ΣTD (µs) | η | op/s |"
  echo "|------|------|-------|----|---|--------|----------:|-----------:|---------:|---------:|--:|------:|"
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

case_dir() {
  local param="$1" op="$2"
  if [[ "$TREE" == "stable" ]]; then
    echo "${ROOT}/examples/stable/slh-dsa/${HASH}/slh-dsa-${HASH}-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
  else
    echo "${ROOT}/examples/incubating/slh-dsa/${HASH}/slh-dsa-${HASH}-${param}/aiv/exp-fips205-slhdsa-${op}-aiv-${param}"
  fi
}

declare -A T1_MAP

run_one() {
  local param="$1" op="$2" n="$3"
  local tag="slh_${param}_${op}_N${n}"
  local dir
  dir="$(case_dir "$param" "$op")"
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st="FAIL" tio="NA" tpipe="NA" launches="NA" td="NA" eta="NA" ops="NA" rc=1
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Is) dir=${dir} ====="
  if [[ ! -d "$dir" ]]; then
    echo "FAIL missing ${dir}"
    echo -e "${TREE}\t${HASH}\t${param}\t${op}\t${n}\tNO_DIR\tNA\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${TREE} | ${HASH} | ${param} | ${op} | ${n} | NO_DIR | NA | NA | NA | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  (
    cd "$dir" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST=1
    export SLH_PARAM="$param" SLH_MODE="$op"
    export KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_BUILD}"
    unset PYTHONPATH
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  rc=$?
  if ! grep -qE '\[SUCCESS\]' "$log" || [[ $rc -ne 0 ]]; then
    echo "FAIL ${tag} correctness rc=${rc}"
    tail -40 "$log" || true
    echo -e "${TREE}\t${HASH}\t${param}\t${op}\t${n}\tFAIL\tNA\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${TREE} | ${HASH} | ${param} | ${op} | ${n} | FAIL | NA | NA | NA | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  read -r tio launches _ninst tpipe < <(python3 "${ROOT}/scripts/cannlab/parse_tio_from_log.py" "$log") || true

  local bin="${dir}/${BIN_NAME}"
  if [[ ! -x "$bin" ]]; then
    echo "FAIL ${tag} no_bin"
    echo -e "${TREE}\t${HASH}\t${param}\t${op}\t${n}\tNO_BIN\t${tio}\t${tpipe}\t${launches}\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${TREE} | ${HASH} | ${param} | ${op} | ${n} | NO_BIN | ${tio} | ${launches} | NA | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  local work="$OUT/_prof_${tag}"
  rm -rf "$work"
  mkdir -p "$work/msprof_raw"
  (
    cd "$dir" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST=1
    export SLH_PARAM="$param" SLH_MODE="$op"
    unset PYTHONPATH
    python3 gen_data.py >>"$log" 2>&1
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="./${BIN_NAME}" \
        --output="$work/msprof_raw" --export=on \
      >"${lean}/msprof.log" 2>&1
  )
  local lean_case
  lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  if [[ -n "${lean_case}" ]]; then
    cp -a "$lean_case" "$lean/" 2>/dev/null || true
    td="$(extract_taskdur "$lean")"
  else
    echo "${tag}: no PROF_* (ΣTD optional)"
    tail -20 "${lean}/msprof.log" 2>/dev/null || true
  fi

  # 主栏只用 T_io；无 T_io → TIO_FAIL（禁止用 ΣTD 冒充）
  if [[ "$tio" != "NA" ]]; then
    local t1_key="${param}_${op}"
    if [[ "$n" == "1" ]]; then
      T1_MAP["$t1_key"]="$tio"
    fi
    if [[ -n "${T1_MAP[$t1_key]:-}" ]]; then
      eta="$(python3 -c "print(f'{float(\"${T1_MAP[$t1_key]}\")/float(\"$tio\"):.4f}')" 2>/dev/null || echo NA)"
    fi
    ops="$(python3 -c "print(round(float(\"$n\")/(float(\"$tio\")*1e-6)))" 2>/dev/null || echo NA)"
    st="PASS"
  else
    st="TIO_FAIL"
  fi

  echo -e "${TREE}\t${HASH}\t${param}\t${op}\t${n}\t${st}\t${tio}\t${tpipe}\t${launches}\t${td}\t${eta}\t${ops}\t${log}" >>"$TSV"
  echo "| ${TREE} | ${HASH} | ${param} | ${op} | ${n} | ${st} | ${tio} | ${tpipe} | ${launches} | ${td} | ${eta} | ${ops} |" >>"$SUMMARY"
  echo "RESULT ${tag} ${st} T_io=${tio} T_pipe=${tpipe} launches=${launches} ΣTD=${td} η=${eta} op/s=${ops}"
  [[ "$st" == "PASS" ]]
}

fail=0
pass=0
for param in $PARAMS; do
  for op in $OPS; do
    for n in $NS_AIV; do
      if run_one "$param" "$op" "$n"; then
        pass=$((pass + 1))
      else
        fail=$((fail + 1))
      fi
    done
  done
done

{
  echo
  echo "## results.tsv"
  echo '```'
  cat "$TSV"
  echo '```'
  echo
  echo "SLHDSA_FULLCHIP_DONE pass=${pass} fail=${fail} $(date -Is)"
  echo "OUT=${OUT}"
} >>"$SUMMARY"

echo "SLHDSA_FULLCHIP_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$fail"
