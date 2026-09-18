#!/usr/bin/env bash
# Cursor 侧：同步工作树 → CANNLab → 后台跑 stable Ops12 KEM roundtrip NPU（cube+aiv）→ 拉回。
#
# 用法：
#   bash scripts/cannlab/run_stable_ops12_512_768_kem_rt_from_agent.sh
#   ONLY=cube NPU_TRIALS=1 bash scripts/cannlab/run_stable_ops12_512_768_kem_rt_from_agent.sh
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
# shellcheck disable=SC1091
source "${REPO_ROOT}/scripts/cannlab/lib_ssh.sh"

cannlab_pick_host || true
if ! cannlab_ssh_try 'test -d /mnt/workspace/ascendc && echo REMOTE_OK'; then
  echo "[run-stable-512-768-kem-rt] VERDICT=DISCONNECTED — 请启动 CANNLab 并 bootstrap" >&2
  exit 2
fi

TRIALS="${NPU_TRIALS:-1}"
ONLY="${ONLY:-}"
REMOTE_ROOT="/mnt/workspace/ascendc"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
REMOTE_OUT="/mnt/workspace/stable_ops12_512_768_kem_rt_${STAMP}"
LOCAL_ART="${REPO_ROOT}/qa/artifacts/stable-ops12-512-768-kem-rt-${STAMP}"
mkdir -p "${LOCAL_ART}"

echo "[run-stable-512-768-kem-rt] host=${SSH_HOST} trials=${TRIALS} only=${ONLY:-ALL}"
echo "[run-stable-512-768-kem-rt] rsync workspace → ${REMOTE_ROOT}"

export RSYNC_RSH="ssh -o ProxyCommand=\"nc -X 5 -x ${SOCKS} %h %p\" -o StrictHostKeyChecking=accept-new -o ConnectTimeout=${CANNLAB_SSH_CONNECT_TIMEOUT:-20} -o ServerAliveInterval=15 -i ${SSH_KEY} -p ${SSH_PORT}"

# 定向同步：scripts + 仅 KEM 六棵树（勿整棵 ml-kem-1024，含 build 会经 DERP 卡死）
# 禁止覆盖远端 aarch64 的 scripts/liboqs_kem_ref（本机是 x86）
rsync -az \
  --exclude '.git/' \
  --exclude 'qa/artifacts/' \
  --exclude 'liboqs_kem_ref' \
  --exclude 'liboqs_pke_ref*' \
  --exclude 'liboqs_kem_ref.o' \
  -e "$RSYNC_RSH" \
  "${REPO_ROOT}/scripts/" "developer@${SSH_HOST}:${REMOTE_ROOT}/scripts/"

KEM_DIRS=(
  examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k2
  examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k2
  examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k2
  examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k2
  examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k2
  examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k2
  examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k3
  examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3
  examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k3
  examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k3
  examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k3
  examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k3
)
for d in "${KEM_DIRS[@]}"; do
  echo "[run-stable-512-768-kem-rt] rsync ${d}"
  rsync -az \
    --exclude 'build/' --exclude 'sim_log/' --exclude 'out/' \
    --exclude '__pycache__/' --exclude 'ascendc_kernels_bbit' \
    --exclude 'ascendc_kernels_sim' --exclude '*.o' \
    -e "$RSYNC_RSH" \
    "${REPO_ROOT}/${d}/" "developer@${SSH_HOST}:${REMOTE_ROOT}/${d}/"
done

echo "[run-stable-512-768-kem-rt] ensure aarch64 liboqs_kem_ref on remote"
cannlab_ssh_try bash -s <<'REBUILD'
set -euo pipefail
cd /mnt/workspace/ascendc
if file scripts/liboqs_kem_ref 2>/dev/null | grep -q aarch64; then
  echo "[ref] already aarch64 OK"
else
  echo "[ref] rebuild aarch64 liboqs_kem_ref"
  bash scripts/build_liboqs_kem_ref.sh
  file scripts/liboqs_kem_ref
fi
REBUILD
echo "[run-stable-512-768-kem-rt] launch remote nohup OUT=${REMOTE_OUT}"
cannlab_ssh_try bash -s <<REMOTE
set -euo pipefail
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:\${LD_LIBRARY_PATH:-}
set +u
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null || true
set -u
cd ${REMOTE_ROOT}
chmod +x scripts/cannlab/stable_ops12_512_768_kem_rt_npu.sh scripts/stable_kem_liboqs_roundtrip.sh
mkdir -p ${REMOTE_OUT}
nohup env ROOT=${REMOTE_ROOT} OUT=${REMOTE_OUT} NPU_TRIALS=${TRIALS} ONLY='${ONLY}' \
  ASCEND_DEVICE_ID=0 CANNLAB=1 \
  bash scripts/cannlab/stable_ops12_512_768_kem_rt_npu.sh \
  >${REMOTE_OUT}/nohup.out 2>&1 &
echo \$! >${REMOTE_OUT}/pid.txt
echo ${REMOTE_OUT} >/mnt/workspace/stable_ops12_512_768_kem_rt_latest.path
echo STARTED pid=\$(cat ${REMOTE_OUT}/pid.txt) out=${REMOTE_OUT}
REMOTE

REMOTE_OUT_ACTUAL="$(cannlab_ssh_try 'cat /mnt/workspace/stable_ops12_512_768_kem_rt_latest.path' | tr -d '\r')"
echo "[run-stable-512-768-kem-rt] remote_out=${REMOTE_OUT_ACTUAL}"

deadline=$(( $(date +%s) + 10800 ))
while true; do
  now=$(date +%s)
  if (( now > deadline )); then
    echo "[run-stable-512-768-kem-rt] TIMEOUT wall 3h" >&2
    break
  fi
  live="$(cannlab_ssh_try "tail -8 '${REMOTE_OUT_ACTUAL}/live.txt' 2>/dev/null || echo WAIT" || echo DISCONNECTED)"
  echo "[poll $(date -u +%H:%M:%SZ)] ${live}" | tee -a "${LOCAL_ART}/poll.log"
  if echo "${live}" | grep -q '^DONE '; then
    break
  fi
  if echo "${live}" | grep -q '\[STOP\] hang'; then
    # 可能还有第二条路线；等到 DONE 或再等一会儿
    sleep 20
    live2="$(cannlab_ssh_try "tail -3 '${REMOTE_OUT_ACTUAL}/live.txt' 2>/dev/null" || true)"
    if echo "${live2}" | grep -q '^DONE '; then
      break
    fi
  fi
  if echo "${live}" | grep -q DISCONNECTED; then
    echo "[run-stable-512-768-kem-rt] lost SSH during poll" >&2
    exit 3
  fi
  sleep 30
done

echo "[run-stable-512-768-kem-rt] rsync results ← ${REMOTE_OUT_ACTUAL}"
rsync -az -e "$RSYNC_RSH" \
  "developer@${SSH_HOST}:${REMOTE_OUT_ACTUAL}/" "${LOCAL_ART}/"

mkdir -p /opt/cursor/artifacts/stable-ops12-512-768-kem-rt
cp -a "${LOCAL_ART}/SUMMARY.md" "${LOCAL_ART}/results.tsv" "${LOCAL_ART}/live.txt" \
  /opt/cursor/artifacts/stable-ops12-512-768-kem-rt/ 2>/dev/null || true
cp -a "${LOCAL_ART}/"*.log /opt/cursor/artifacts/stable-ops12-512-768-kem-rt/ 2>/dev/null || true

echo "[run-stable-512-768-kem-rt] LOCAL_ART=${LOCAL_ART}"
echo "[run-stable-512-768-kem-rt] SUMMARY:"
cat "${LOCAL_ART}/SUMMARY.md" 2>/dev/null || true
