#!/usr/bin/env bash
# 激活旁路 CANN 9.1.0（Ascend91），供 ascend950-tests 专用。
# 不改动默认 ~/Ascend/cann → 9.0（910 主线）。
# Usage: source scripts/ascend950/use-cann91.sh
SET_ENV="${ASCEND91_SET_ENV:-${HOME}/Ascend91/cann/set_env.sh}"
if [[ ! -f "${SET_ENV}" ]]; then
  for c in "${HOME}/Ascend91/cann-9.1.0/set_env.sh" \
           "${HOME}/Ascend91/ascend-toolkit/set_env.sh" \
           "/usr/local/Ascend/cann/set_env.sh" \
           "/usr/local/Ascend/cann-9.1.0/set_env.sh" \
           "/usr/local/Ascend/ascend-toolkit/latest/set_env.sh"; do
    [[ -f "$c" ]] && SET_ENV="$c" && break
  done
fi
if [[ ! -f "${SET_ENV}" ]]; then
  echo "[ascend950] CANN 9.1 sidecar missing. Install: bash scripts/install-cann-9.1-sidecar.sh" >&2
  return 1 2>/dev/null || exit 1
fi
# shellcheck disable=SC1090
source "${SET_ENV}"
export CANN_HOME="${ASCEND_HOME_PATH:-$(dirname "$(readlink -f "${SET_ENV}")")}"
export ASCEND_CANN_PACKAGE_PATH="${CANN_HOME}"
# 显式标记：本 shell 进入 950 轨，避免与 910 脚本混用
export ASCENDC_TRACK=ascend950
echo "[ascend950/use-cann91] ASCEND_HOME_PATH=${ASCEND_HOME_PATH} CANN_HOME=${CANN_HOME} ASCENDC_TRACK=${ASCENDC_TRACK}"
