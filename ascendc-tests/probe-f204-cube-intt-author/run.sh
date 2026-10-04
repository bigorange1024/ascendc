#!/usr/bin/env bash
# cann-ntt ML-DSA cube-intt 抽离 · 自包含 · cpu / SIM_DIRECT sim
# 禁止运行时依赖仓库根 thirdparty/ 与 aiv-ntt。
set -euo pipefail
CURRENT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
_ORIG_ARGS=("$@")
REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"

BUILD_TYPE="Debug"
INSTALL_PREFIX="${CURRENT_DIR}/out"
SOC_VERSION="Ascend910B4"
RUN_MODE="cpu"

SHORT=r:,v:,i:,b:,p:
LONG=run-mode:,soc-version:,install-path:,build-type:,install-prefix:
OPTS=$(getopt -a --options $SHORT --longoptions $LONG -- "$@")
eval set -- "$OPTS"
while :; do
  case "$1" in
  -r|--run-mode) RUN_MODE="$2"; shift 2 ;;
  -v|--soc-version) SOC_VERSION="$2"; shift 2 ;;
  -i|--install-path) ASCEND_INSTALL_PATH="$2"; shift 2 ;;
  -b|--build-type) BUILD_TYPE="$2"; shift 2 ;;
  -p|--install-prefix) INSTALL_PREFIX="$2"; shift 2 ;;
  --) shift; break ;;
  *) echo "[ERROR] Unexpected option: $1"; exit 1 ;;
  esac
done

# shellcheck source=/dev/null
source "${REPO_ROOT}/scripts/runtime_env.sh"
export ASCENDC_CASE_SUPPORTS_NPU=0
runtime_env_dispatch "${BASH_SOURCE[0]}" "${_ORIG_ARGS[@]}"

if [ "${RUN_MODE}" = "npu" ]; then
  echo "[ERROR] 本探针禁 -r npu（仅 cpu + SIM_DIRECT sim）" >&2
  exit 2
fi

set +e
# shellcheck source=/dev/null
source "${REPO_ROOT}/scripts/env.sh"
_env_rc=$?
set -e
if [ "${_env_rc}" -ne 0 ]; then
  echo "[ERROR] source env.sh failed" >&2
  exit 1
fi

if [ -n "${ASCEND_INSTALL_PATH:-}" ]; then
  _ASCEND_INSTALL_PATH="${ASCEND_INSTALL_PATH}"
elif [ -n "${CANN_HOME:-}" ] && [ -d "${CANN_HOME}" ]; then
  _ASCEND_INSTALL_PATH="${CANN_HOME}"
elif [ -n "${ASCEND_HOME_PATH:-}" ] && [ -d "${ASCEND_HOME_PATH}" ]; then
  _ASCEND_INSTALL_PATH="${ASCEND_HOME_PATH}"
else
  echo "[ERROR] CANN_HOME unset" >&2
  exit 1
fi

export ASCEND_TOOLKIT_HOME="${_ASCEND_INSTALL_PATH}"
export ASCEND_HOME_PATH="${_ASCEND_INSTALL_PATH}"
export ASCEND_CANN_PACKAGE_PATH="${_ASCEND_INSTALL_PATH}"

if [ "${RUN_MODE}" = "sim" ]; then
  export ASCEND_DEVICE_ID=0
  export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib:$LD_LIBRARY_PATH
elif [ "${RUN_MODE}" = "cpu" ]; then
  export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib:${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib/${SOC_VERSION}:${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib:$LD_LIBRARY_PATH
fi
echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} CANN=${_ASCEND_INSTALL_PATH}"

cd "${CURRENT_DIR}"
set -e
rm -rf build out
mkdir -p build
CMAKE_EXTRA=()
if [ "${RUN_MODE}" = "cpu" ]; then
  # ntt_macros.h Clang constexpr workaround → force g++
  CMAKE_EXTRA+=(-DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++)
fi
cmake -B build -DRUN_MODE=${RUN_MODE} -DSOC_VERSION=${SOC_VERSION} \
  -DCMAKE_BUILD_TYPE=${BUILD_TYPE} -DCMAKE_INSTALL_PREFIX=${INSTALL_PREFIX} \
  -DASCEND_CANN_PACKAGE_PATH=${_ASCEND_INSTALL_PATH} \
  "${CMAKE_EXTRA[@]}"
cmake --build build -j
cmake --install build
rm -f ascendc_kernels_bbit
cp ./out/bin/ascendc_kernels_bbit ./
rm -rf input output
mkdir -p input output

PQC_KERNEL=mldsa-poly PQC_OPERATION="${PQC_OPERATION:-intt}" PQC_BATCH="${PQC_BATCH:-1}" \
  PQC_SEED="${PQC_SEED:-1}" NTT_DATA_DIR="${CURRENT_DIR}" \
  python3 "${CURRENT_DIR}/scripts/gen_pqc_data.py"

export LD_LIBRARY_PATH=$(pwd)/out/lib:$(pwd)/out/lib64:${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH
if [ "${RUN_MODE}" = "sim" ]; then
  export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-300}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/sim_env.sh"
  sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
else
  export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-120}"
fi
bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" ./ascendc_kernels_bbit
if [ "${RUN_MODE}" = "sim" ]; then
  camodel_sim_collect_stray "${CURRENT_DIR}"
fi
PQC_KERNEL=mldsa-poly PQC_OPERATION="${PQC_OPERATION:-intt}" \
  python3 "${CURRENT_DIR}/scripts/compare_pqc_data.py" \
  "${CURRENT_DIR}/output/dst.bin" "${CURRENT_DIR}/output/golden.bin"
echo "[SUCCESS] probe-f204-cube-intt-author (${RUN_MODE})"
