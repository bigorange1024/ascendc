#!/usr/bin/env bash
# [ASCEND950_STABLE_OPS_ADAPT] Ascend950 probe copy — defaults: SOC=Ascend950PR_9599, CANN 9.1 via use-cann91.
# 禁止用 Ascend910* 的 npu/sim 冒充本树验收。FAIL_FAST 由上层矩阵脚本保证。
# stable-fips204-mldsa-sign-cube-ntt-44 · Sign_internal · MIX fuse · 禁 aiv-ntt
# customspec: ./*-实现方案-customspec.md
#
# Usage（默认 = 全量生产路径）:
#   bash run.sh -r npu -v Ascend950PR_9599   # 950PR; cpu/sim not acceptance
#   bash run.sh -r sim -v Ascend910B4
#
# 调试（非默认）:
#   KERNEL_COMPUTE_BUDGET_SEC=… bash run.sh -r sim …
#   SIG_FUSE_DIAG=1|2|3|4 bash run.sh -r sim …   # SIM 挂死二分；非 0 跳过 ACVP verify
set -euo pipefail
# MULTI_INST：默认 1（blockDim=16 BAT）；N>1 → blockDim=N 串行 BAT（满核≤28（950PR AIC））
: "${MULTI_INST:=1}"
export MULTI_INST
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
# --- end ASCEND950_STABLE_OPS_ADAPT ---

BUILD_TYPE="Debug"
INSTALL_PREFIX="${CURRENT_DIR}/out"
SOC_VERSION="Ascend950PR_9599"
RUN_MODE="cpu"
SIG_FUSE_DIAG="${SIG_FUSE_DIAG:-0}"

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

# Reject accidental 910 SoC after CLI parse (override with ALLOW_910_SOC=1)
if [[ "${ALLOW_910_SOC:-0}" != "1" && "${SOC_VERSION}" == Ascend910* ]]; then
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
echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} CANN=${_ASCEND_INSTALL_PATH}"

cd "${CURRENT_DIR}"
rm -rf build out
mkdir -p build
CMAKE_EXTRA=()
if [ "${RUN_MODE}" = "cpu" ]; then
  CMAKE_EXTRA+=(-DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++)
fi
echo "[info] SIG_FUSE_DIAG=${SIG_FUSE_DIAG}"
cmake -B build -DRUN_MODE=${RUN_MODE} -DSOC_VERSION=${SOC_VERSION} \
  -DCMAKE_BUILD_TYPE=${BUILD_TYPE} -DCMAKE_INSTALL_PREFIX=${INSTALL_PREFIX} \
  -DASCEND_CANN_PACKAGE_PATH=${_ASCEND_INSTALL_PATH} \
  -DSIG_FUSE_DIAG=${SIG_FUSE_DIAG} \
  "${CMAKE_EXTRA[@]}"
cmake --build build -j"${CMAKE_BUILD_JOBS:-2}"
cmake --install build
rm -f ascendc_kernels_bbit
cp ./out/bin/ascendc_kernels_bbit ./
rm -rf input output
mkdir -p input output
python3 "${CURRENT_DIR}/scripts/gen_data.py"
python3 "${CURRENT_DIR}/scripts/gen_cube_luts.py"
export LD_LIBRARY_PATH=$(pwd)/out/lib:$(pwd)/out/lib64:${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH
if [ "${RUN_MODE}" = "sim" ]; then
  # Sign 拒采环：ACVP tc106 实测 kappa=3 → 1+3×6=19 次 Cube 墙；
  # SIM 约数百秒/墙（keygen-44 2 墙~355s）→ 默认 14400；可用 env 覆盖。
  # 调试（非默认）：KERNEL_COMPUTE_BUDGET_SEC=3600 bash run.sh -r sim …
  # diag 1/2 无 Cube → 默认 600；diag 3/4 含 ≤1 墙 → 默认 1200
  if [ "${SIG_FUSE_DIAG}" = "1" ] || [ "${SIG_FUSE_DIAG}" = "2" ]; then
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-600}"
  elif [ "${SIG_FUSE_DIAG}" = "3" ] || [ "${SIG_FUSE_DIAG}" = "4" ]; then
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-1200}"
  else
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-14400}"
  fi
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/sim_env.sh"
  sim_env_export "${CURRENT_DIR}" "${REPO_ROOT}"
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/camodel_sim_log.sh" "${CURRENT_DIR}"
else
  # Sign 多段 Cube + 拒采；CPU 孪生也给足
  export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-3600}"
fi
bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" ./ascendc_kernels_bbit
if [ "${RUN_MODE}" = "sim" ]; then
  camodel_sim_collect_stray "${CURRENT_DIR}"
fi
if [ "${SIG_FUSE_DIAG}" != "0" ]; then
  # diag：只验 kernel 退出 + marker（勿 ACVP）
  python3 - <<'PY'
from pathlib import Path
p = Path("output/sig.bin")
b = p.read_bytes() if p.is_file() else b""
ok = len(b) >= 4 and b[0] == 0x44 and b[1] == 0x47 and b[3] == 0x44
print(f"[diag] sigBytes={len(b)} marker={b[:4].hex() if len(b)>=4 else 'missing'} ok={ok}")
raise SystemExit(0 if ok else 2)
PY
  echo "[SUCCESS] stable-fips204-mldsa-sign-cube-ntt-44 (${RUN_MODE}) SIG_FUSE_DIAG=${SIG_FUSE_DIAG}"
else
  python3 "${CURRENT_DIR}/scripts/verify_result.py"
  echo "[SUCCESS] stable-fips204-mldsa-sign-cube-ntt-44 (${RUN_MODE})"
fi
