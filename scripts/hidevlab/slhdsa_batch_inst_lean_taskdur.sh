#!/usr/bin/env bash
# SLH-DSA · N 核每核 K 用例（表 B）· 主口径 T_io + 次指标 ΣTD
#
# 口径（与 qa/pqc_operators_perf_910B3.md 一致）：
#   **主指标 = T_io**（正确性日志 `[T_io]`；input 已在 NPU → 标准输出 Host 可读）
#   完整用例吞吐 op/s = (MULTI_INST × BATCH_INST) / (T_io × 1e-6)
#   ΣTD 仍采 msprof，仅分解；**禁止** host [wall_sec]；**禁**用 ΣTD 冒充主栏
#
#   SLH_MODE=sign|keygen|verify CASE_DIR=... bash scripts/hidevlab/slhdsa_batch_inst_lean_taskdur.sh
#
set -uo pipefail
if [[ -z "${ROOT:-}" ]]; then
  if [[ -d /mnt/workspace/ascendc ]]; then ROOT="/mnt/workspace/ascendc"
  elif [[ -d /workspace/ascendc ]]; then ROOT="/workspace/ascendc"
  else ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"; fi
fi
if [[ -d /mnt/workspace ]]; then
  OUT="${OUT:-/mnt/workspace/slhdsa_batch_inst_lean_$(date -u +%Y%m%dT%H%M%SZ)}"
else
  OUT="${OUT:-${ROOT}/user_data/slhdsa_batch_inst_lean_$(date -u +%Y%m%dT%H%M%SZ)}"
fi
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-900}"
BUDGET_PROF="${BUDGET_PROF:-900}"
SLH_MODE="${SLH_MODE:-sign}"
OP_NAME="${OP_NAME:-$SLH_MODE}"
TREE="${TREE:-stable}"   # stable | incubating
_CASE_PREFIX="stable"
_CASE_KIND="stable"
if [[ "$TREE" == "incubating" ]]; then
  _CASE_PREFIX="exp"
  _CASE_KIND="incubating"
fi
CASE_DIR="${CASE_DIR:-${ROOT}/examples/${_CASE_KIND}/slh-dsa/shake/slh-dsa-shake-128f/aiv/${_CASE_PREFIX}-fips205-slhdsa-${SLH_MODE}-aiv-128f}"
# sha2 trees → slhdsa_sha2_npu；shake → slhdsa_shake_npu（勿依赖已存在二进制）
if [[ -z "${BIN_NAME:-}" ]]; then
  if [[ "$CASE_DIR" == *"/sha2/"* || "$CASE_DIR" == *"/slh-dsa-sha2-"* ]]; then
    BIN_NAME="slhdsa_sha2_npu"
  else
    BIN_NAME="slhdsa_shake_npu"
  fi
fi
# space-separated N:K pairs
PAIRS="${PAIRS:-1:1 1:8 2:2}"

mkdir -p "$OUT/lean"
LOG="${OUT}/batch_inst_lean.log"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== SLH BATCH_INST T_io start $(date -Is) ====="
echo "OUT=${OUT} CASE=${CASE_DIR}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null   || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null   || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null   || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/home/developer/Ascend/ascend-toolkit/latest/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
export CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"
unset PYTHONPATH

if ! command -v msprof >/dev/null 2>&1; then
  echo "FATAL: msprof missing"; exit 3
fi
if [[ ! -d "$CASE_DIR" ]]; then
  echo "FATAL: missing ${CASE_DIR}"; exit 3
fi

# 标签用真实参数组（勿写死 128f）
SLH_PARAM_TAG="128f"
if [[ "$CASE_DIR" =~ slh-dsa-(shake|sha2)-([0-9]+[sf]) ]]; then
  SLH_PARAM_TAG="${BASH_REMATCH[2]}"
fi
HASH_TAG="shake"
if [[ "$CASE_DIR" == *"/sha2/"* || "$CASE_DIR" == *"/slh-dsa-sha2-"* ]]; then
  HASH_TAG="sha2"
fi

echo -e "tag\tN\tK\tslots\tstatus\ttio_us\tlaunches\ttask_dur_us\tops_per_s\tlog" >"$TSV"
{
  echo "# SLH-DSA-$(printf '%s' "$HASH_TAG" | tr '[:lower:]' '[:upper:]')-${SLH_PARAM_TAG} ${OP_NAME} · N×K · 主口径 T_io + 次指标 ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- case: $(basename "$CASE_DIR") SLH_MODE=${SLH_MODE} SLH_PARAM=${SLH_PARAM_TAG}"
  echo "- 口径：**T_io** µs；op/s=(N×K)/(T_io×1e-6)；ΣTD 旁注；**禁 host wall**"
  echo "- msprof=$(command -v msprof)"
  echo
  echo "| tag | N | K | slots | status | T_io (µs) | launches | ΣTD (µs) | op/s |"
  echo "|-----|---|---|------:|--------|----------:|---------:|---------:|------:|"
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

run_one() {
  local n="$1" k="$2"
  local slots=$((n * k))
  local tag="slh_${SLH_PARAM_TAG}_${OP_NAME}_N${n}_K${k}"
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st="FAIL" tio="NA" launches="NA" td="NA" ops="NA" rc=1
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Is) ====="

  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST="$k"
    export SLH_MODE
    export SLH_PARAM="$SLH_PARAM_TAG"
    export KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_BUILD}"
    unset PYTHONPATH
    mkdir -p input output
    timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  rc=$?
  if ! grep -qE '\[SUCCESS\]' "$log" || [[ $rc -ne 0 ]]; then
    echo "FAIL ${tag} correctness rc=${rc}"
    tail -40 "$log" || true
    echo -e "${tag}\t${n}\t${k}\t${slots}\tFAIL\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tag} | ${n} | ${k} | ${slots} | FAIL | NA | NA | NA | NA |" >>"$SUMMARY"
    return 1
  fi
  read -r tio launches _ninst tpipe < <(python3 "${ROOT}/scripts/cannlab/parse_tio_from_log.py" "$log") || true

  if [[ ! -x "${CASE_DIR}/${BIN_NAME}" ]]; then
    echo "FAIL ${tag} no_bin"
    echo -e "${tag}\t${n}\t${k}\t${slots}\tNO_BIN\t${tio}\t${launches}\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tag} | ${n} | ${k} | ${slots} | NO_BIN | ${tio} | ${launches} | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  local work="$OUT/_prof_${tag}"
  rm -rf "$work"
  mkdir -p "$work/msprof_raw"
  (
    cd "$CASE_DIR" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" BATCH_INST="$k"
    export SLH_MODE
    export SLH_PARAM="$SLH_PARAM_TAG"
    unset PYTHONPATH
    mkdir -p input output
    python3 gen_data.py >>"$log" 2>&1
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="${CASE_DIR}/${BIN_NAME}" \
        --output="$work/msprof_raw" --export=on \
      >"${lean}/msprof.log" 2>&1
  )
  td="$(extract_taskdur "$work")"
  local lean_case
  lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  if [[ -n "${lean_case}" ]]; then
    cp -a "$lean_case" "$lean/" 2>/dev/null || true
  else
    echo "${tag}: no PROF_* (ΣTD optional)"
    tail -20 "${lean}/msprof.log" 2>/dev/null || true
  fi
  if [[ "$td" == "NA" ]]; then
    td="$(extract_taskdur "$lean")"
  fi

  if [[ "$tio" != "NA" ]]; then
    ops="$(python3 -c "print(round(float(\"${slots}\")/(float(\"${tio}\")*1e-6)))" 2>/dev/null || echo NA)"
    st="PASS"
  else
    st="TIO_FAIL"
  fi

  echo -e "${tag}\t${n}\t${k}\t${slots}\t${st}\t${tio}\t${launches}\t${td}\t${ops}\t${log}" >>"$TSV"
  echo "| ${tag} | ${n} | ${k} | ${slots} | ${st} | ${tio} | ${launches} | ${td} | ${ops} |" >>"$SUMMARY"
  echo "RESULT ${tag} ${st} T_io=${tio} launches=${launches} ΣTD=${td} op/s=${ops}"
  [[ "$st" == "PASS" ]]
}

fail=0
pass=0
for pair in $PAIRS; do
  n="${pair%%:*}"
  k="${pair##*:}"
  if run_one "$n" "$k"; then
    pass=$((pass + 1))
  else
    fail=$((fail + 1))
  fi
done

{
  echo
  echo "## counts"
  echo "- PASS=${pass} FAIL=${fail}"
  echo "- done $(date -Is)"
} >>"$SUMMARY"
echo "===== done PASS=${pass} FAIL=${fail} OUT=${OUT} ====="
[[ "$fail" -eq 0 ]]
