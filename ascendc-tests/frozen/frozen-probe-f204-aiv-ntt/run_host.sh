#!/usr/bin/env bash
# C-DSA-NTT：Host 改造探针（F203 aiv-ntt 思路 → F204 Dilithium CT）
# 权威 zetas：thirdparty/ntt_onnx include/mldsa/stable/mldsa_ntt_tables.h
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"

NTT_ONNX_INC="${REPO}/thirdparty/ntt_onnx/include"
if [[ ! -f "${NTT_ONNX_INC}/mldsa/stable/mldsa_ntt_tables.h" ]]; then
  echo "[ERROR] missing ntt_onnx mldsa tables; clone thirdparty/ntt_onnx first" >&2
  exit 2
fi

echo "== compile test_ntt_host =="
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"${REPO}/library/shared" \
  -I"${NTT_ONNX_INC}" \
  -o "${ROOT}/test_ntt_host" \
  "${ROOT}/test_ntt_host.cpp"

echo "== run test_ntt_host =="
"${ROOT}/test_ntt_host"

echo "probe-f204-aiv-ntt: HOST PASS"
echo "AscendC AIV kernel: single_aiv_mldsa_ntt.cpp（需 CANN 时再 -r cpu/sim；与原作者 aiv-ntt 待对比）"
