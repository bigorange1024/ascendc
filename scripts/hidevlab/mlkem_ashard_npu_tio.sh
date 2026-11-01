#!/usr/bin/env bash
# mlkem_ashard_npu_tio.sh — F203 KEM Â-shard · HiDevLab NPU T_io
#
# 主口径：[T_io] us=… launches=… syncs=… shard=… N=…
# 对照：同树 A_SHARD=0 · MULTI_INST=1 vs A_SHARD=1 · MULTI_INST=k²
#
# 用法（远端 /workspace/ascendc，或本机经 agent_connect --exec）：
#   ASCEND_DEVICE_ID=0 bash scripts/hidevlab/mlkem_ashard_npu_tio.sh
#   OPS="decaps" PARAMS="512" bash scripts/hidevlab/mlkem_ashard_npu_tio.sh
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${REPO_ROOT}"

SOC_VERSION="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"
OPS="${OPS:-decaps encaps keygen}"
PARAMS="${PARAMS:-512 768 1024}"
STAMP="${STAMP:-$(date -u +%Y%m%dT%H%M%SZ)}"
OUT_DIR="${OUT_DIR:-/workspace/user_data/jobs/mlkem_ashard_${STAMP}}"
mkdir -p "${OUT_DIR}"
SUMMARY="${OUT_DIR}/summary.tsv"
echo -e "op\tparam\tlabel\tN\tA_SHARD\tt_io_us\tlaunches\tsyncs\tpass\tlog" >"${SUMMARY}"

set +u
export PATH="/root/.local/bin:/usr/local/python3.12.13/bin:${PATH:-}"
export PYTHONPATH="/root/.local/lib/python3.10/site-packages:${PYTHONPATH:-}"
export LD_LIBRARY_PATH="/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}"
# shellcheck source=/dev/null
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null \
  || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 CMAKE_BUILD_JOBS SOC_VERSION
export ASCENDC_CASE_SUPPORTS_NPU=1

echo "[mlkem-ashard] SOC=${SOC_VERSION} device=${ASCEND_DEVICE_ID} out=${OUT_DIR}"
echo "[mlkem-ashard] ops=${OPS} params=${PARAMS}"

# aarch64：只编 KEM ref（勿跑 ensure_host_arch 全套——机上常缺 libssl-dev/-lcrypto）
if [ ! -x "${REPO_ROOT}/scripts/liboqs_kem_ref" ] || ! scripts/liboqs_kem_ref >/dev/null 2>&1; then
  :
fi
# 以 ELF 架构为准；无 file 时看 readelf/ldd
need_rebuild=1
if [ -x "${REPO_ROOT}/scripts/liboqs_kem_ref" ]; then
  if readelf -h "${REPO_ROOT}/scripts/liboqs_kem_ref" 2>/dev/null | grep -qi 'AArch64\|ARM'; then
    need_rebuild=0
  fi
fi
if [ "${need_rebuild}" = 1 ]; then
  echo "[mlkem-ashard] build aarch64 liboqs_kem_ref"
  bash "${REPO_ROOT}/scripts/build_liboqs_kem_ref.sh"
fi
readelf -h "${REPO_ROOT}/scripts/liboqs_kem_ref" 2>/dev/null | grep -E 'Machine:|Class:' || true

kk_of() {
  case "$1" in
    512) echo k2 ;;
    768) echo k3 ;;
    1024) echo k4 ;;
    *) return 1 ;;
  esac
}
cores_of() {
  case "$1" in
    512) echo 4 ;;
    768) echo 9 ;;
    1024) echo 16 ;;
    *) return 1 ;;
  esac
}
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

parse_tio() {
  # stdin: log → print t_io launches syncs（portable sed）
  local line tio launches syncs
  line="$(grep '\[T_io\]' | tail -1 || true)"
  tio="$(printf '%s' "${line}" | sed -n 's/.*us=\([0-9][0-9]*\).*/\1/p')"
  launches="$(printf '%s' "${line}" | sed -n 's/.*launches=\([0-9][0-9]*\).*/\1/p')"
  syncs="$(printf '%s' "${line}" | sed -n 's/.*syncs=\([0-9][0-9]*\).*/\1/p')"
  echo "${tio} ${launches} ${syncs}"
}

run_one() {
  local op="$1" param="$2" label="$3" n="$4" shard="$5"
  local flag case log rc pass tio launches syncs
  flag="$(flag_of "${op}")"
  case="$(case_dir "${op}" "${param}")"
  log="${OUT_DIR}/${op}_${param}_${label}.log"
  if [ ! -d "${case}" ]; then
    echo "[SKIP] missing ${case}"
    echo -e "${op}\t${param}\t${label}\t${n}\t${shard}\t\t\t\t0\tmissing" >>"${SUMMARY}"
    return 0
  fi
  echo "==== ${op} ${param} ${label} N=${n} A_SHARD=${shard} ===="
  (
    cd "${case}"
    export MULTI_INST="${n}"
    export "${flag}=${shard}"
    # shellcheck disable=SC2086
    env "${flag}=${shard}" MULTI_INST="${n}" ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
      bash run.sh -r npu -v "${SOC_VERSION}"
  ) >"${log}" 2>&1 && rc=0 || rc=$?

  if grep -q '\[SUCCESS\]' "${log}" && grep -q '\[PASS\]' "${log}"; then
    pass=1
  else
    pass=0
  fi
  read -r tio launches syncs <<<"$(parse_tio <"${log}" || true)"
  tio="${tio:-}"
  launches="${launches:-}"
  syncs="${syncs:-}"
  echo -e "${op}\t${param}\t${label}\t${n}\t${shard}\t${tio}\t${launches}\t${syncs}\t${pass}\t${log}" >>"${SUMMARY}"
  echo "[result] ${op} ${param} ${label} pass=${pass} T_io=${tio} rc=${rc}"
  # 正确性失败则停（机时珍贵）；T_io 缺失仍继续记
  if [ "${pass}" != "1" ]; then
    echo "[FATAL] correctness fail — see ${log}" >&2
    tail -40 "${log}" >&2 || true
    exit "${rc:-1}"
  fi
}

for op in ${OPS}; do
  for param in ${PARAMS}; do
    n="$(cores_of "${param}")"
    run_one "${op}" "${param}" base 1 0
    run_one "${op}" "${param}" "ash${n}" "${n}" 1
  done
done

echo "==== SUMMARY ===="
cat "${SUMMARY}"
echo "SUMMARY_TSV=${SUMMARY}"
echo "MLKEM_ASHARD_NPU_DONE out=${OUT_DIR}"
