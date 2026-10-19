#!/usr/bin/env bash
# P2a SIM（单核）：batch∈{1,5,7,35} × bridge_oneshot，看 tick 是否近似∝L（HashF 吞吐标尺）。
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ART="${ART:-/opt/cursor/artifacts/p2a_sim_oneshot_scale}"
mkdir -p "${ART}"
cd "${ROOT}"

extract_tick() {
  grep -E 'Total tick:' "$1" 2>/dev/null | tail -1 | awk -F: '{gsub(/ /,"",$2); print $2+0}'
}

: >"${ART}/summary.csv"
echo "batch,total_tick,tick_per_msg,status" >>"${ART}/summary.csv"

for b in 1 5 7 35; do
  tag="oneshot_b${b}"
  log="${ART}/${tag}.log"
  echo "=== ${tag} ===" | tee "${log}"
  SLH_PROBE=bridge_oneshot SLH_BATCH="${b}" SLH_PARAM=128f MULTI_INST=1 \
    bash run.sh -r sim -v Ascend910B4 >>"${log}" 2>&1 || true
  tick="$(extract_tick "${log}")"
  if grep -q '\[SUCCESS\] probe-f205' "${log}"; then
    st=PASS
  else
    st=FAIL
  fi
  tpm=0
  if [[ -n "${tick}" && "${tick}" != "0" ]]; then
    tpm=$(awk -v t="${tick}" -v n="${b}" 'BEGIN{printf "%.1f", t/n}')
  fi
  echo "${tag}: tick=${tick} per_msg=${tpm} ${st}" | tee -a "${log}"
  echo "${b},${tick},${tpm},${st}" >>"${ART}/summary.csv"
done

echo "=== summary ==="
column -t -s, "${ART}/summary.csv" || cat "${ART}/summary.csv"
