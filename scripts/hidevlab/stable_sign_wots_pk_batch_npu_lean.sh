#!/usr/bin/env bash
# stable shake-128f Sign · SLH_WOTS_PK_BATCH A/B NPU lean（补测默认是否应 ON）
# 复用 incubating 同口径脚本逻辑；CASE 钉 stable 树
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
CASE_DIR="${CASE_DIR:-${ROOT}/examples/stable/slh-dsa/shake/slh-dsa-shake-128f/aiv/stable-fips205-slhdsa-sign-aiv-128f}"
OUT="${OUT:-/mnt/workspace/user_data/stable_sign_wots_pk_batch_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC_VERSION="${SOC_VERSION:-Ascend910B3}"
SIGN_BASE_US="${SIGN_BASE_US:-407214}"
PAIRS="${PAIRS:-0:1:1 1:1:1}"
export ROOT OUT SOC_VERSION SIGN_BASE_US CASE_DIR PAIRS
exec bash "${ROOT}/scripts/hidevlab/sign_wots_pk_batch_npu_lean.sh"
