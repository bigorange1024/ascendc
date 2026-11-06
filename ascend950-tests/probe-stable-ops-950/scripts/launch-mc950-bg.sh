#!/usr/bin/env bash
# Launch mc950 lean remasure in background on HiDevLab 950PR.
# Usage (on box): bash scripts/launch-mc950-bg.sh
set -euo pipefail

PROBE_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
OUT="${OUT:-${PROBE_ROOT}/runs/perf-lean-mc950-${STAMP}}"
LOG_DIR="${LOG_DIR:-/workspace/user_data/mc950-logs}"
mkdir -p "${OUT}" "${LOG_DIR}"
LOG="${LOG_DIR}/mc950-${STAMP}.log"
PIDF="${LOG_DIR}/mc950.pid"
META="${LOG_DIR}/mc950.meta"

if [[ -f "${PIDF}" ]]; then
  old="$(cat "${PIDF}" || true)"
  if [[ -n "${old}" ]] && kill -0 "${old}" 2>/dev/null; then
    echo "STALE_RUNNING pid=${old} log=$(grep '^log=' "${META}" 2>/dev/null || true)"
    exit 9
  fi
fi

nohup bash -c "
set +u
source /usr/local/Ascend/cann/set_env.sh
set -euo pipefail
export ASCEND_DEVICE_ID=0 ASCENDC_TRACK=ascend950 ASCENDC_CASE_SUPPORTS_NPU=1
export PATH=\"/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:\${ASCEND_HOME_PATH:-}/tools/profiler/bin:\${PATH}\"
cd '${PROBE_ROOT}'
OUT='${OUT}' bash scripts/run-perf-lean-950pr.sh mc950
echo MC950_DONE rc=\$? stamp=${STAMP}
" >"${LOG}" 2>&1 &
echo $! >"${PIDF}"
{
  echo "stamp=${STAMP}"
  echo "out=${OUT}"
  echo "log=${LOG}"
  echo "pid=$(cat "${PIDF}")"
  echo "started=$(date -Is)"
} >"${META}"

echo LAUNCHED
cat "${META}"
sleep 3
if ! kill -0 "$(cat "${PIDF}")" 2>/dev/null; then
  echo "DEAD_AFTER_START; log tail:"
  tail -40 "${LOG}" || true
  exit 10
fi
head -30 "${LOG}" || true
ps -p "$(cat "${PIDF}")" -o pid,etime,cmd
