#!/usr/bin/env bash
# Gather-INTT + 融合末乘 f · ML-DSA · cpu / SIM_DIRECT sim
# Usage（默认）: bash run.sh -r cpu -v Ascend910B4
#               SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
set -euo pipefail
CURRENT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
_ORIG_ARGS=("$@")
REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"

BUILD_TYPE="Debug"
INSTALL_PREFIX="${CURRENT_DIR}/out"
SOC_VERSION="Ascend910B4"
RUN_MODE="cpu"
# A/B：gather（默认，融末乘）| scalar（Dilithium 经典末 N-pass）
INTT_IMPL="${INTT_IMPL:-gather}"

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
echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} CANN=${_ASCEND_INSTALL_PATH} INTT_IMPL=${INTT_IMPL:-gather}"

cd "${CURRENT_DIR}"
set -e
# Step A 门禁（融合公式，与核实现无关）
python3 "${CURRENT_DIR}/scripts/prove_fuse_scale.py"
if [ "${INTT_IMPL}" = "gather" ]; then
  # 禁核内 N-pass（仅约束 Gather 核）
  if grep -E 'for\s*\(.*j.*256|for\s*\(.*;\s*j\s*<\s*256' single_aiv_mldsa_intt.cpp | grep -v '^\s*//' | grep -qi .; then
    echo "[ERROR] kernel appears to contain a j-in-0..255 loop (banned N-pass)" >&2
    exit 3
  fi
  if grep -E '41978|kInvNttF' single_aiv_mldsa_intt.cpp | grep -v '^\s*//' | grep -qi .; then
    echo "[ERROR] kernel must not hardcode f=41978 (scale only via LUT)" >&2
    exit 3
  fi
elif [ "${INTT_IMPL}" != "scalar" ]; then
  echo "[ERROR] INTT_IMPL must be gather|scalar, got '${INTT_IMPL}'" >&2
  exit 2
fi

rm -rf build out
mkdir -p build
cmake -B build -DRUN_MODE="${RUN_MODE}" -DSOC_VERSION="${SOC_VERSION}" \
  -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}" \
  -DASCEND_CANN_PACKAGE_PATH="${_ASCEND_INSTALL_PATH}" \
  -DINTT_IMPL="${INTT_IMPL}"
cmake --build build -j
cmake --install build
rm -f ascendc_kernels_bbit
cp ./out/bin/ascendc_kernels_bbit ./
rm -rf input output
mkdir -p input output
python3 "${CURRENT_DIR}/scripts/gen_data.py"

export LD_LIBRARY_PATH=$(pwd)/out/lib:$(pwd)/out/lib64:${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH
if [ "${RUN_MODE}" = "sim" ]; then
  export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-300}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/sim_env.sh"
  sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
else
  export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-60}"
fi
bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" ./ascendc_kernels_bbit
if [ "${RUN_MODE}" = "sim" ]; then
  camodel_sim_collect_stray "${CURRENT_DIR}"
fi
python3 "${CURRENT_DIR}/scripts/verify_result.py"
echo "[SUCCESS] probe-f204-aiv-ntt-intt-gather (${RUN_MODE} INTT_IMPL=${INTT_IMPL})"
