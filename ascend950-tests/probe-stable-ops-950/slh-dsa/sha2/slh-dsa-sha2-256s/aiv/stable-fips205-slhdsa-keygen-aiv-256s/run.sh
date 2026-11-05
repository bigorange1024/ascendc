#!/usr/bin/env bash
# [ASCEND950_STABLE_OPS_ADAPT] Ascend950 probe copy — defaults: SOC=Ascend950PR_9599, CANN 9.1 via use-cann91.
# 禁止用 Ascend910* 的 npu/sim 冒充本树验收。FAIL_FAST 由上层矩阵脚本保证。
# SLH-DSA-SHA2 AscendC 实验算子（非交付）· 六参数组
# Usage:
#   SLH_PARAM=128f SLH_MODE=wots bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
#   SLH_PARAM=192s SLH_MODE=keygen bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
# SLH_PARAM ∈ {128s,128f,192s,192f,256s,256f}
set -euo pipefail
CURRENT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
_ORIG_ARGS=("$@")
REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../../.." && pwd)"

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

SOC_VERSION="Ascend950PR_9599"
RUN_MODE="cpu"
export SLH_PARAM="256s"  # pinned by directory
export SLH_MODE="keygen"  # pinned by directory
export MULTI_INST="${MULTI_INST:-1}"   # blockDim=N（核数）
export BATCH_INST="${BATCH_INST:-1}"   # 每核 K 份完整用例（阶段 0：串行槽）
export SLH_KEYGEN_LEAF_SHARD="${SLH_KEYGEN_LEAF_SHARD:-0}"
_flag_on() { case "$1" in 1|ON|on|true|TRUE|yes|YES) echo ON;; *) echo OFF;; esac; }
_KEYGEN_LEAF_SHARD="$(_flag_on "${SLH_KEYGEN_LEAF_SHARD}")"

SHORT=r:,v:,i:,a:
LONG=run-mode:,soc-version:,install-path:,aiv:
OPTS=$(getopt -a --options $SHORT --longoptions $LONG -- "$@")
eval set -- "$OPTS"
while :; do
  case "$1" in
  -r | --run-mode) RUN_MODE="$2"; shift 2 ;;
  -v | --soc-version) SOC_VERSION="$2"; shift 2 ;;
  -i | --install-path) ASCEND_INSTALL_PATH="$2"; shift 2 ;;
  -a | --aiv) MULTI_INST="$2"; export MULTI_INST; shift 2 ;;
  --) shift; break ;;
  *) echo "[ERROR] Unexpected option: $1"; exit 1 ;;
  esac
done

# Ascend950PR AIV：须 dav-c310-vec（同 DSA/KEM ascendc cmake）。dav-c220 在 950 上同步即 aclError:507015 核异常，Host 见 pk/sk 全 0。
if [[ "${SOC_VERSION}" == Ascend950* ]]; then
  CCEC_ARCH="${CCEC_ARCH_OVERRIDE:-dav-c310-vec}"
else
  CCEC_ARCH="${CCEC_ARCH_OVERRIDE:-dav-c220}"
fi


# shellcheck source=/dev/null
source "${REPO_ROOT}/scripts/runtime_env.sh"
export ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-1}"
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

FILE_NAME="slhdsa_sha2"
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

echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} CCEC_ARCH=${CCEC_ARCH} SLH_PARAM=${SLH_PARAM} SLH_MODE=${SLH_MODE} MULTI_INST=${MULTI_INST} BATCH_INST=${BATCH_INST} KEYGEN_LEAF_SHARD=${_KEYGEN_LEAF_SHARD}"

rm -rf "${CURRENT_DIR}/build" "${CURRENT_DIR}/input" "${CURRENT_DIR}/output"
mkdir -p "${CURRENT_DIR}/input" "${CURRENT_DIR}/output"
_LAUNCH_MI="${MULTI_INST}"
_GEN_MI="${MULTI_INST}"
if [ "${_KEYGEN_LEAF_SHARD}" = "ON" ]; then
  if [ "${SLH_MODE}" != "keygen" ]; then
    echo "[ERROR] SLH_KEYGEN_LEAF_SHARD requires SLH_MODE=keygen" >&2
    exit 2
  fi
  _GEN_MI=1
  export BATCH_INST=1
fi
MULTI_INST="${_GEN_MI}" BATCH_INST="${BATCH_INST}" python3 "${CURRENT_DIR}/gen_data.py"
export MULTI_INST="${_LAUNCH_MI}"

cmake -S "${CURRENT_DIR}" -B "${CURRENT_DIR}/build" \
  -Dproduct_type="${SOC_VERSION}" \
  -Dsim_device="${SOC_VERSION}" \
  -Dtikicpu_lib_device="${SOC_VERSION}" \
  -Dccec_aicore_arch="${CCEC_ARCH}" \
  -Drun_mode="${RUN_MODE}" \
  -Dslh_keygen_leaf_shard="${_KEYGEN_LEAF_SHARD}" \
  -Dinstall_path="${_ASCEND_INSTALL_PATH}"
cmake --build "${CURRENT_DIR}/build" -j

if [ "${RUN_MODE}" = "sim" ]; then
  export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-3600}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/sim_env.sh"
  sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
fi

cd "${CURRENT_DIR}"

# 防并发/半失败残留：kernel 前再确保目录存在（WriteFile 不建父目录）
mkdir -p "${CURRENT_DIR}/input" "${CURRENT_DIR}/output"
cd "${CURRENT_DIR}"
case "${RUN_MODE}" in
cpu) "./${FILE_NAME}_cpu" ;;
sim | npu) bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" "./${FILE_NAME}_npu" ;;
*) echo "[ERROR] RUN_MODE"; exit 1 ;;
esac

if [ "${RUN_MODE}" = "sim" ]; then
  camodel_sim_collect_stray "${CURRENT_DIR}"
fi

python3 "${CURRENT_DIR}/verify_result.py"
echo "[SUCCESS] $(basename "${CURRENT_DIR}") (${RUN_MODE}, ${SLH_PARAM}, ${SLH_MODE}, MULTI_INST=${MULTI_INST}, BATCH_INST=${BATCH_INST})"
