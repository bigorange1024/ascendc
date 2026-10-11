#!/bin/bash
# =============================================================================
# probe-f205-sha2-toy — AscendC SHA-256/512 标量 + 优化矩阵探针
# =============================================================================
#
# Usage：
#   SHA2_MODE=s0 bash run.sh -r cpu -v Ascend910B4
#   SHA2_MODE=b0 bash run.sh -r sim -v Ascend910B4
#
# 环境变量：
#   SHA2_MODE — s0|s1|s3|s4|b0|mb4|mb8|pi|aiv|h512（默认 s0）
#   SHA2_CASE — 覆盖默认用例（见 gen_data.py）
#   SHA2_BLOCK_DIM — aiv 模式核数（默认 8）
# =============================================================================
CURRENT_DIR=$(
    cd $(dirname ${BASH_SOURCE:-$0})
    pwd
)
_ORIG_ARGS=("$@")
REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"

SOC_VERSION="Ascend910B4"
RUN_MODE="cpu"
CCEC_ARCH="dav-c220"

SHORT=r:,v:,i:
LONG=run-mode:,soc-version:,install-path:
OPTS=$(getopt -a --options $SHORT --longoptions $LONG -- "$@")
eval set -- "$OPTS"

while :; do
    case "$1" in
    -r | --run-mode) RUN_MODE="$2"; shift 2 ;;
    -v | --soc-version) SOC_VERSION="$2"; shift 2 ;;
    -i | --install-path) ASCEND_INSTALL_PATH="$2"; shift 2 ;;
    --) shift; break ;;
    *) echo "[ERROR] Unexpected option: $1"; exit 1 ;;
    esac
done

# shellcheck source=/dev/null
source "${REPO_ROOT}/scripts/runtime_env.sh"
export ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-0}"
runtime_env_dispatch "${BASH_SOURCE[0]}" "${_ORIG_ARGS[@]}"

if [ -n "$ASCEND_INSTALL_PATH" ]; then
    _ASCEND_INSTALL_PATH=$ASCEND_INSTALL_PATH
elif [ -n "$ASCEND_HOME_PATH" ]; then
    _ASCEND_INSTALL_PATH=$ASCEND_HOME_PATH
elif [ -d "$HOME/Ascend/ascend-toolkit/latest" ]; then
    _ASCEND_INSTALL_PATH=$HOME/Ascend/ascend-toolkit/latest
elif [ -d "$HOME/Ascend/cann" ]; then
    _ASCEND_INSTALL_PATH=$HOME/Ascend/cann
elif [ -d "$HOME/Ascend/cann-9.0.0" ]; then
    _ASCEND_INSTALL_PATH=$HOME/Ascend/cann-9.0.0
else
    _ASCEND_INSTALL_PATH=/usr/local/Ascend/ascend-toolkit/latest
fi

export ASCEND_TOOLKIT_HOME=${_ASCEND_INSTALL_PATH}
export ASCEND_HOME_PATH=${_ASCEND_INSTALL_PATH}
export CANN_HOME="${CANN_HOME:-${_ASCEND_INSTALL_PATH}}"
export SHA2_MODE="${SHA2_MODE:-s0}"
export SHA2_BLOCK_DIM="${SHA2_BLOCK_DIM:-8}"

echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} SHA2_MODE=${SHA2_MODE} SHA2_CASE=${SHA2_CASE:-auto} SHA2_BLOCK_DIM=${SHA2_BLOCK_DIM}"

if [ -f "${HOME}/ascendc/scripts/env.sh" ]; then
    # shellcheck source=/dev/null
    source "${HOME}/ascendc/scripts/env.sh"
    _ASCEND_INSTALL_PATH="${CANN_HOME}"
fi

FILE_NAME="sha2_toy"
SIM_LIB="${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib"
if [ ! -d "${SIM_LIB}" ]; then
    SIM_LIB="${_ASCEND_INSTALL_PATH}/toolkit/tools/simulator/${SOC_VERSION}/lib"
fi

if [ "${RUN_MODE}" = "sim" ]; then
    export LD_LIBRARY_PATH=${SIM_LIB}:${LD_LIBRARY_PATH:-}
elif [ "${RUN_MODE}" = "cpu" ]; then
    export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib:${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib/${SOC_VERSION}:${SIM_LIB}:${LD_LIBRARY_PATH:-}
elif [ "${RUN_MODE}" = "npu" ]; then
    export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/lib64:${LD_LIBRARY_PATH:-}
fi

set -e
rm -rf build input output
mkdir -p input output
python3 "${CURRENT_DIR}/gen_data.py"

cmake -S "${CURRENT_DIR}" -B build \
    -Dproduct_type="${SOC_VERSION}" \
    -Dsim_device="${SOC_VERSION}" \
    -Dtikicpu_lib_device="${SOC_VERSION}" \
    -Dccec_aicore_arch="${CCEC_ARCH}" \
    -Drun_mode="${RUN_MODE}" \
    -Dsha2_mode="${SHA2_MODE}" \
    -Dinstall_path="${_ASCEND_INSTALL_PATH}"
cmake --build build -j

if [ "${RUN_MODE}" = "sim" ]; then
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-300}"
    # shellcheck source=/dev/null
    source "${REPO_ROOT}/scripts/sim_env.sh"
    sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
    # shellcheck source=/dev/null
    source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
fi

case "${RUN_MODE}" in
cpu)
  "./${FILE_NAME}_cpu"
  ;;
sim | npu)
  bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" "./${FILE_NAME}_npu"
  ;;
*)
  echo "[ERROR] RUN_MODE must be cpu|sim|npu (got ${RUN_MODE})" >&2
  exit 1
  ;;
esac

if [ "${RUN_MODE}" = "sim" ]; then
    camodel_sim_collect_stray "${CURRENT_DIR}"
fi

python3 "${CURRENT_DIR}/verify_result.py"
echo "[SUCCESS] probe-f205-sha2-toy (${RUN_MODE}, mode=${SHA2_MODE})"
