#!/usr/bin/env bash
# sync_then_run_from_agent.sh — 开机一键：探测 → bundle sync → 立刻提交 NPU 作业
#
# 用户钉死（2026-09-25）：
#   - CANNLab **无** GitHub 凭据 → **禁止** git pull / fetch
#   - **禁止**启动后几十分钟反复纠结连接；ssh_try≤2，不通立刻退出
#   - 通了就 sync_repo_via_bundle → 马上交测，别空转 keepalive
#
# 用法（Cursor 侧，CANNLab 已 bootstrap）：
#   bash scripts/cannlab/sync_then_run_from_agent.sh fullchip
#   bash scripts/cannlab/sync_then_run_from_agent.sh dsa-ab
#   bash scripts/cannlab/sync_then_run_from_agent.sh probe-cube   # MULTI_INST=2 冒烟
#   bash scripts/cannlab/sync_then_run_from_agent.sh probe-aiv
#   JOB=fullchip bash scripts/cannlab/sync_then_run_from_agent.sh
#   SKIP_SYNC=1 bash ...   # tip 已同步时跳过 bundle
#   POLL=0 bash ...        # 只 submit，不 poll（默认 POLL=1 短轮询到 DONE/超时）
#
# 成功判据：打印 SUBMITTED=... 与（若 POLL=1）FINAL STATUS=DONE|FAIL
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib_ssh.sh
source "${SCRIPT_DIR}/lib_ssh.sh"

REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
ART="${ART:-/opt/cursor/artifacts}"
mkdir -p "${ART}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
LOG="${ART}/cannlab_sync_then_run_${STAMP}.log"
STATE_FILE="${STATE_FILE:-/tmp/cannlab_sync_then_run.state}"
POLL="${POLL:-1}"
POLL_MAX_SEC="${POLL_MAX_SEC:-7200}"
SKIP_SYNC="${SKIP_SYNC:-0}"
JOB="${1:-${JOB:-fullchip}}"

exec > >(tee -a "${LOG}") 2>&1

echo "[sync-then-run] stamp=${STAMP} job=${JOB} skip_sync=${SKIP_SYNC}"
echo "[sync-then-run] 铁律: 禁 git pull · ssh≤2 · sync→立刻交测 · 禁 keepalive 空转"

# --- 1) 连通：最多 2 次，不通立刻退出（lib_ssh 已钉死） ---
t0=$(date +%s)
cannlab_pick_host || true
if ! cannlab_ssh_try 'touch /mnt/workspace/.agent_heartbeat; test -d /mnt/workspace/ascendc && echo CONNECTED'; then
  echo "[sync-then-run] VERDICT=DISCONNECTED elapsed=$(( $(date +%s) - t0 ))s"
  echo "[sync-then-run] 请用户：控制台开机 → WebIDE 跑 agent_bootstrap.sh → 再说一声"
  echo "[sync-then-run] 禁止在此空等重连。"
  exit 2
fi
echo "[sync-then-run] CONNECTED host=${SSH_HOST} probe_sec=$(( $(date +%s) - t0 ))"

# --- 2) tip 同步：bundle，永不 git pull ---
if [[ "${SKIP_SYNC}" != "1" ]]; then
  echo "[sync-then-run] sync_repo_via_bundle (替代 git pull)"
  bash "${SCRIPT_DIR}/sync_repo_via_bundle.sh"
else
  echo "[sync-then-run] SKIP_SYNC=1 — 跳过 bundle"
fi

# --- 3) 立刻提交远端作业（remote_job：任务内心跳，禁独立 keepalive） ---
REMOTE_ROOT="/mnt/workspace/ascendc"
JOB_NAME="str_${JOB}"
PAYLOAD="$(mktemp)"
case "${JOB}" in
  fullchip)
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc ASCEND_DEVICE_ID=0 CANNLAB=1
export ROUTES="${ROUTES:-aiv cube}"
export NS_AIV="${NS_AIV:-1 2 40}"
export NS_CUBE="${NS_CUBE:-1 2 20}"
chmod +x scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh
bash scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh
echo "FULLCHIP_DONE rc=$?"
PL
    ;;
  dsa-ab|dsa_ab)
    JOB_NAME="str_dsa_ab"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc ASCEND_DEVICE_ID=0 CANNLAB=1
chmod +x scripts/cannlab/dsa87_keygen_ub_gm_ab.sh
bash scripts/cannlab/dsa87_keygen_ub_gm_ab.sh
echo "DSA_AB_DONE rc=$?"
PL
    ;;
  probe-cube|cube-smoke)
    JOB_NAME="str_probe_cube"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
set -uo pipefail
cd /mnt/workspace/ascendc/ascendc-tests/probe-f203-cube-multi-inst-kem-keygen
export ASCEND_DEVICE_ID=0 CANNLAB=1 MULTI_INST="${MULTI_INST:-2}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null || true
set -u
timeout "${BUDGET:-900}" bash run.sh -r npu -v Ascend910B3
echo "PROBE_CUBE_DONE rc=$? MULTI_INST=${MULTI_INST}"
PL
    ;;
  probe-aiv|aiv-smoke)
    JOB_NAME="str_probe_aiv"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
set -uo pipefail
cd /mnt/workspace/ascendc/ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen
export ASCEND_DEVICE_ID=0 CANNLAB=1 MULTI_INST="${MULTI_INST:-2}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null || true
set -u
timeout "${BUDGET:-900}" bash run.sh -r npu -v Ascend910B3
echo "PROBE_AIV_DONE rc=$? MULTI_INST=${MULTI_INST}"
PL
    ;;
  *)
    echo "[sync-then-run] unknown JOB=${JOB} (fullchip|dsa-ab|probe-cube|probe-aiv)" >&2
    rm -f "${PAYLOAD}"
    exit 3
    ;;
esac

echo "[sync-then-run] submit remote_job name=${JOB_NAME}"
STATE_FILE="${STATE_FILE}" bash "${SCRIPT_DIR}/remote_job.sh" submit --name "${JOB_NAME}" -- "${PAYLOAD}"
rm -f "${PAYLOAD}"

JOB_DIR="$(head -1 "${STATE_FILE}" 2>/dev/null || true)"
echo "[sync-then-run] SUBMITTED job_dir=${JOB_DIR} host=${SSH_HOST} log=${LOG}"
echo "[sync-then-run] tip=$(git -C "${REPO_ROOT}" rev-parse --short HEAD)  # 远端已 SYNC_OK 同 tip"

if [[ "${POLL}" != "1" ]]; then
  echo "[sync-then-run] POLL=0 — 用: STATE_FILE=${STATE_FILE} bash scripts/cannlab/remote_job.sh poll"
  exit 0
fi

# --- 4) 短连 poll（remote_job 任务内心跳；本机不启 keepalive） ---
echo "[sync-then-run] poll until DONE (max ${POLL_MAX_SEC}s)"
deadline=$(( $(date +%s) + POLL_MAX_SEC ))
while true; do
  now=$(date +%s)
  if (( now > deadline )); then
    echo "[sync-then-run] POLL_TIMEOUT ${POLL_MAX_SEC}s — 远端可能仍在跑；去 fetch REPORT"
    STATE_FILE="${STATE_FILE}" bash "${SCRIPT_DIR}/remote_job.sh" status || true
    exit 4
  fi
  out="$(STATE_FILE="${STATE_FILE}" bash "${SCRIPT_DIR}/remote_job.sh" status 2>&1 || true)"
  echo "[poll $(date -u +%H:%M:%SZ)] ${out}" | tee -a "${ART}/cannlab_sync_then_run_poll_${STAMP}.log"
  if echo "${out}" | grep -qE 'STATUS=(DONE|FAIL|ERROR)'; then
    STATE_FILE="${STATE_FILE}" bash "${SCRIPT_DIR}/remote_job.sh" fetch || true
    echo "[sync-then-run] FINAL ${out}"
    exit 0
  fi
  if echo "${out}" | grep -q 'VERDICT=DISCONNECTED'; then
    echo "[sync-then-run] lost SSH during poll — 禁止空等；请用户确认实例" >&2
    exit 2
  fi
  sleep 30
done
