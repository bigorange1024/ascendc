#!/bin/bash
# [ASCEND950_STABLE_OPS_ADAPT] Ascend950 probe copy — defaults: SOC=Ascend950PR_9599, CANN 9.1 via use-cann91.
# 禁止用 Ascend910* 的 npu/sim 冒充本树验收。FAIL_FAST 由上层矩阵脚本保证。
# EP07-encaps-1launch：Alg.16/20 Encaps × liboqs；Host launch=1（enc_fused_1）。
# 设备：FO(H/G)+DecodeEk+Encrypt；Host 仅 I/O。本战役默认 cpu+SIM（NPU 另开）。
#
# Usage（默认）：
#   bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
#   SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
#
# 主门禁：host_launch_count=1 + c/K vs liboqs Encaps max=0（verify 失败则本脚本非 0）。
# SKIP_BUILD=1 复用二进制；RUN_ROUNDS=N 同二进制连跑；GEN_DATA_EACH_ROUND=1 每轮重刷输入。
# KERNEL_COMPUTE_BUDGET_SEC：CPU 默认 600；SIM 默认 1800
# 已锁：NTT_N=256 NTT_Q=3329 NTT_REF=kyber NTT_BENCH=3；K=3；du=10 dv=4
# NPU：用户授权上机测卡死/profiling（编一次连跑 N）。
CURRENT_DIR=$(
    cd $(dirname ${BASH_SOURCE:-$0})
    pwd
)
_ORIG_ARGS=("$@")
REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"

# --- ASCEND950_STABLE_OPS_ADAPT: force CANN 9.1 sidecar for 950 track ---
if [[ "${ASCENDC_TRACK:-}" != "ascend950" ]]; then
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/ascend950/use-cann91.sh"
fi
export ASCENDC_TRACK=ascend950
export ASCENDC_CASE_SUPPORTS_NPU=1
# --- end ASCEND950_STABLE_OPS_ADAPT ---
export KEM_ENCAPS_VERIFY="${KEM_ENCAPS_VERIFY:-1}"
CUSTOM_SPEC="${CURRENT_DIR}/stable-fips203-mlkem-kem-encaps-cube-ntt-k3-实现方案-customspec.pdf"

BUILD_TYPE="Debug"
INSTALL_PREFIX="${CURRENT_DIR}/out"
SOC_VERSION="Ascend950PR_9599"
RUN_MODE="cpu"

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

# 2026-09-13：用户授权上机测卡死/profiling → 打开 NPU（CANNLab 单卡 ASCEND_DEVICE_ID=0）
# shellcheck source=/dev/null

# Reject accidental 910 SoC after CLI parse (override with ALLOW_910_SOC=1)
if [[ "${ALLOW_910_SOC:-0}" != "1" && "${SOC_VERSION:-}" == Ascend910* ]]; then
  echo "[ERROR] SOC_VERSION=${SOC_VERSION} looks like 910; this probe defaults to Ascend950PR_9599." >&2
  echo "        Pass -v Ascend950PR_9599 or set ALLOW_910_SOC=1 only for local experiments." >&2
  exit 2
fi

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
echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} CANN=${_ASCEND_INSTALL_PATH} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID:-n/a}"

if [ "${RUN_MODE}" = "sim" ]; then
    export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib:$LD_LIBRARY_PATH
elif [ "${RUN_MODE}" = "cpu" ]; then
    export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib:${_ASCEND_INSTALL_PATH}/tools/tikicpulib/lib/${SOC_VERSION}:${_ASCEND_INSTALL_PATH}/tools/simulator/${SOC_VERSION}/lib:$LD_LIBRARY_PATH
elif [ "${RUN_MODE}" = "npu" ]; then
    export LD_LIBRARY_PATH=${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH
fi

set -e
# SKIP_BUILD=1：复用已有二进制（编一次连跑 N 次）
# RUN_ROUNDS=N：同二进制连跑 N 轮（每轮可 GEN_DATA_EACH_ROUND=1 重刷输入）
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
        -DASCEND_CANN_PACKAGE_PATH=${_ASCEND_INSTALL_PATH} \
        -DC_E768_PROBE_CUT="${C_E768_PROBE_CUT:-0}" \
        -DC_E768_H_SAMPLE_NTT_BATCH="${C_E768_H_SAMPLE_NTT_BATCH:-0}" \
        -DC_E768_H_DUAL_AIV_SAMPLE_NTT="${C_E768_H_DUAL_AIV_SAMPLE_NTT:-0}"
    cmake --build build -j"${CMAKE_BUILD_JOBS:-2}"
    cmake --install build
    rm -f "${BIN_NAME}"
    cp "./out/bin/${BIN_NAME}" ./
fi

export NTT_N="${NTT_N:-256}"
export NTT_BENCH="${NTT_BENCH:-3}"
export NTT_Q="${NTT_Q:-3329}"
export NTT_REF="${NTT_REF:-kyber}"
export SEED_D="${SEED_D:-20260619}"
export PREP_NONCE0="${PREP_NONCE0:-0}"
export FIPS203_PRF_BACKEND=shake256

export LD_LIBRARY_PATH=$(pwd)/out/lib:$(pwd)/out/lib64:${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH

if [ "${RUN_MODE}" = "sim" ]; then
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-1800}"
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
    echo "[round] ${_r}/${RUN_ROUNDS} SKIP_BUILD=${SKIP_BUILD}"
    if [ "${_r}" -eq 1 ] || [ "${GEN_DATA_EACH_ROUND}" = "1" ]; then
        rm -rf input output
        mkdir -p input output
        python3 "${CURRENT_DIR}/scripts/gen_data.py"
    else
        # 保留 gen_data 写入的 golden_* / cross_backend（禁整目录抹掉导致第2轮 verify missing）
        mkdir -p output
        find output -mindepth 1 -maxdepth 1 ! -name 'golden_*' ! -name 'cross_backend.txt' -exec rm -rf {} +
    fi
    bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" "./${BIN_NAME}"
    _rc=$?
    if [ "${RUN_MODE}" = "sim" ]; then
        camodel_sim_collect_stray "${CURRENT_DIR}"
    fi
    if [ "${_rc}" -ne 0 ]; then
        echo "[FAIL] kernel exit=${_rc} (${RUN_MODE}) round=${_r}/${RUN_ROUNDS} — Encaps hang or error" >&2
        exit "${_rc}"
    fi
    if [ "${KEM_ENCAPS_VERIFY}" = "0" ]; then
        echo "[INFO] KEM_ENCAPS_VERIFY=0 skip local verify (roundtrip 外层对拍)"
        _vr=0
    else
    set +e
    python3 "${CURRENT_DIR}/scripts/verify_result.py"
    _vr=$?
    set -e
    fi
    if [ "${_vr}" -ne 0 ]; then
        echo "[FAIL] EP07 c/K vs liboqs Encaps 对拍未过（${RUN_MODE}）round=${_r}/${RUN_ROUNDS}" >&2
        exit "${_vr}"
    fi
    _pass=$((_pass + 1))
    echo "[round] ${_r}/${RUN_ROUNDS} PASS"
done

echo "[SUCCESS] EP07-encaps-1launch (${RUN_MODE}) rounds=${_pass}/${RUN_ROUNDS} exit=0 + c/K≡liboqs max=0 + host_launch=1"
exit 0
