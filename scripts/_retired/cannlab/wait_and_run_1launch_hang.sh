#!/usr/bin/env bash
# 等 NPU 上线 → 同步 EN16/EP07 → 提交 build-once hang×N（重点卡死）
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
# shellcheck source=lib_ssh.sh
source "${SCRIPT_DIR}/lib_ssh.sh"

ART="${ART:-/opt/cursor/artifacts}"
ROUNDS="${ROUNDS:-30}"
TIMEOUT_SEC="${TIMEOUT_SEC:-120}"
POLL_SEC="${POLL_SEC:-20}"
MAX_WAIT_SEC="${MAX_WAIT_SEC:-7200}"
JOB_NAME="${JOB_NAME:-kem1launch_hang}"
mkdir -p "${ART}"
LOG="${ART}/wait_1launch_hang.log"
: >"${LOG}"
note() { echo "[$(date -Iseconds)] $*" | tee -a "${LOG}"; }

ENC_LOCAL="${ROOT}/graph-tests/enc_cann_ntt/EN16-encrypt-1launch"
EPC_LOCAL="${ROOT}/graph-tests/enc_cann_ntt/EP07-encaps-1launch"
PAYLOAD_SRC="${SCRIPT_DIR}/kem_combo_build_once_payload.sh"

for p in "${ENC_LOCAL}" "${EPC_LOCAL}" "${PAYLOAD_SRC}"; do
  [ -e "$p" ] || { note "FATAL missing $p"; exit 2; }
done

note "waiting for online cannlab-npu* (poll=${POLL_SEC}s max=${MAX_WAIT_SEC}s) rounds=${ROUNDS} mode=build_once_run_n variant=1launch"
t0=$(date +%s)
while true; do
  now=$(date +%s)
  if [ $((now - t0)) -ge "${MAX_WAIT_SEC}" ]; then
    note "FATAL timeout waiting for NPU"
    exit 3
  fi
  unset SSH_HOST || true
  SSH_HOST_FORCE=""
  out="$(bash "${SCRIPT_DIR}/which_npu.sh" 2>&1 || true)"
  if ! echo "${out}" | grep -q 'WARN: no online'; then
    eval "$(bash "${SCRIPT_DIR}/which_npu.sh" --export)"
    note "NPU online: SSH_HOST=${SSH_HOST} IP=${SSH_HOST_IP:-unknown}"
    break
  fi
  note "still offline: $(echo "${out}" | tr '\n' ' ')"
  sleep "${POLL_SEC}"
done

cannlab_pick_host
note "ssh probe..."
if ! cannlab_ssh_try 'echo OK; hostname; date -Iseconds; test -d /mnt/workspace && echo WS_OK'; then
  note "FATAL ssh probe failed (SOCKS/Tailscale)"
  exit 4
fi

REMOTE_PARENT=/mnt/workspace/ascendc/graph-tests/enc_cann_ntt
note "sync EN16+EP07 → ${REMOTE_PARENT}"
cannlab_ssh_try "mkdir -p '${REMOTE_PARENT}' /mnt/workspace/ascendc/scripts/cannlab"

TAR_DIR="$(mktemp -d)"
TAR_LOCAL="${TAR_DIR}/1launch_sync.tgz"
(
  cd "${ROOT}"
  # 不带本地 build/out/sim 垃圾，减小传输；远端会重新 cmake
  tar -czf "${TAR_LOCAL}" \
    --exclude='EN16-encrypt-1launch/build' \
    --exclude='EN16-encrypt-1launch/out' \
    --exclude='EN16-encrypt-1launch/sim_log' \
    --exclude='EN16-encrypt-1launch/ascendc_kernels_bbit' \
    --exclude='EN16-encrypt-1launch/input' \
    --exclude='EN16-encrypt-1launch/output' \
    --exclude='EP07-encaps-1launch/build' \
    --exclude='EP07-encaps-1launch/out' \
    --exclude='EP07-encaps-1launch/sim_log' \
    --exclude='EP07-encaps-1launch/ascendc_kernels_bbit' \
    --exclude='EP07-encaps-1launch/input' \
    --exclude='EP07-encaps-1launch/output' \
    graph-tests/enc_cann_ntt/EN16-encrypt-1launch \
    graph-tests/enc_cann_ntt/EP07-encaps-1launch
)
scp_opts=()
cannlab_scp_opts scp_opts
scp "${scp_opts[@]}" "${TAR_LOCAL}" "developer@${SSH_HOST}:/tmp/1launch_sync.tgz"
cannlab_ssh_try "set -e; cd /mnt/workspace/ascendc; tar -xzf /tmp/1launch_sync.tgz; rm -f /tmp/1launch_sync.tgz; ls -d graph-tests/enc_cann_ntt/EN16-encrypt-1launch graph-tests/enc_cann_ntt/EP07-encaps-1launch; test -f graph-tests/enc_cann_ntt/EN16-encrypt-1launch/run.sh; test -f graph-tests/enc_cann_ntt/EP07-encaps-1launch/run.sh"
rm -rf "${TAR_DIR}"
note "sync OK"

# 把 env 烘焙进提交 payload（remote_job 会把它放到 JOB_DIR/payload.sh）
PAYLOAD_LOCAL="$(mktemp)"
{
  echo '#!/usr/bin/env bash'
  echo "export KEM_COMBO_VARIANT=1launch"
  echo "export ROUNDS=${ROUNDS}"
  echo "export TIMEOUT_SEC=${TIMEOUT_SEC}"
  echo "export ASCEND_DEVICE_ID=0"
  echo "export CANNLAB=1"
  echo "export NPU_SINGLE_CARD=1"
  # payload 用 BASH_SOURCE 定 JOB_DIR；作为 remote_job 的 payload.sh 时 JOB_DIR=jobs/... 正确
  cat "${PAYLOAD_SRC}" | sed '1{/^#!/d;}'
} >"${PAYLOAD_LOCAL}"
chmod +x "${PAYLOAD_LOCAL}"

note "submit remote_job name=${JOB_NAME} ROUNDS=${ROUNDS}"
bash "${SCRIPT_DIR}/remote_job.sh" submit --name "${JOB_NAME}" -- "${PAYLOAD_LOCAL}"
rm -f "${PAYLOAD_LOCAL}"

STATE_FILE="${STATE_FILE:-/tmp/cannlab_remote_job.txt}"
job_dir="$(head -1 "${STATE_FILE}")"
note "job_dir=${job_dir}; polling+fetch → ${ART}"

while true; do
  bash "${SCRIPT_DIR}/remote_job.sh" status 2>&1 | tee -a "${LOG}" || true
  bash "${SCRIPT_DIR}/remote_job.sh" fetch 2>&1 | tee -a "${LOG}" || true
  base="$(basename "${job_dir}")"
  latest="${ART}/${base}"
  if [ -d "${latest}" ]; then
    cp -f "${latest}/STATUS" "${ART}/1launch_hang_STATUS.txt" 2>/dev/null || true
    if [ -f "${latest}/STREAM/PROGRESS.txt" ]; then
      cp -f "${latest}/STREAM/PROGRESS.txt" "${ART}/1launch_hang_PROGRESS.txt"
      note "PROGRESS tail:"
      tail -15 "${ART}/1launch_hang_PROGRESS.txt" | tee -a "${LOG}" || true
    fi
    st="$(tr -d '\r' <"${latest}/STATUS" 2>/dev/null | head -1 || echo UNKNOWN)"
    if [ "${st}" = "DONE" ] || [ "${st}" = "FAIL" ]; then
      note "job finished STATUS=${st}"
      mkdir -p "${ART}/1launch_hang_final"
      cp -a "${latest}/." "${ART}/1launch_hang_final/" || true
      exit 0
    fi
  fi
  sleep 30
done
