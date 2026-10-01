#!/usr/bin/env bash
# incubating ML-DSA ↔ liboqs roundtrip · NPU（跳过 CPU/SIM）
#
# 用法（NPU 上）：
#   bash /mnt/workspace/ascendc/scripts/cannlab/incubating_mldsa_liboqs_rt_npu.sh
#   MLDSA_PARAMS="87 65 44" NPU_TRIALS=1 bash ...
set -u

ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/mldsa_liboqs_rt_$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$OUT"
NPU_TRIALS="${NPU_TRIALS:-1}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
PARAMS="${MLDSA_PARAMS:-87 65 44}"
BUDGET="${BUDGET_ROUTE:-7200}"

LIVE="$OUT/live.txt"
SUMMARY="$OUT/SUMMARY.md"
TSV="$OUT/results.tsv"
echo "$OUT" >/mnt/workspace/mldsa_liboqs_rt_latest.path

export LD_LIBRARY_PATH="/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}"
set +u
# shellcheck disable=SC1091
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || true
# shellcheck disable=SC1091
source "${ROOT}/scripts/env.sh" 2>/dev/null || true
set -u
export CANNLAB=1 NPU_SINGLE_CARD=1 ASCEND_DEVICE_ID ASCENDC_CASE_SUPPORTS_NPU=1
set +e

bash "${ROOT}/scripts/ensure_host_arch_liboqs_refs.sh" || {
  echo "[mldsa-rt] FATAL: liboqs ref arch ensure failed" >&2
  exit 2
}

echo -e "params\tstatus\ttrials\twall_s\tlog" >"$TSV"
{
  echo "# incubating ML-DSA ↔ liboqs roundtrip NPU"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID} CANNLAB=1"
  echo "- policy: SKIP_CPU=1 SKIP_SIM=1 NPU_TRIALS=${NPU_TRIALS}；每 trial：KG→Sign→Verify accept→reject"
  echo "- params: ${PARAMS}"
  echo "- git: $(cd "${ROOT}" && git rev-parse --short HEAD 2>/dev/null || echo unknown)"
  echo
  echo "| params | status | trials | wall_s |"
  echo "|--------|--------|-------:|-------:|"
} >"$SUMMARY"
: >"$LIVE"

log="${OUT}/rt.log"
fx="${OUT}/fixture"
echo "[START] MLDSA_PARAMS='${PARAMS}' NPU_TRIALS=${NPU_TRIALS} $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
t0=$(date +%s)
(
  cd "${ROOT}"
  export SKIP_CPU=1 SKIP_SIM=1 NPU_TRIALS="${NPU_TRIALS}" CPU_TRIALS=0 SIM_TRIALS=0
  export SOC_VERSION="${SOC}" ASCEND_DEVICE_ID CANNLAB=1
  export MLDSA_PARAMS="${PARAMS}"
  export MLDSA_RT_DIR="${fx}"
  timeout "${BUDGET}" bash scripts/incubating_mldsa_liboqs_roundtrip.sh
) >"${log}" 2>&1
rc=$?
t1=$(date +%s)
wall=$((t1 - t0))
status=FAIL
if [[ "${rc}" -eq 0 ]] && grep -q '\[SUCCESS\] incubating ML-DSA' "${log}"; then
  status=PASS
elif [[ "${rc}" -eq 124 ]]; then
  status=HANG
  echo "[STOP] hang budget=${BUDGET}s" | tee -a "$LIVE"
fi
echo -e "${PARAMS}\t${status}\t${NPU_TRIALS}\t${wall}\t${log}" >>"$TSV"
echo "| ${PARAMS} | **${status}** | ${NPU_TRIALS} | ${wall} |" >>"$SUMMARY"
{
  echo
  echo "## 结论"
  echo "- status=**${status}** wall=${wall}s rc=${rc}"
  echo "- 产物：\`${OUT}\`"
  echo
  echo '```'
  rg -n 'PASS|FAIL|SUCCESS|ERROR' "${log}" | rg 'liboqs_mldsa_vs|mldsa_liboqs_rt.*(PASS|FAIL)|SUCCESS incubating' | tail -80 || true
  echo '```'
} >>"$SUMMARY"
echo "[DONE] status=${status} wall=${wall}s rc=${rc}" | tee -a "$LIVE"
echo "DONE status=${status} wall=${wall}s rc=${rc}" | tee -a "$LIVE"
[[ "${status}" == "PASS" ]] && exit 0 || exit 1
