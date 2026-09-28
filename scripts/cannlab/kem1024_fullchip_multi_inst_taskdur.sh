#!/usr/bin/env bash
# 兼容入口 → kem_param_fullchip_multi_inst_taskdur.sh PARAM=1024
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
export PARAM=1024
exec bash "${ROOT}/scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh" "$@"
