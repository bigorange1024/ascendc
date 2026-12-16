#!/usr/bin/env bash
# N=65536 RegTensor 负循环 NTT / INTT，只在 950PR 真机上对拍。
#
# Usage（默认）：
#   bash run.sh
#   FHE_PRIMES="134348801 135135233" bash run.sh
#
# 调试（非默认）：
#   SKIP_BUILD=1 bash run.sh
#
# FHE_PRIMES 按顺序跑，缺省仍是 134348801。一个素数失败就停，不跑后面的素数。
# 每个素数单独生成 input/<q>、golden/<q>、output/<q>，输出不互相覆盖。
# 防挂死预算按每个素数的四次 launch 计。超时是挂死，不是性能门禁。
# 本机 HiDevLab 的 npu-smi 只露出逻辑设备 0，显式指定，不按 8 卡地图改写。
set -euo pipefail
CURRENT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"
cd "${CURRENT_DIR}"

# shellcheck source=/dev/null
source "${REPO_ROOT}/scripts/ascend950/use-cann91.sh"
export ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-180}"
export LD_LIBRARY_PATH="${ASCEND_HOME_PATH}/lib64:${LD_LIBRARY_PATH:-}"

if [[ -z "${FHE_PRIMES:-}" ]]; then
  FHE_PRIMES="134348801"
fi

echo "SOC=Ascend950PR_9599 CANN=${ASCEND_HOME_PATH} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID} FHE_PRIMES=${FHE_PRIMES}"

if [[ "${SKIP_BUILD:-0}" != "1" ]]; then
  rm -rf build out
  cmake -B build \
    -DRUN_MODE=npu \
    -DSOC_VERSION=Ascend950PR_9599 \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="${CURRENT_DIR}/out" \
    -DASCEND_CANN_PACKAGE_PATH="${ASCEND_CANN_PACKAGE_PATH}"
  cmake --build build -j"${CMAKE_BUILD_JOBS:-2}"
  cmake --install build
fi

export LD_LIBRARY_PATH="${CURRENT_DIR}/out/lib:${CURRENT_DIR}/out/lib64:${LD_LIBRARY_PATH}"
BIN="${CURRENT_DIR}/out/bin/fhe_ntt_host"
if [[ ! -x "${BIN}" ]]; then
  echo "找不到 ${BIN}" >&2
  exit 1
fi

# 按空白拆开。顺序就是任务书给出的顺序。
# shellcheck disable=SC2206
PRIMES=(${FHE_PRIMES})
round_wall="0"
for q in "${PRIMES[@]}"; do
  echo "==== q=${q} ===="
  export FHE_Q="${q}"
  python3 "${CURRENT_DIR}/scripts/gen_fhe_ntt_io.py"
  mkdir -p "${CURRENT_DIR}/output/${q}" "${CURRENT_DIR}/logs"
  prime_log="${CURRENT_DIR}/logs/q${q}-kernel.log"
  set +e
  bash "${REPO_ROOT}/scripts/kernel-run-timeout.sh" "${BIN}" | tee "${prime_log}"
  prime_rc=${PIPESTATUS[0]}
  set -e
  if [[ "${prime_rc}" -ne 0 ]]; then
    echo "q=${q} kernel rc=${prime_rc}" >&2
    exit "${prime_rc}"
  fi
  prime_wall="$(awk '/^\[wall_sec\] /{ print $2; exit }' "${prime_log}")"
  if [[ -z "${prime_wall}" ]]; then
    echo "q=${q} 没有 wall_sec" >&2
    exit 1
  fi
  round_wall="$(awk -v a="${round_wall}" -v b="${prime_wall}" 'BEGIN { printf "%.3f", a + b }')"
  echo "[prime_wall_sec] q=${q} wall_sec=${prime_wall}"
  python3 "${CURRENT_DIR}/scripts/verify_fhe_ntt.py"
done

echo "[round_wall_sec] ${round_wall}"
echo "[SUCCESS] fhe negacyclic ntt/intt 端点与 Host 相同"
