#!/usr/bin/env bash
# P2a SIM：WOTS 同一步形参短消息 batch=35，1 核串行 OneShot vs N 核分片 OneShot。
# 用法：bash scripts/run_p2a_oneshot_shard_sim.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ART="${ART:-/opt/cursor/artifacts/p2a_oneshot_shard_sim}"
mkdir -p "${ART}"
cd "${ROOT}"

extract_tick() {
  local log="$1"
  grep -E 'Total tick:' "${log}" 2>/dev/null | tail -1 | awk -F: '{gsub(/ /,"",$2); print $2+0}'
}

run_one() {
  local probe="$1"
  local ninst="$2"
  local tag="$3"
  local log="${ART}/${tag}.log"
  echo "=== ${tag} probe=${probe} MULTI_INST=${ninst} ===" | tee "${log}"
  SLH_PROBE="${probe}" SLH_BATCH=35 SLH_PARAM=128f MULTI_INST="${ninst}" \
    bash run.sh -r sim -v Ascend910B4 >>"${log}" 2>&1
  local tick
  tick="$(extract_tick "${log}")"
  echo "TICK ${tag}=${tick}" | tee -a "${log}"
  echo "${tag},${probe},${ninst},${tick}" >>"${ART}/summary.csv"
}

: >"${ART}/summary.csv"
echo "tag,probe,n_aiv,total_tick" >>"${ART}/summary.csv"

# 基线：1 AIV × 完整 batch（既有 bridge_oneshot）
run_one bridge_oneshot 1 oneshot_n1_full
# 分片：1/5/7 AIV（35=5×7=7×5）
run_one bridge_oneshot_shard 1 shard_n1
run_one bridge_oneshot_shard 5 shard_n5
run_one bridge_oneshot_shard 7 shard_n7

echo "=== summary ==="
column -t -s, "${ART}/summary.csv" || cat "${ART}/summary.csv"
echo "logs: ${ART}"
