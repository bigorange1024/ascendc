#!/bin/bash
# probe-f203-cube-multi-inst-kem-keygen-k2：cube-ntt MIX 多实例（每 AIC 一实例；满卡≤20） KEM.KeyGen（T23）
#
# 满卡模型：blockDim=N → N 个 AIV 各跑 1 份完整 KeyGen（GetBlockIdx 步进 I/O）
# 不是单核串行 ×N。默认 MULTI_INST=2（CPU/SIM 门禁）；实机可 MULTI_INST=20。
#
#   MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
#   SIM_DIRECT=1 MULTI_INST=2 bash run.sh -r sim -v Ascend910B4
#   MULTI_INST=20 bash run.sh -r npu -v Ascend910B3   # 有卡时
set -euo pipefail
CURRENT_DIR=$(
    cd "$(dirname "${BASH_SOURCE:-$0}")"
    pwd
)
_ORIG_ARGS=("$@")
# ascendc-tests/<case> → 仓库根 ../..
REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"

BUILD_TYPE="Debug"
INSTALL_PREFIX="${CURRENT_DIR}/out"
SOC_VERSION="Ascend910B4"
RUN_MODE="cpu"
export MULTI_INST="${MULTI_INST:-2}"

SHORT=r:,v:,i:,b:,p:
LONG=run-mode:,soc-version:,install-path:,build-type:,install-prefix:
OPTS=$(getopt -a --options $SHORT --longoptions $LONG -- "$@")
eval set -- "$OPTS"

while :; do
    case "$1" in
    -r | --run-mode) RUN_MODE="$2"; shift 2 ;;
    -v | --soc-version) SOC_VERSION="$2"; shift 2 ;;
    -i | --install-path) ASCEND_INSTALL_PATH="$2"; shift 2 ;;
    -b | --build-type) BUILD_TYPE="$2"; shift 2 ;;
    -p | --install-prefix) INSTALL_PREFIX="$2"; shift 2 ;;
    --) shift; break ;;
    *) echo "[ERROR] Unexpected option: $1"; exit 1 ;;
    esac
done

# shellcheck source=/dev/null
source "${REPO_ROOT}/scripts/runtime_env.sh"
export ASCENDC_CASE_SUPPORTS_NPU=1
runtime_env_dispatch "${BASH_SOURCE[0]}" "${_ORIG_ARGS[@]}"

set +e
# shellcheck source=/dev/null
source "${REPO_ROOT}/scripts/env.sh"
_env_rc=$?
set -e
if [ "${_env_rc}" -ne 0 ]; then
    echo "[ERROR] source ${REPO_ROOT}/scripts/env.sh failed (rc=${_env_rc})" >&2
    exit 1
fi
if [ -n "${ASCEND_INSTALL_PATH:-}" ]; then
    _ASCEND_INSTALL_PATH="${ASCEND_INSTALL_PATH}"
elif [ -n "${CANN_HOME:-}" ] && [ -d "${CANN_HOME}" ]; then
    _ASCEND_INSTALL_PATH="${CANN_HOME}"
elif [ -n "${ASCEND_HOME_PATH:-}" ] && [ -d "${ASCEND_HOME_PATH}" ]; then
    _ASCEND_INSTALL_PATH="${ASCEND_HOME_PATH}"
else
    echo "[ERROR] CANN_HOME / ASCEND_HOME_PATH 未设置；请检查 scripts/env.sh" >&2
    exit 1
fi
if ! command -v ccec >/dev/null 2>&1; then
    echo "[ERROR] 未找到 ccec。CANN_HOME=${CANN_HOME:-} install=${_ASCEND_INSTALL_PATH}" >&2
    exit 1
fi

export ASCEND_TOOLKIT_HOME="${_ASCEND_INSTALL_PATH}"
export ASCEND_HOME_PATH="${_ASCEND_INSTALL_PATH}"
export ASCEND_CANN_PACKAGE_PATH="${_ASCEND_INSTALL_PATH}"

if [ "${RUN_MODE}" = "npu" ]; then
    # shellcheck source=/dev/null
    source "${REPO_ROOT}/scripts/npu_device_map.sh"
    npu_device_map_apply "${CURRENT_DIR}"
elif [ "${RUN_MODE}" = "sim" ]; then
    export ASCEND_DEVICE_ID=0
fi
echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} MULTI_INST=${MULTI_INST} CANN=${_ASCEND_INSTALL_PATH} DEVICE=${ASCEND_DEVICE_ID:-n/a}"

if [ "${RUN_MODE}" = "sim" ]; then
    export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib:$LD_LIBRARY_PATH
elif [ "${RUN_MODE}" = "cpu" ]; then
    export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib:${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib/${SOC_VERSION}:${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib:$LD_LIBRARY_PATH
elif [ "${RUN_MODE}" = "npu" ]; then
    export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH
fi

set -e
SKIP_BUILD="${SKIP_BUILD:-0}"
RUN_ROUNDS="${RUN_ROUNDS:-1}"
GEN_DATA_EACH_ROUND="${GEN_DATA_EACH_ROUND:-0}"
BIN_NAME="ascendc_kernels_bbit"

if [ "${SKIP_BUILD}" = "1" ] && [ -x "./${BIN_NAME}" ] && [ -x "./out/bin/${BIN_NAME}" ]; then
    echo "[build] SKIP_BUILD=1 reuse ./${BIN_NAME}"
else
    rm -rf build out
    mkdir -p build
    cmake -B build \
        -DRUN_MODE=${RUN_MODE} \
        -DSOC_VERSION=${SOC_VERSION} \
        -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
        -DCMAKE_INSTALL_PREFIX=${INSTALL_PREFIX} \
        -DASCEND_CANN_PACKAGE_PATH=${_ASCEND_INSTALL_PATH}
    cmake --build build -j"${CMAKE_BUILD_JOBS:-2}"
    cmake --install build
    rm -f "${BIN_NAME}"
    cp "./out/bin/${BIN_NAME}" ./
fi

export LD_LIBRARY_PATH=$(pwd)/out/lib:$(pwd)/out/lib64:${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH

if [ "${RUN_MODE}" = "sim" ]; then
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-6000}"
    # shellcheck source=/dev/null
    source "${REPO_ROOT}/scripts/sim_env.sh"
    sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
    # shellcheck source=/dev/null
    source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
else
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-600}"
fi

_pass=0
for ((_r=1; _r<=RUN_ROUNDS; _r++)); do
    echo "[round] ${_r}/${RUN_ROUNDS} MULTI_INST=${MULTI_INST} SKIP_BUILD=${SKIP_BUILD}"
    if [ "${_r}" -eq 1 ] || [ "${GEN_DATA_EACH_ROUND}" = "1" ]; then
        rm -rf input output
        mkdir -p input output
        python3 "${CURRENT_DIR}/scripts/gen_data.py"
    else
        mkdir -p output
        find output -mindepth 1 -maxdepth 1 ! -name 'golden_*' ! -name 'cross_backend.txt' ! -name 'meta.txt' -exec rm -rf {} +
    fi
    bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" "./${BIN_NAME}"
    _rc=$?
    if [ "${RUN_MODE}" = "sim" ]; then
        camodel_sim_collect_stray "${CURRENT_DIR}"
    fi
    if [ "${_rc}" -ne 0 ]; then
        echo "[FAIL] kernel exit=${_rc} (${RUN_MODE}) round=${_r}" >&2
        exit "${_rc}"
    fi
    set +e
    python3 "${CURRENT_DIR}/scripts/verify_result.py"
    _vr=$?
    set -e
    if [ "${_vr}" -ne 0 ]; then
        echo "[FAIL] multi-inst verify 未过（${RUN_MODE}）round=${_r}" >&2
        exit "${_vr}"
    fi
    _pass=$((_pass + 1))
    echo "[round] ${_r}/${RUN_ROUNDS} PASS"
done

echo "[SUCCESS] probe-f203-cube-multi-inst-kem-keygen-k2 (${RUN_MODE}) MULTI_INST=${MULTI_INST} rounds=${_pass}/${RUN_ROUNDS}"
exit 0
