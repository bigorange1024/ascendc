#!/bin/bash
# =============================================================================
# probe-f205-slhdsa-shake-hash-batch — E1 Bridge：SLH 形参短消息 batch SHAKE256
# =============================================================================
#
# Usage：
#   SLH_BATCH=1  bash run.sh -r cpu -v Ascend910B4
#   SLH_BATCH=8  bash run.sh -r sim -v Ascend910B4
#   SLH_BATCH=35 bash run.sh -r sim -v Ascend910B4
#
# 环境变量：
#   SLH_BATCH — bridge 模式 batch 条数（默认 35；{1,8,35} + 扫线）
#   SLH_PROBE — bridge|bridge_oneshot|bridge_oneshot_mb|bridge_oneshot_shard|bridge_process|
#               wots_leaf0|wots_leaf0_shard|wots_leaf0_shard_pk|wots_ht_d_shard|wots_xmss_auth_shard|fors_leaves|fors_leaves_shard|
#               fors_leaves_serial|fors_leaves_oneshot|sign_dispatch|sign_dispatch_shard
#   MULTI_INST — *_shard：分片 AIV 数（默认 1）；其它 oneshot：每核完整 batch 份数
#   SLH_HT_D   — wots_leaf0_shard_pk：Host 循环层数（默认 1；HT 估用 22）
#   SLH_WOTS_PK_BARRIER — host|none|soft|hard（默认 host=两段 launch；none/soft/hard=单 launch 融合）
#   SLH_MB_L   — bridge_oneshot_mb：SoA 路数（默认 2；试 2/4）
#   SLH_PARAM — bridge*: 128s|128f|192s|192f|256s|256f（默认 128f；决定 n）
#               wots/fors/dispatch：目前仅 128f|128s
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
# Host golden 需要 tiny_sha3
# shellcheck source=/dev/null
source "${REPO_ROOT}/scripts/ensure_thirdparty_dep.sh"
ensure_thirdparty_dep tiny_sha3 sha3.c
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
export SLH_BATCH="${SLH_BATCH:-35}"
export SLH_PROBE="${SLH_PROBE:-bridge}"
export SLH_PARAM="${SLH_PARAM:-128f}"

echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} SLH_PROBE=${SLH_PROBE} SLH_BATCH=${SLH_BATCH} SLH_PARAM=${SLH_PARAM}"

if [ -f "${HOME}/ascendc/scripts/env.sh" ]; then
    # shellcheck source=/dev/null
    source "${HOME}/ascendc/scripts/env.sh"
    _ASCEND_INSTALL_PATH="${CANN_HOME}"
fi

FILE_NAME="slh_hash_batch"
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
    -Dslh_probe="${SLH_PROBE}" \
    -Dinstall_path="${_ASCEND_INSTALL_PATH}"
cmake --build build -j

# 防挂死预算：sim/npu 同档；sim_env 仅 sim
if [ "${RUN_MODE}" = "sim" ] || [ "${RUN_MODE}" = "npu" ]; then
    case "${SLH_PROBE}" in
    wots_leaf0 | wots_leaf0_shard | wots_leaf0_shard_pk | wots_ht_d_shard | wots_xmss_auth_shard | fors_leaves_serial | fors_leaves_oneshot | sign_dispatch | sign_dispatch_shard)
        export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-3600}"
        ;;
    fors_leaves | fors_leaves_shard | bridge_oneshot | bridge_oneshot_mb | bridge_oneshot_shard | bridge_process)
        export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-600}"
        ;;
    *)
        export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-120}"
        ;;
    esac
fi
if [ "${RUN_MODE}" = "sim" ]; then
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
echo "[SUCCESS] probe-f205-slhdsa-shake-hash-batch (${RUN_MODE}, probe=${SLH_PROBE}, batch=${SLH_BATCH}, param=${SLH_PARAM})"
