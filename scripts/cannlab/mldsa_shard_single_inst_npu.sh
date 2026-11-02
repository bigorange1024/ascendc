#!/usr/bin/env bash
# CANNLab 包装：ML-DSA 多核单用例分片 NPU（实现见 hidevlab 同名脚本）
#
#   bash scripts/cannlab/mldsa_shard_single_inst_npu.sh
#   bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard
#
# 默认真机路径；可用 PS_LIST OPS NS_SHARD SKIP_LEAN SHARD_TREE 裁剪。
# SHARD_TREE=stable（默认）→ stable aiv-ntt-shard；=incubating → 旧 incubating 树。
set -uo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export ROOT="${ROOT:-/mnt/workspace/ascendc}"
export OUT="${OUT:-/mnt/workspace/mldsa_shard_si_$(date -u +%Y%m%dT%H%M%SZ)}"
export SOC_VERSION="${SOC_VERSION:-Ascend910B3}"
export ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
export SHARD_TREE="${SHARD_TREE:-stable}"
export CANNLAB=1
# 优先跑 KeyGen（SIM 收益最大），再 Sign/Verify
export PRIORITY="${PRIORITY:-keygen-first}"
export PS_LIST="${PS_LIST:-44 65 87}"
export OPS="${OPS:-keygen sign verify}"
export NS_SHARD="${NS_SHARD:-16}"
export RUN_BASELINE="${RUN_BASELINE:-1}"
chmod +x "${SCRIPT_DIR}/../hidevlab/mldsa_shard_single_inst_npu.sh"
exec bash "${SCRIPT_DIR}/../hidevlab/mldsa_shard_single_inst_npu.sh"
