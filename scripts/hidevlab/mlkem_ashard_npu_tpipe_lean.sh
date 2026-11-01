#!/usr/bin/env bash
# mlkem_ashard_npu_tpipe_lean.sh — F203 KEM Â-shard · 多-launch 主口径 T_pipe + lean ΣTD
#
# 默认：仅 shard（最优 N=k²）；RUN_BASELINE=1 时加 base N=1。
#   ASCEND_DEVICE_ID=0 SKIP_LEAN=0 RUN_BASELINE=0 \
#     bash scripts/hidevlab/mlkem_ashard_npu_tpipe_lean.sh
#
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${REPO_ROOT}"

SOC_VERSION="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"
OPS="${OPS:-keygen encaps decaps}"
PARAMS="${PARAMS:-512 768 1024}"
RUN_BASELINE="${RUN_BASELINE:-0}"
SKIP_LEAN="${SKIP_LEAN:-0}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-900}"
STAMP="${STAMP:-$(date -u +%Y%m%dT%H%M%SZ)}"
OUT_DIR="${OUT_DIR:-/workspace/user_data/jobs/mlkem_ashard_tpipe_${STAMP}}"
mkdir -p "${OUT_DIR}/lean"
SUMMARY="${OUT_DIR}/summary.tsv"
LOG="${OUT_DIR}/run.log"
exec > >(tee -a "${LOG}") 2>&1

echo -e "op\tparam\tlabel\tN\tA_SHARD\tt_io_us\tt_pipe_us\tlaunches\ttask_dur_us\tpass\tlog" >"${SUMMARY}"

set +u
export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH="/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}"
# shellcheck source=/dev/null
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null \
  || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 CMAKE_BUILD_JOBS SOC_VERSION ASCENDC_CASE_SUPPORTS_NPU=1

PARSE_TIO="${REPO_ROOT}/scripts/cannlab/parse_tio_from_log.py"

echo "[mlkem-ashard-tpipe] SOC=${SOC_VERSION} device=${ASCEND_DEVICE_ID} out=${OUT_DIR}"
echo "[mlkem-ashard-tpipe] RUN_BASELINE=${RUN_BASELINE} SKIP_LEAN=${SKIP_LEAN} msprof=$(command -v msprof || echo MISSING)"

need_rebuild=1
if [ -x "${REPO_ROOT}/scripts/liboqs_kem_ref" ]; then
  if readelf -h "${REPO_ROOT}/scripts/liboqs_kem_ref" 2>/dev/null | grep -qi 'AArch64\|ARM'; then
    need_rebuild=0
  fi
fi
if [ "${need_rebuild}" = 1 ]; then
  echo "[mlkem-ashard-tpipe] build aarch64 liboqs_kem_ref"
  bash "${REPO_ROOT}/scripts/build_liboqs_kem_ref.sh"
fi

kk_of() { case "$1" in 512) echo k2 ;; 768) echo k3 ;; 1024) echo k4 ;; *) return 1 ;; esac; }
cores_of() { case "$1" in 512) echo 4 ;; 768) echo 9 ;; 1024) echo 16 ;; *) return 1 ;; esac; }
flag_of() {
  case "$1" in
    decaps) echo KEM_DECAPS_A_SHARD ;;
    encaps) echo KEM_ENCAPS_A_SHARD ;;
    keygen) echo KEM_KEYGEN_A_SHARD ;;
    *) return 1 ;;
  esac
}
case_dir() {
  local op="$1" param="$2" kk
  kk="$(kk_of "${param}")"
  echo "${REPO_ROOT}/examples/incubating/ml-kem/ml-kem-${param}/aiv-ntt/exp-fips203-mlkem-kem-${op}-aiv-ntt-${kk}-a-shard"
}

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

find_bin() {
  local d="$1" b
  for b in "${d}/out/bin/ascendc_kernels_bbit" "${d}/ascendc_kernels_bbit" "${d}/build/ascendc_kernels_bbit"; do
    [[ -x "$b" ]] && { echo "$b"; return 0; }
  done
  return 1
}

run_one() {
  local op="$1" param="$2" label="$3" n="$4" shard="$5"
  local flag case log lean rc pass=0 tio=NA tpipe=NA launches=NA td=NA bin work
  flag="$(flag_of "${op}")"
  case="$(case_dir "${op}" "${param}")"
  log="${OUT_DIR}/${op}_${param}_${label}.log"
  lean="${OUT_DIR}/lean/${op}_${param}_${label}"
  mkdir -p "${lean}"
  if [ ! -d "${case}" ]; then
    echo "[SKIP] missing ${case}"
    echo -e "${op}\t${param}\t${label}\t${n}\t${shard}\t\t\t\t\t0\tmissing" >>"${SUMMARY}"
    return 0
  fi
  echo "==== ${op} ${param} ${label} N=${n} A_SHARD=${shard} $(date -Is) ===="
  set +e
  (
    cd "${case}"
    timeout --foreground -k 20 "${BUDGET_CASE}" \
      env "${flag}=${shard}" MULTI_INST="${n}" ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
        bash run.sh -r npu -v "${SOC_VERSION}"
  ) >"${log}" 2>&1
  rc=$?
  set -e
  if grep -qE '\[SUCCESS\]' "${log}" && grep -qE '\[PASS\]' "${log}"; then
    pass=1
  fi
  if [[ -f "${PARSE_TIO}" ]]; then
    local parsed
    parsed="$(python3 "${PARSE_TIO}" "${log}" 2>/dev/null || echo $'NA\tNA\tNA\tNA')"
    tio="$(echo "${parsed}" | awk '{print $1}')"
    launches="$(echo "${parsed}" | awk '{print $2}')"
    tpipe="$(echo "${parsed}" | awk '{print $4}')"
  fi
  if [[ "${SKIP_LEAN}" != "1" && "${pass}" == "1" ]] && command -v msprof >/dev/null 2>&1; then
    bin="$(find_bin "${case}" || true)"
    if [[ -n "${bin:-}" ]]; then
      work="${OUT_DIR}/_prof_${op}_${param}_${label}"
      rm -rf "${work}"
      mkdir -p "${work}/msprof_raw"
      (
        cd "${case}"
        export ASCEND_DEVICE_ID
        export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:$(pwd)/lib:${LD_LIBRARY_PATH:-}"
        app_bin="./out/bin/ascendc_kernels_bbit"
        [[ -x "${app_bin}" ]] || app_bin="${bin}"
        # binary reads shard/N from env at runtime when re-launched
        timeout --foreground -k 20 "${BUDGET_PROF}" \
          env "${flag}=${shard}" MULTI_INST="${n}" ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
            msprof --application="${app_bin}" --output="${work}/msprof_raw" --export=on \
            >"${lean}/msprof.log" 2>&1
      ) || true
      td="$(extract_taskdur "${work}")"
      lean_case="$(find "${work}" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
      [[ -n "${lean_case}" ]] && cp -a "${lean_case}" "${lean}/" 2>/dev/null || true
      [[ "${td}" == "NA" ]] && td="$(extract_taskdur "${lean}")"
    fi
  fi
  echo -e "${op}\t${param}\t${label}\t${n}\t${shard}\t${tio}\t${tpipe}\t${launches}\t${td}\t${pass}\t${log}" >>"${SUMMARY}"
  echo "RESULT ${op} ${param} ${label} pass=${pass} T_io=${tio} T_pipe=${tpipe} ΣTD=${td} launches=${launches}"
  if [[ "${pass}" != "1" ]]; then
    echo "[FATAL] correctness fail — see ${log}" >&2
    tail -40 "${log}" >&2 || true
    exit "${rc:-1}"
  fi
}

for op in ${OPS}; do
  for param in ${PARAMS}; do
    n="$(cores_of "${param}")"
    if [[ "${RUN_BASELINE}" == "1" ]]; then
      run_one "${op}" "${param}" base 1 0
    fi
    run_one "${op}" "${param}" "ash${n}" "${n}" 1
  done
done

echo "==== SUMMARY ===="
cat "${SUMMARY}"
echo "MLKEM_ASHARD_TPIPE_LEAN_DONE out=${OUT_DIR}"
