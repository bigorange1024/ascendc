#!/usr/bin/env bash
# Cursor → CANNLab：定向同步 stable Ops12 512/768，跑 NPU 正确性×N + lean，拉回。
# 勿整仓 --delete rsync（DERP 易断）。
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
# shellcheck disable=SC1091
source "${REPO_ROOT}/scripts/cannlab/lib_ssh.sh"

cannlab_pick_host || true
if ! cannlab_ssh_try 'test -d /mnt/workspace/ascendc && echo REMOTE_OK'; then
  echo "[run-stable-512-768-npu] VERDICT=DISCONNECTED — 请 bootstrap CANNLab" >&2
  exit 2
fi

ROUNDS="${RUN_ROUNDS:-5}"
ONLY="${ONLY:-}"
REMOTE_ROOT="/mnt/workspace/ascendc"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
REMOTE_OUT="/mnt/workspace/stable_ops12_512_768_npu_${STAMP}"
LOCAL_ART="${REPO_ROOT}/qa/artifacts/stable-ops12-512-768-npu-${STAMP}"
mkdir -p "${LOCAL_ART}"

echo "[run-stable-512-768-npu] host=${SSH_HOST} rounds=${ROUNDS} only=${ONLY:-ALL}"
export RSYNC_RSH="ssh -o ProxyCommand=\"nc -X 5 -x ${SOCKS} %h %p\" -o StrictHostKeyChecking=accept-new -o ConnectTimeout=${CANNLAB_SSH_CONNECT_TIMEOUT:-20} -o ServerAliveInterval=15 -i ${SSH_KEY} -p ${SSH_PORT}"

sync_dir() {
  local rel="$1"
  echo "[rsync] ${rel}"
  rsync -az --timeout=120 \
    --exclude 'build/' --exclude 'sim_log/' --exclude 'out/' --exclude 'out_*/' \
    --exclude '__pycache__/' --exclude 'ascendc_kernels_bbit' --exclude 'ascendc_kernels_sim' \
    --exclude '*.o' --exclude 'input/' --exclude 'output/' --exclude 'OPPROF_*/' \
    -e "$RSYNC_RSH" \
    "${REPO_ROOT}/${rel}/" "developer@${SSH_HOST}:${REMOTE_ROOT}/${rel}/"
}

echo "[run-stable-512-768-npu] targeted rsync scripts + library/shared + stable 512/768"
rsync -az --timeout=120 \
  --exclude 'liboqs_kem_ref' --exclude 'liboqs_pke_ref*' --exclude 'liboqs_kem_ref.o' \
  --exclude '__pycache__/' \
  -e "$RSYNC_RSH" \
  "${REPO_ROOT}/scripts/" "developer@${SSH_HOST}:${REMOTE_ROOT}/scripts/"
sync_dir library/shared
sync_dir examples/stable/ml-kem/ml-kem-512
sync_dir examples/stable/ml-kem/ml-kem-768

echo "[run-stable-512-768-npu] ensure aarch64 liboqs_kem_ref"
cannlab_ssh_try bash -s <<'REBUILD'
set -euo pipefail
cd /mnt/workspace/ascendc
if file scripts/liboqs_kem_ref 2>/dev/null | grep -q aarch64; then
  echo "[ref] aarch64 OK"
else
  bash scripts/build_liboqs_kem_ref.sh
  file scripts/liboqs_kem_ref
fi
REBUILD

echo "[run-stable-512-768-npu] launch remote OUT=${REMOTE_OUT}"
cannlab_ssh_try bash -s <<REMOTE
set -euo pipefail
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:\${LD_LIBRARY_PATH:-}
set +u
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null || true
set -u
cd ${REMOTE_ROOT}
chmod +x scripts/cannlab/stable_ops12_512_768_npu_taskdur.sh
mkdir -p ${REMOTE_OUT}
nohup env ROOT=${REMOTE_ROOT} OUT=${REMOTE_OUT} RUN_ROUNDS=${ROUNDS} ONLY='${ONLY}' \
  ASCEND_DEVICE_ID=0 CANNLAB=1 \
  bash scripts/cannlab/stable_ops12_512_768_npu_taskdur.sh \
  >${REMOTE_OUT}/nohup.out 2>&1 &
echo \$! >${REMOTE_OUT}/pid.txt
echo ${REMOTE_OUT} >/mnt/workspace/stable_ops12_512_768_npu_latest.path
echo STARTED pid=\$(cat ${REMOTE_OUT}/pid.txt) out=${REMOTE_OUT}
REMOTE

REMOTE_OUT_ACTUAL="$(cannlab_ssh_try 'cat /mnt/workspace/stable_ops12_512_768_npu_latest.path' | tr -d '\r')"
echo "[run-stable-512-768-npu] remote_out=${REMOTE_OUT_ACTUAL}"
echo "${REMOTE_OUT_ACTUAL}" >"${LOCAL_ART}/remote.path"

deadline=$(( $(date +%s) + 14400 ))
while true; do
  now=$(date +%s)
  if (( now > deadline )); then
    echo "[run-stable-512-768-npu] TIMEOUT wall 4h" >&2
    break
  fi
  live="$(cannlab_ssh_try "tail -6 '${REMOTE_OUT_ACTUAL}/live.txt' 2>/dev/null || echo WAIT" || echo DISCONNECTED)"
  echo "[poll $(date -u +%H:%M:%SZ)] ${live}" | tee -a "${LOCAL_ART}/poll.log"
  if echo "${live}" | grep -q '^DONE '; then
    break
  fi
  if echo "${live}" | grep -q '\[STOP\] hang'; then
    sleep 20
    break
  fi
  if echo "${live}" | grep -q DISCONNECTED; then
    echo "[run-stable-512-768-npu] lost SSH" >&2
    exit 3
  fi
  sleep 60
done

echo "[run-stable-512-768-npu] rsync results ← ${REMOTE_OUT_ACTUAL}"
rsync -az --timeout=180 -e "$RSYNC_RSH" \
  "developer@${SSH_HOST}:${REMOTE_OUT_ACTUAL}/" "${LOCAL_ART}/"

mkdir -p /opt/cursor/artifacts/stable-ops12-512-768-npu
cp -a "${LOCAL_ART}/SUMMARY.md" "${LOCAL_ART}/results.tsv" "${LOCAL_ART}/live.txt" \
  /opt/cursor/artifacts/stable-ops12-512-768-npu/ 2>/dev/null || true

echo "[run-stable-512-768-npu] LOCAL_ART=${LOCAL_ART}"
tail -60 "${LOCAL_ART}/SUMMARY.md" 2>/dev/null || true
