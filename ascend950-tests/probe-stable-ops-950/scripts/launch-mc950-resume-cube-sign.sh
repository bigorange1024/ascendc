#!/usr/bin/env bash
# Resume mc950 OUT dir: retry FAIL rows only (expected: cube-65/87 sign N=28).
set -euo pipefail
PROBE_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${OUT:-${PROBE_ROOT}/runs/perf-lean-mc950-20261106T110717Z}"
LOG_DIR="${LOG_DIR:-/workspace/user_data/mc950-logs}"
mkdir -p "${LOG_DIR}"
LOG="${LOG_DIR}/mc950-resume-cube-sign.log"
PIDF="${LOG_DIR}/mc950-resume.pid"

if [[ -f "${PIDF}" ]]; then
  old="$(cat "${PIDF}" || true)"
  if [[ -n "${old}" ]] && kill -0 "${old}" 2>/dev/null; then
    echo "STALE_RESUME pid=${old}"; exit 9
  fi
fi

nohup bash -c "
set +u
source /usr/local/Ascend/cann/set_env.sh
set -euo pipefail
export ASCEND_DEVICE_ID=0 ASCENDC_TRACK=ascend950 ASCENDC_CASE_SUPPORTS_NPU=1
export PATH=\"/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:\${ASCEND_HOME_PATH:-}/tools/profiler/bin:\${PATH}\"
cd '${PROBE_ROOT}'
OUT='${OUT}' RESUME=1 SKIP_BUILD=0 BUDGET_CASE=3600 BUDGET_PROF=1200 \
  bash scripts/run-perf-lean-950pr.sh mc950
echo RESUME_DONE rc=\$?
" >"${LOG}" 2>&1 &
echo $! >"${PIDF}"
echo LAUNCHED_RESUME
echo "pid=$(cat "${PIDF}")"
echo "log=${LOG}"
echo "out=${OUT}"
sleep 4
head -30 "${LOG}" || true
ps -p "$(cat "${PIDF}")" -o pid,etime,cmd
