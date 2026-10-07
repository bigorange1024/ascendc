#!/usr/bin/env bash
# Cursor 侧：同步当前工作树到 CANNLab，后台跑 stable Ops12 NPU×10 + lean，结果拉回。
# 前置：CANNLab 已开机并跑过 agent_bootstrap.sh；本机 Tailscale/SOCKS 可用。
#
# 用法：
#   bash scripts/cannlab/run_stable_ops12_npu10_from_agent.sh
#   ONLY=kg-cube,enc-cube RUN_ROUNDS=3 bash scripts/cannlab/run_stable_ops12_npu10_from_agent.sh
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
# shellcheck disable=SC1091
source "${REPO_ROOT}/scripts/cannlab/lib_ssh.sh"

cannlab_pick_host || true
if ! cannlab_ssh_try 'test -d /mnt/workspace/ascendc && echo REMOTE_OK'; then
  echo "[run-stable-npu10] VERDICT=DISCONNECTED — 请启动 CANNLab 并在 WebIDE 执行：" >&2
  echo "  TS_AUTHKEY=... bash /mnt/workspace/ascendc/scripts/cannlab/agent_bootstrap.sh" >&2
  exit 2
fi

ROUNDS="${RUN_ROUNDS:-10}"
ONLY="${ONLY:-}"
REMOTE_ROOT="/mnt/workspace/ascendc"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
REMOTE_OUT="/mnt/workspace/stable_ops12_npu10_${STAMP}"
LOCAL_ART="${REPO_ROOT}/qa/artifacts/stable-ops12-npu10-${STAMP}"
mkdir -p "${LOCAL_ART}"

echo "[run-stable-npu10] host=${SSH_HOST} rounds=${ROUNDS} only=${ONLY:-ALL}"
echo "[run-stable-npu10] rsync workspace → ${REMOTE_ROOT} (exclude build/sim_log/.git objects bulk)"

# rsync via ssh ProxyCommand（必须整串传给 -e；数组展开会拆掉 ProxyCommand 引号 → nc 用法错误）
export RSYNC_RSH="ssh -o ProxyCommand=\"nc -X 5 -x ${SOCKS} %h %p\" -o StrictHostKeyChecking=accept-new -o ConnectTimeout=${CANNLAB_SSH_CONNECT_TIMEOUT:-20} -o ServerAliveInterval=15 -i ${SSH_KEY} -p ${SSH_PORT}"

rsync -az --delete \
  --exclude '.git/' \
  --exclude '**/build/' \
  --exclude '**/sim_log/' \
  --exclude '**/out/' \
  --exclude '**/__pycache__/' \
  --exclude 'qa/artifacts/' \
  --exclude 'thirdparty/liboqs/' \
  --exclude 'scripts/liboqs_kem_ref' \
  --exclude 'scripts/liboqs_kem_ref.o' \
  --exclude 'scripts/liboqs_pke_ref' \
  --exclude 'scripts/liboqs_pke_ref_mlkem1024' \
  --exclude 'scripts/liboqs_pke_ref_mlkem1024.x86_bak' \
  -e "$RSYNC_RSH" \
  "${REPO_ROOT}/" "developer@${SSH_HOST}:${REMOTE_ROOT}/"

echo "[run-stable-npu10] ensure host-arch liboqs refs on remote"
cannlab_ssh_try "cd ${REMOTE_ROOT} && bash scripts/ensure_host_arch_liboqs_refs.sh"

echo "[run-stable-npu10] launch remote nohup driver OUT=${REMOTE_OUT}"
cannlab_ssh_try bash -s <<REMOTE
set -euo pipefail
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:\${LD_LIBRARY_PATH:-}
set +u
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null || true
set -u
cd ${REMOTE_ROOT}
chmod +x scripts/cannlab/stable_ops12_npu10_taskdur.sh
mkdir -p ${REMOTE_OUT}
export ROOT=${REMOTE_ROOT} OUT=${REMOTE_OUT} RUN_ROUNDS=${ROUNDS} ASCEND_DEVICE_ID=0
export ONLY='${ONLY}'
nohup env ROOT=${REMOTE_ROOT} OUT=${REMOTE_OUT} RUN_ROUNDS=${ROUNDS} ONLY='${ONLY}' \
  bash scripts/cannlab/stable_ops12_npu10_taskdur.sh \
  >${REMOTE_OUT}/nohup.out 2>&1 &
echo \$! >${REMOTE_OUT}/pid.txt
echo ${REMOTE_OUT} >/mnt/workspace/stable_ops12_npu10_latest.path
echo STARTED pid=\$(cat ${REMOTE_OUT}/pid.txt) out=${REMOTE_OUT}
REMOTE

echo "[run-stable-npu10] poll live.txt …"
REMOTE_OUT_ACTUAL="$(cannlab_ssh_try 'cat /mnt/workspace/stable_ops12_npu10_latest.path' | tr -d '\r')"
echo "[run-stable-npu10] remote_out=${REMOTE_OUT_ACTUAL}"

# poll until DONE or hang stop; max ~3h wall
deadline=$(( $(date +%s) + 10800 ))
while true; do
  now=$(date +%s)
  if (( now > deadline )); then
    echo "[run-stable-npu10] TIMEOUT wall 3h" >&2
    break
  fi
  live="$(cannlab_ssh_try "tail -5 '${REMOTE_OUT_ACTUAL}/live.txt' 2>/dev/null || echo WAIT" || echo DISCONNECTED)"
  echo "[poll $(date -u +%H:%M:%SZ)] ${live}" | tee -a "${LOCAL_ART}/poll.log"
  if echo "${live}" | grep -q '^DONE '; then
    break
  fi
  if echo "${live}" | grep -q '\[STOP\] hang'; then
    echo "[run-stable-npu10] remote reported hang stop"
    # wait a few more seconds for SUMMARY flush
    sleep 15
    break
  fi
  if echo "${live}" | grep -q DISCONNECTED; then
    echo "[run-stable-npu10] lost SSH during poll" >&2
    exit 3
  fi
  sleep 45
done

echo "[run-stable-npu10] rsync results ← ${REMOTE_OUT_ACTUAL}"
rsync -az -e "$RSYNC_RSH" \
  "developer@${SSH_HOST}:${REMOTE_OUT_ACTUAL}/" "${LOCAL_ART}/"

# also copy into /opt/cursor/artifacts for walkthrough
mkdir -p /opt/cursor/artifacts/stable-ops12-npu10
cp -a "${LOCAL_ART}/SUMMARY.md" "${LOCAL_ART}/results.tsv" "${LOCAL_ART}/live.txt" \
  /opt/cursor/artifacts/stable-ops12-npu10/ 2>/dev/null || true
cp -a "${LOCAL_ART}/lean" /opt/cursor/artifacts/stable-ops12-npu10/ 2>/dev/null || true

echo "[run-stable-npu10] LOCAL_ART=${LOCAL_ART}"
echo "[run-stable-npu10] SUMMARY:"
tail -80 "${LOCAL_ART}/SUMMARY.md" 2>/dev/null || true
