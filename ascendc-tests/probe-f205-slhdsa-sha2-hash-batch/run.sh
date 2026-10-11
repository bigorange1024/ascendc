#!/usr/bin/env bash
# probe-f205-slhdsa-sha2-hash-batch — FIPS 205 HashF Bridge OneShot（单用例 / Batch）
# Usage:
#   SLH_PARAM=128f SLH_BATCH=1  bash run.sh -r cpu -v Ascend910B4
#   SLH_PARAM=192s SLH_BATCH=35 bash run.sh -r sim -v Ascend910B4
# SLH_PARAM ∈ {128s,128f,192s,192f,256s,256f}；Batch 统一 35（对齐 SHAKE / WOTS len@n=16）
set -euo pipefail
CURRENT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
_ORIG_ARGS=("$@")
REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"

SOC_VERSION="Ascend910B4"
RUN_MODE="cpu"
CCEC_ARCH="dav-c220"
export SLH_PARAM="${SLH_PARAM:-128f}"
export SLH_BATCH="${SLH_BATCH:-35}"
export SLH_PROBE="${SLH_PROBE:-bridge_oneshot}"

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

if [ -n "${ASCEND_INSTALL_PATH:-}" ]; then
  _ASCEND_INSTALL_PATH=$ASCEND_INSTALL_PATH
elif [ -n "${ASCEND_HOME_PATH:-}" ]; then
  _ASCEND_INSTALL_PATH=$ASCEND_HOME_PATH
elif [ -d "$HOME/Ascend/cann-9.0.0" ]; then
  _ASCEND_INSTALL_PATH=$HOME/Ascend/cann-9.0.0
elif [ -d "$HOME/Ascend/ascend-toolkit/latest" ]; then
  _ASCEND_INSTALL_PATH=$HOME/Ascend/ascend-toolkit/latest
else
  _ASCEND_INSTALL_PATH=/usr/local/Ascend/ascend-toolkit/latest
fi

export ASCEND_TOOLKIT_HOME=${_ASCEND_INSTALL_PATH}
export ASCEND_HOME_PATH=${_ASCEND_INSTALL_PATH}
export CANN_HOME="${CANN_HOME:-${_ASCEND_INSTALL_PATH}}"

FILE_NAME="sha2_hash_batch"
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

echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} SLH_PARAM=${SLH_PARAM} SLH_BATCH=${SLH_BATCH} SLH_PROBE=${SLH_PROBE}"

rm -rf "${CURRENT_DIR}/build" "${CURRENT_DIR}/input" "${CURRENT_DIR}/output"
mkdir -p "${CURRENT_DIR}/input" "${CURRENT_DIR}/output" "${CURRENT_DIR}/auto_gen"
python3 "${CURRENT_DIR}/gen_data.py"

cmake -S "${CURRENT_DIR}" -B "${CURRENT_DIR}/build" \
  -Dproduct_type="${SOC_VERSION}" \
  -Dsim_device="${SOC_VERSION}" \
  -Dtikicpu_lib_device="${SOC_VERSION}" \
  -Dccec_aicore_arch="${CCEC_ARCH}" \
  -Drun_mode="${RUN_MODE}" \
  -Dinstall_path="${_ASCEND_INSTALL_PATH}"
cmake --build "${CURRENT_DIR}/build" -j

if [ "${RUN_MODE}" = "sim" ]; then
  export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-600}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/sim_env.sh"
  sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
fi

case "${RUN_MODE}" in
cpu) "./${FILE_NAME}_cpu" ;;
sim | npu) bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" "./${FILE_NAME}_npu" ;;
*) echo "[ERROR] RUN_MODE"; exit 1 ;;
esac

if [ "${RUN_MODE}" = "sim" ]; then
  camodel_sim_collect_stray "${CURRENT_DIR}"
fi

python3 "${CURRENT_DIR}/verify_result.py"
echo "[SUCCESS] probe-f205-slhdsa-sha2-hash-batch (${RUN_MODE}, ${SLH_PARAM}, batch=${SLH_BATCH})"
