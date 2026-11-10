#!/bin/bash
# [ASCEND950_STABLE_OPS_ADAPT] Ascend950 probe copy — defaults: SOC=Ascend950PR_9599, CANN 9.1 via use-cann91.
# 禁止用 Ascend910* 的 npu/sim 冒充本树验收。FAIL_FAST 由上层矩阵脚本保证。
# KK07-kem-keygen-1launch：Alg.16 KEM.KeyGen × liboqs；Host launch=1（kk_fused_1）。
# 设备：G/SampleNTT/CBD + cube-ntt + DotEncode；Host 仅 dz[64]+LUT。本战役默认 cpu+SIM。
#
# Usage（默认）：
#   bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
#   SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
#
# 主门禁：host_launch_count=1 + ek/dk_kem vs liboqs max=0。
# SKIP_BUILD=1 复用已有二进制；RUN_ROUNDS=N 同二进制连跑 N 轮；GEN_DATA_EACH_ROUND=1 每轮重刷输入。
# KERNEL_COMPUTE_BUDGET_SEC：CPU 默认 600；SIM 默认 1800
# 已锁：NTT_N=256 NTT_Q=3329 NTT_REF=kyber NTT_BENCH=4；K=4；SEED_D=20260619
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
export KEM_KG_EXT_SEED="${KEM_KG_EXT_SEED:-0}"
export KEM_KEYGEN_VERIFY="${KEM_KEYGEN_VERIFY:-1}"
CUSTOM_SPEC="${CURRENT_DIR}/stable-fips203-mlkem-kem-keygen-cube-ntt-k4-实现方案-customspec.pdf"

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
        -DC_K1024_H_DUAL_AIV_SAMPLE_NTT="${C_K1024_H_DUAL_AIV_SAMPLE_NTT:-1}"
    # AscendC SIM deep-path .o.d workaround（bisheng 不自动建绝对路径 OBJECT 目录）
    if [ "${RUN_MODE}" = "sim" ]; then
        _nest_pp="${CURRENT_DIR}/build/ascendc_kernels_sim_preprocess-prefix/src/ascendc_kernels_sim_preprocess-build"
        _nest_aiv="${CURRENT_DIR}/build/ascendc_kernels_sim_aiv_device-prefix/src/ascendc_kernels_sim_aiv_device-build"
        _nest_aic="${CURRENT_DIR}/build/ascendc_kernels_sim_aic_device-prefix/src/ascendc_kernels_sim_aic_device-build"
        mkdir -p \
            "${_nest_pp}/CMakeFiles/aic_obj.dir${CURRENT_DIR}" \
            "${_nest_pp}/CMakeFiles/aiv_obj.dir${CURRENT_DIR}" \
            "${_nest_pp}/CMakeFiles/preprocess_obj.dir${CURRENT_DIR}" \
            "${_nest_aiv}/CMakeFiles/device_obj.dir${CURRENT_DIR}/build/auto_gen/ascendc_kernels_sim" \
            "${_nest_aic}/CMakeFiles/device_obj.dir${CURRENT_DIR}/build/auto_gen/ascendc_kernels_sim" \
            2>/dev/null || true
    fi
    cmake --build build -j"${CMAKE_BUILD_JOBS:-2}"
    cmake --install build
    rm -f "${BIN_NAME}"
    cp "./out/bin/${BIN_NAME}" ./
fi

export NTT_N="${NTT_N:-256}"
export NTT_BENCH="${NTT_BENCH:-4}"
export NTT_Q="${NTT_Q:-3329}"
export NTT_REF="${NTT_REF:-kyber}"
export SEED_D="${SEED_D:-20260619}"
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
        _preserve_kem_seed=""
        if [ "${KEM_KG_EXT_SEED}" = "1" ] && [ -f "${CURRENT_DIR}/input/kem_seed.bin" ]; then
            _preserve_kem_seed="$(mktemp)"
            cp -f "${CURRENT_DIR}/input/kem_seed.bin" "${_preserve_kem_seed}"
        fi
        rm -rf input output
        mkdir -p input output
        if [ -n "${_preserve_kem_seed}" ]; then
            cp -f "${_preserve_kem_seed}" "${CURRENT_DIR}/input/kem_seed.bin"
            rm -f "${_preserve_kem_seed}"
        fi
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
        echo "[FAIL] kernel exit=${_rc} (${RUN_MODE}) round=${_r}/${RUN_ROUNDS}" >&2
        exit "${_rc}"
    fi
    if [ "${KEM_KEYGEN_VERIFY}" = "0" ]; then
        echo "[INFO] KEM_KEYGEN_VERIFY=0 skip local verify (roundtrip 外层对拍)"
        _vr=0
    else
    set +e
    python3 "${CURRENT_DIR}/scripts/verify_result.py"
    _vr=$?
    set -e
    fi
    if [ "${_vr}" -ne 0 ]; then
        echo "[FAIL] KK07 ek/dk_kem vs liboqs 对拍未过（${RUN_MODE}）round=${_r}/${RUN_ROUNDS}" >&2
        exit "${_vr}"
    fi
    _pass=$((_pass + 1))
    echo "[round] ${_r}/${RUN_ROUNDS} PASS"
done

echo "[SUCCESS] KK07-kem-keygen-1launch (${RUN_MODE}) rounds=${_pass}/${RUN_ROUNDS} exit=0 + ek/dk_kem≡liboqs max=0 + host_launch=1"
exit 0
