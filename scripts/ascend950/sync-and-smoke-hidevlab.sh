#!/usr/bin/env bash
# HiDevLab 950PR：同步 ascend950-tests 最小树 + 远端小 batch 骨架。
# 前置：HIDEVLAB_HOST=hidevlab-950（或 IP）且 agent_connect 已通。
# glibc：Host 经 patch-runtime-glibc235 / execute 自动 rebind 后，22.04/2.35 应能过 loader。
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
HOST="${HIDEVLAB_HOST:?set HIDEVLAB_HOST=hidevlab-950 or Tailscale IP}"

echo "[ascend950] sync probes → remote /workspace/ascendc"
HIDEVLAB_HOST="$HOST" bash "${REPO_ROOT}/scripts/hidevlab/sync_paths.sh" \
  ascend950-tests/probe-f203-mlkem-batch-950 \
  ascend950-tests/probe-f204-mldsa-batch-950 \
  scripts/ascend950 \
  scripts/hidevlab

echo "[ascend950] remote KEM encaps768 B=8 skeleton"
HIDEVLAB_HOST="$HOST" bash "${REPO_ROOT}/scripts/hidevlab/agent_connect.sh" --exec '
set +u
export PATH="/root/.local/bin:$PATH"
export PYTHONPATH="/root/.local/lib/python3.10/site-packages:${PYTHONPATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
source /usr/local/Ascend/cann/set_env.sh
export ASCEND_DEVICE_ID=0 CANNLAB=1 ASCENDC_TRACK=ascend950
cd /workspace/ascendc/ascend950-tests/probe-f203-mlkem-batch-950
bash run.sh prepare-one encaps 768 8
python3 -B pqc.py test ML-KEM encaps --parameter 768 --batch 8 \
  --warmups 0 --iterations 1 \
  --output-dir /tmp/kem-encaps-950-smoke
'

echo "[ascend950] remote DSA sign65 B=8 skeleton"
HIDEVLAB_HOST="$HOST" bash "${REPO_ROOT}/scripts/hidevlab/agent_connect.sh" --exec '
set +u
export PATH="/root/.local/bin:$PATH"
export PYTHONPATH="/root/.local/lib/python3.10/site-packages:${PYTHONPATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
source /usr/local/Ascend/cann/set_env.sh
export ASCEND_DEVICE_ID=0 CANNLAB=1 ASCENDC_TRACK=ascend950
cd /workspace/ascendc/ascend950-tests/probe-f204-mldsa-batch-950
bash run.sh prepare-one sign 65 8
python3 -B pqc.py test ML-DSA sign --parameter 65 --batch 8 \
  --warmups 0 --iterations 1 \
  --output-dir /tmp/dsa-sign-950-smoke
'

echo "DONE_HIDEVLAB_SKELETON"
