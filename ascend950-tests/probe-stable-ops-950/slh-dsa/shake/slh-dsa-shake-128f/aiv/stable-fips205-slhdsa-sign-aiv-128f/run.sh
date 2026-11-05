#!/usr/bin/env bash
# [ASCEND950_STABLE_OPS_ADAPT] Ascend950 probe copy — defaults: SOC=Ascend950PR_9599, CANN 9.1 via use-cann91.
# 禁止用 Ascend910* 的 npu/sim 冒充本树验收。FAIL_FAST 由上层矩阵脚本保证。
# SLH-DSA-SHAKE AscendC 实验算子（非交付）：参数/模式由环境变量选择，目录名不钉死参数组。
# Usage:
#   SLH_PARAM=128f SLH_MODE=keygen bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
#   SLH_PARAM=128s SLH_MODE=sign bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
#   SLH_PARAM=128f SLH_MODE=verify bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
# BATCH 端到端 Sign：**排除 SIM 门禁**（2026-10-13）；NPU 就绪后直接 -r npu。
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
export SLH_PARAM="128f"  # pinned by directory
# 默认可被 SLH_WOTS_LEAF_SHARD 冒烟覆盖为 wots
export SLH_MODE="${SLH_MODE:-sign}"  # directory-pinned sign

# 目录钉死算子：禁止跨算子 SLH_MODE
case "${SLH_MODE}" in
  sign) ;;
  *) echo "[FAIL] sign tree rejects SLH_MODE=${SLH_MODE}"; exit 2 ;;
esac
export MULTI_INST="${MULTI_INST:-1}"   # blockDim=N（核数）
export BATCH_INST="${BATCH_INST:-1}"   # 每核 K 份完整用例；Sign 且 K>1 走跨签名批 FORS_PRF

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
elif [ -f "${HOME}/ascendc/scripts/env.sh" ]; then
  # shellcheck source=/dev/null
  source "${HOME}/ascendc/scripts/env.sh"
  _ASCEND_INSTALL_PATH="${CANN_HOME}"
elif [ -d "$HOME/Ascend/ascend-toolkit/latest" ]; then
  _ASCEND_INSTALL_PATH=$HOME/Ascend/ascend-toolkit/latest
else
  _ASCEND_INSTALL_PATH=/usr/local/Ascend/ascend-toolkit/latest
fi

export ASCEND_TOOLKIT_HOME=${_ASCEND_INSTALL_PATH}
export ASCEND_HOME_PATH=${_ASCEND_INSTALL_PATH}

FILE_NAME="slhdsa_shake"
SIM_LIB="${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib"
if [ ! -d "${SIM_LIB}" ]; then
  SIM_LIB="${_ASCEND_INSTALL_PATH}/toolkit/tools/simulator/${SOC_VERSION}/lib"
fi

if [ "${RUN_MODE}" = "sim" ]; then
  export LD_LIBRARY_PATH=${SIM_LIB}:${LD_LIBRARY_PATH:-}
elif [ "${RUN_MODE}" = "cpu" ]; then
  export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib:${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib/${SOC_VERSION}:${SIM_LIB}:${LD_LIBRARY_PATH:-}
fi

# FORS 批默认关。WOTS_PK：NPU 默认开（整签 −15% @910B3）；CPU/SIM 默认关（SIM 历史偏慢）
export SLH_FORS_PRF_BATCH="${SLH_FORS_PRF_BATCH:-0}"
if [ "${RUN_MODE}" = "npu" ]; then
  export SLH_WOTS_PK_BATCH="${SLH_WOTS_PK_BATCH:-1}"
else
  export SLH_WOTS_PK_BATCH="${SLH_WOTS_PK_BATCH:-0}"
fi
export SLH_WOTS_LEAF_SHARD="${SLH_WOTS_LEAF_SHARD:-0}"
export SLH_XMSS_AUTH_SHARD="${SLH_XMSS_AUTH_SHARD:-0}"
export SLH_SIGN_AUTH_SHARD="${SLH_SIGN_AUTH_SHARD:-0}"
# corr 默认开自检；lean 设 SLH_XMSS_AUTH_SELFCHECK=0
export SLH_XMSS_AUTH_SELFCHECK="${SLH_XMSS_AUTH_SELFCHECK:-1}"
_flag_on() { case "$1" in 0|OFF|off|false|FALSE) echo OFF ;; *) echo ON ;; esac; }
_FORS_PRF_BATCH="$(_flag_on "${SLH_FORS_PRF_BATCH}")"
_WOTS_PK_BATCH="$(_flag_on "${SLH_WOTS_PK_BATCH}")"
_WOTS_LEAF_SHARD="$(_flag_on "${SLH_WOTS_LEAF_SHARD}")"
_XMSS_AUTH_SHARD="$(_flag_on "${SLH_XMSS_AUTH_SHARD}")"
_SIGN_AUTH_SHARD="$(_flag_on "${SLH_SIGN_AUTH_SHARD}")"
_XMSS_AUTH_SELFCHECK="$(_flag_on "${SLH_XMSS_AUTH_SELFCHECK}")"
# xmss auth 切片复用 leaf shard 的 Host 两段 launch / 单槽 gen
if [ "${_XMSS_AUTH_SHARD}" = "ON" ]; then
  _WOTS_LEAF_SHARD=ON
  export SLH_WOTS_LEAF_SHARD=1
fi
echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} CCEC_ARCH=${CCEC_ARCH} SLH_PARAM=${SLH_PARAM} SLH_MODE=${SLH_MODE} MULTI_INST=${MULTI_INST} BATCH_INST=${BATCH_INST} FORS_PRF=${_FORS_PRF_BATCH} WOTS_PK=${_WOTS_PK_BATCH} WOTS_LEAF_SHARD=${_WOTS_LEAF_SHARD} XMSS_AUTH_SHARD=${_XMSS_AUTH_SHARD} SIGN_AUTH_SHARD=${_SIGN_AUTH_SHARD} AUTH_SELFCHECK=${_XMSS_AUTH_SELFCHECK}"

rm -rf "${CURRENT_DIR}/build" "${CURRENT_DIR}/input" "${CURRENT_DIR}/output"
mkdir -p "${CURRENT_DIR}/input" "${CURRENT_DIR}/output"
# leaf/xmss/sign auth shard：1 份 golden / 1 数据槽；MULTI_INST 仅作 blockDim
_LAUNCH_MI="${MULTI_INST}"
_GEN_MI="${MULTI_INST}"
if [ "${_WOTS_LEAF_SHARD}" = "ON" ]; then
  if [ "${SLH_MODE}" != "wots" ]; then
    echo "[ERROR] SLH_WOTS_LEAF_SHARD/XMSS_AUTH_SHARD requires SLH_MODE=wots" >&2
    exit 2
  fi
  _GEN_MI=1
fi
if [ "${_SIGN_AUTH_SHARD}" = "ON" ]; then
  if [ "${SLH_MODE}" != "sign" ]; then
    echo "[ERROR] SLH_SIGN_AUTH_SHARD requires SLH_MODE=sign" >&2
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
  -Dslh_fors_prf_batch="${_FORS_PRF_BATCH}" \
  -Dslh_wots_pk_batch="${_WOTS_PK_BATCH}" \
  -Dslh_wots_leaf_shard="${_WOTS_LEAF_SHARD}" \
  -Dslh_xmss_auth_shard="${_XMSS_AUTH_SHARD}" \
  -Dslh_xmss_auth_selfcheck="${_XMSS_AUTH_SELFCHECK}" \
  -Dslh_sign_auth_shard="${_SIGN_AUTH_SHARD}" \
  -Dinstall_path="${_ASCEND_INSTALL_PATH}"
cmake --build "${CURRENT_DIR}/build" -j"$(nproc)"
if [ "${RUN_MODE}" = "sim" ]; then
  export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-600}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/sim_env.sh"
  sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
fi

# host 读 ./input · ./output；必须在用例目录执行
cd "${CURRENT_DIR}"
# 防并发/半失败残留：kernel 前再确保目录存在（WriteFile 不建父目录）
mkdir -p "${CURRENT_DIR}/input" "${CURRENT_DIR}/output"

case "${RUN_MODE}" in
cpu)
  "${CURRENT_DIR}/${FILE_NAME}_cpu"
  ;;
sim | npu)
  bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" "${CURRENT_DIR}/${FILE_NAME}_npu"
  ;;
*)
  echo "[ERROR] RUN_MODE must be cpu|sim|npu" >&2
  exit 1
  ;;
esac

if [ "${RUN_MODE}" = "sim" ]; then
  camodel_sim_collect_stray "${CURRENT_DIR}"
fi

python3 "${CURRENT_DIR}/verify_result.py"
echo "[SUCCESS] $(basename "${CURRENT_DIR}") (${RUN_MODE}, ${SLH_PARAM}, ${SLH_MODE}, MULTI_INST=${MULTI_INST}, BATCH_INST=${BATCH_INST})"
