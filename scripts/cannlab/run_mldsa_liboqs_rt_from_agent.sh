#!/usr/bin/env bash
# Cursor 侧：探测 NPU → sync 脚本+incubating ML-DSA 树 → 后台跑 liboqs RT → 拉回
#
# 用法：
#   bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh
#   MLDSA_PARAMS="87 65 44" NPU_TRIALS=1 bash scripts/cannlab/run_mldsa_liboqs_rt_from_agent.sh
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
# shellcheck disable=SC1091
source "${REPO_ROOT}/scripts/cannlab/lib_ssh.sh"

cannlab_pick_host || true
if ! cannlab_ssh_try 'test -d /mnt/workspace/ascendc && echo REMOTE_OK'; then
  echo "[run-mldsa-rt] VERDICT=DISCONNECTED — 请启动 CANNLab 并 bootstrap" >&2
  exit 2
fi

TRIALS="${NPU_TRIALS:-1}"
PARAMS="${MLDSA_PARAMS:-87 65 44}"
REMOTE_ROOT="/mnt/workspace/ascendc"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
REMOTE_OUT="/mnt/workspace/mldsa_liboqs_rt_${STAMP}"
LOCAL_ART="${REPO_ROOT}/qa/artifacts/mldsa-liboqs-rt-${STAMP}"
mkdir -p "${LOCAL_ART}" /opt/cursor/artifacts/mldsa-liboqs-rt-npu

echo "[run-mldsa-rt] host=${SSH_HOST} trials=${TRIALS} params=${PARAMS}"

if [ "${CANNLAB_DIRECT:-0}" = "1" ]; then
  export RSYNC_RSH="ssh -o StrictHostKeyChecking=accept-new -o ConnectTimeout=${CANNLAB_SSH_CONNECT_TIMEOUT:-20} -o ServerAliveInterval=15 -i ${SSH_KEY} -p ${SSH_PORT}"
else
  export RSYNC_RSH="ssh -o ProxyCommand=\"nc -X 5 -x ${SOCKS} %h %p\" -o StrictHostKeyChecking=accept-new -o ConnectTimeout=${CANNLAB_SSH_CONNECT_TIMEOUT:-20} -o ServerAliveInterval=15 -i ${SSH_KEY} -p ${SSH_PORT}"
fi

echo "[run-mldsa-rt] rsync scripts → remote"
rsync -az \
  --exclude '.git/' \
  --exclude 'qa/artifacts/' \
  --exclude 'liboqs_kem_ref' \
  --exclude 'liboqs_pke_ref*' \
  --exclude 'liboqs_mldsa_ref' \
  --exclude 'liboqs_mldsa_ref.o' \
  --exclude 'liboqs_kem_ref.o' \
  -e "$RSYNC_RSH" \
  "${REPO_ROOT}/scripts/" "developer@${SSH_HOST}:${REMOTE_ROOT}/scripts/"

DSA_DIRS=()
for p in ${PARAMS}; do
  for op in keygen sign verify; do
    DSA_DIRS+=("examples/incubating/ml-dsa/ml-dsa-${p}/aiv-ntt/exp-fips204-mldsa-${op}-aiv-ntt-${p}")
  done
done

for d in "${DSA_DIRS[@]}"; do
  echo "[run-mldsa-rt] rsync ${d}"
  rsync -az \
    --exclude 'build/' --exclude 'sim_log/' --exclude 'out/' --exclude 'input/' --exclude 'output/' \
    --exclude '__pycache__/' --exclude 'ascendc_kernels_bbit' \
    --exclude 'ascendc_kernels_sim' --exclude '*.o' \
    -e "$RSYNC_RSH" \
    "${REPO_ROOT}/${d}/" "developer@${SSH_HOST}:${REMOTE_ROOT}/${d}/"
done

echo "[run-mldsa-rt] ensure host-arch liboqs refs on remote"
cannlab_ssh_try "cd /mnt/workspace/ascendc && bash scripts/ensure_host_arch_liboqs_refs.sh"

echo "[run-mldsa-rt] launch remote nohup OUT=${REMOTE_OUT}"
cannlab_ssh_try bash -s <<REMOTE
set -euo pipefail
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:\${LD_LIBRARY_PATH:-}
set +u
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null || true
set -u
cd ${REMOTE_ROOT}
chmod +x scripts/cannlab/incubating_mldsa_liboqs_rt_npu.sh scripts/incubating_mldsa_liboqs_roundtrip.sh scripts/build_liboqs_mldsa_ref.sh
mkdir -p ${REMOTE_OUT}
nohup env ROOT=${REMOTE_ROOT} OUT=${REMOTE_OUT} NPU_TRIALS=${TRIALS} MLDSA_PARAMS='${PARAMS}' \
  ASCEND_DEVICE_ID=0 CANNLAB=1 SOC_VERSION=Ascend910B3 \
  bash scripts/cannlab/incubating_mldsa_liboqs_rt_npu.sh \
  >${REMOTE_OUT}/nohup.out 2>&1 &
echo \$! >${REMOTE_OUT}/pid.txt
echo ${REMOTE_OUT} >/mnt/workspace/mldsa_liboqs_rt_latest.path
echo STARTED pid=\$(cat ${REMOTE_OUT}/pid.txt) out=${REMOTE_OUT}
REMOTE

REMOTE_OUT_ACTUAL="$(cannlab_ssh_try 'cat /mnt/workspace/mldsa_liboqs_rt_latest.path' | tr -d '\r')"
echo "[run-mldsa-rt] remote_out=${REMOTE_OUT_ACTUAL}"
echo "${REMOTE_OUT_ACTUAL}" >"${LOCAL_ART}/remote_out.path"
echo "${SSH_HOST}" >"${LOCAL_ART}/ssh_host.txt"

deadline=$(( $(date +%s) + 10800 ))
while true; do
  now=$(date +%s)
  if (( now > deadline )); then
    echo "[run-mldsa-rt] TIMEOUT wall 3h" >&2
    break
  fi
  live="$(cannlab_ssh_try "tail -12 '${REMOTE_OUT_ACTUAL}/live.txt' 2>/dev/null || echo WAIT" || echo DISCONNECTED)"
  echo "[poll $(date -u +%H:%M:%SZ)] ${live}" | tee -a "${LOCAL_ART}/poll.log"
  if echo "${live}" | grep -q '^DONE '; then
    break
  fi
  if echo "${live}" | grep -q DISCONNECTED; then
    echo "[run-mldsa-rt] lost SSH during poll" >&2
    exit 3
  fi
  sleep 30
done

echo "[run-mldsa-rt] rsync results ← ${REMOTE_OUT_ACTUAL}"
rsync -az -e "$RSYNC_RSH" \
  "developer@${SSH_HOST}:${REMOTE_OUT_ACTUAL}/" "${LOCAL_ART}/"

cp -a "${LOCAL_ART}/SUMMARY.md" "${LOCAL_ART}/live.txt" "${LOCAL_ART}/results.tsv" \
  /opt/cursor/artifacts/mldsa-liboqs-rt-npu/ 2>/dev/null || true
cp -a "${LOCAL_ART}/"*.log /opt/cursor/artifacts/mldsa-liboqs-rt-npu/ 2>/dev/null || true

echo "[run-mldsa-rt] LOCAL_ART=${LOCAL_ART}"
echo "[run-mldsa-rt] SUMMARY:"
cat "${LOCAL_ART}/SUMMARY.md" 2>/dev/null || true
