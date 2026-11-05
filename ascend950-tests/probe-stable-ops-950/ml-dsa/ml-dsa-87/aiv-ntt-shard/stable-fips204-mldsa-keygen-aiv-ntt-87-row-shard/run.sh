#!/usr/bin/env bash
# [ASCEND950_STABLE_OPS_ADAPT] Ascend950 probe copy — defaults: SOC=Ascend950PR_9599, CANN 9.1 via use-cann91.
# 禁止用 Ascend910* 的 npu/sim 冒充本树验收。FAIL_FAST 由上层矩阵脚本保证。
# ML-DSA-87 KeyGen · 行分片实验（F205 V2 风格 Host 三段 launch）
#
# 基线正确性：
#   bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
# 行分片 CPU / SIM（单用例 · K=4 行 · N=4 AIV）：
#   DSA_KEYGEN_ROW_SHARD=1 MULTI_INST=4 bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
#   DSA_KEYGEN_ROW_SHARD=1 MULTI_INST=4 bash run.sh -r sim -v Ascend910B4
set -euo pipefail
CURRENT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
_ORIG_ARGS=("$@")
REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"

# --- ASCEND950_STABLE_OPS_ADAPT: force CANN 9.1 sidecar for 950 track ---
if [[ "${ASCENDC_TRACK:-}" != "ascend950" ]]; then
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/ascend950/use-cann91.sh"
fi
export ASCENDC_TRACK=ascend950
export ASCENDC_CASE_SUPPORTS_NPU=1
# Reject accidental 910 SoC on this probe (override with ALLOW_910_SOC=1)
if [[ "${ALLOW_910_SOC:-0}" != "1" && "${SOC_VERSION:-}" == Ascend910* ]]; then
  echo "[ERROR] SOC_VERSION=${SOC_VERSION} looks like 910; this probe defaults to Ascend950PR_9599." >&2
  echo "        Pass -v Ascend950PR_9599 or set ALLOW_910_SOC=1 only for local experiments." >&2
  exit 2
fi
# --- end ASCEND950_STABLE_OPS_ADAPT ---

BUILD_TYPE="Debug"
INSTALL_PREFIX="${CURRENT_DIR}/out"
SOC_VERSION="Ascend950PR_9599"
RUN_MODE="cpu"
export KEYGEN_MEM="${KEYGEN_MEM:-gm}"
export MULTI_INST="${MULTI_INST:-1}"
export DSA_KEYGEN_VERIFY="${DSA_KEYGEN_VERIFY:-1}"
export RUN_ITERS="${RUN_ITERS:-1}"
export DSA_KEYGEN_ROW_SHARD="${DSA_KEYGEN_ROW_SHARD:-0}"
export DSA_KEYGEN_POLY_SHARD="${DSA_KEYGEN_POLY_SHARD:-0}"
export DSA_KEYGEN_PREP_SHARD="${DSA_KEYGEN_PREP_SHARD:-0}"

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
export ASCENDC_CASE_SUPPORTS_NPU=1
runtime_env_dispatch "${BASH_SOURCE[0]}" "${_ORIG_ARGS[@]}"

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
elif [ "${RUN_MODE}" = "npu" ]; then
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/npu_device_map.sh"
  npu_device_map_apply "${CURRENT_DIR}"
  export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH
elif [ "${RUN_MODE}" = "cpu" ]; then
  export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib:${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib/${SOC_VERSION}:${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib:$LD_LIBRARY_PATH
fi
echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} MULTI_INST=${MULTI_INST} RUN_ITERS=${RUN_ITERS} ROW_SHARD=${DSA_KEYGEN_ROW_SHARD} POLY_SHARD=${DSA_KEYGEN_POLY_SHARD} PREP_SHARD=${DSA_KEYGEN_PREP_SHARD} KEYGEN_MEM=${KEYGEN_MEM:-gm} CANN=${_ASCEND_INSTALL_PATH} DEVICE=${ASCEND_DEVICE_ID:-n/a}"

cd "${CURRENT_DIR}"
set -e
rm -rf build out
mkdir -p build
cmake -B build -DRUN_MODE=${RUN_MODE} -DSOC_VERSION=${SOC_VERSION} \
  -DCMAKE_BUILD_TYPE=${BUILD_TYPE} -DCMAKE_INSTALL_PREFIX=${INSTALL_PREFIX} \
  -DASCEND_CANN_PACKAGE_PATH=${_ASCEND_INSTALL_PATH}
cmake --build build -j"${CMAKE_BUILD_JOBS:-2}"
cmake --install build
rm -f ascendc_kernels_bbit
cp ./out/bin/ascendc_kernels_bbit ./
_preserve_seed=""
if [ "${DSA_KG_EXT_SEED:-0}" = "1" ] && [ -f "${CURRENT_DIR}/input/seed.bin" ]; then
  _preserve_seed="$(mktemp)"
  cp -f "${CURRENT_DIR}/input/seed.bin" "${_preserve_seed}"
fi
rm -rf input output
mkdir -p input output
if [ -n "${_preserve_seed}" ]; then
  cp -f "${_preserve_seed}" "${CURRENT_DIR}/input/seed.bin"
  rm -f "${_preserve_seed}"
fi
python3 "${CURRENT_DIR}/scripts/gen_data.py"

export LD_LIBRARY_PATH=$(pwd)/out/lib:$(pwd)/out/lib64:${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH
if [ "${RUN_MODE}" = "sim" ]; then
  _bud="${KERNEL_COMPUTE_BUDGET_SEC:-1800}"
  if [ "${_bud}" -lt 1800 ]; then _bud=1800; fi
  export KERNEL_COMPUTE_BUDGET_SEC="${_bud}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/sim_env.sh"
  sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
else
  _bud="${KERNEL_COMPUTE_BUDGET_SEC:-600}"
  if [ "${RUN_ITERS}" -gt 1 ]; then
    _need=$(( RUN_ITERS * 5 / 1000 + 120 ))
    if [ "${_bud}" -lt "${_need}" ]; then _bud="${_need}"; fi
  fi
  export KERNEL_COMPUTE_BUDGET_SEC="${_bud}"
fi
bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" ./ascendc_kernels_bbit
if [ "${RUN_MODE}" = "sim" ]; then
  camodel_sim_collect_stray "${CURRENT_DIR}"
fi
if [ "${DSA_KEYGEN_VERIFY}" = "0" ]; then
  echo "[INFO] DSA_KEYGEN_VERIFY=0 skip local verify (liboqs roundtrip 外层对拍)"
else
  python3 "${CURRENT_DIR}/scripts/verify_result.py"
fi
echo "[SUCCESS] stable-fips204-mldsa-keygen-aiv-ntt-87-row-shard (${RUN_MODE} MULTI_INST=${MULTI_INST} RUN_ITERS=${RUN_ITERS} ROW=${DSA_KEYGEN_ROW_SHARD} POLY=${DSA_KEYGEN_POLY_SHARD} PREP=${DSA_KEYGEN_PREP_SHARD})"
