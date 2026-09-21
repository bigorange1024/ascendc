#!/usr/bin/env bash
# stable Ops12 KEM roundtrip（kg→ep→dp accept/reject ↔ liboqs）· NPU · cube + aiv
# 对标 SIM Part B；调用 scripts/stable_kem_liboqs_roundtrip.sh（NPU_TRIALS）
#
# 用法（NPU 上）：
#   bash /mnt/workspace/ascendc/scripts/cannlab/stable_ops12_kem_rt_npu.sh
#   ONLY=cube NPU_TRIALS=1 bash ...
set -u

ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/stable_ops12_kem_rt_$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$OUT"
NPU_TRIALS="${NPU_TRIALS:-1}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
ONLY="${ONLY:-}"   # cube | aiv | 空=两者
BUDGET_ROUTE="${BUDGET_ROUTE:-3600}"  # 单路线 wall 上限（含 build+accept+reject）

LIVE="$OUT/live.txt"
SUMMARY="$OUT/SUMMARY.md"
TSV="$OUT/results.tsv"
echo "$OUT" >/mnt/workspace/stable_ops12_kem_rt_latest.path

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
  echo "[kem-rt-1024] FATAL: liboqs ref arch ensure failed" >&2
  exit 2
}

BASE="examples/stable/ml-kem/ml-kem-1024"
ROUTES=()
want_cube=1; want_aiv=1
case "${ONLY}" in
  cube) want_aiv=0 ;;
  aiv)  want_cube=0 ;;
  "") ;;
  *) echo "[kem-rt] UNKNOWN ONLY=${ONLY} (want cube|aiv|empty)" >&2; exit 2 ;;
esac
[[ "${want_cube}" -eq 1 ]] && ROUTES+=("cube|${BASE}/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k4|${BASE}/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k4|${BASE}/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k4")
[[ "${want_aiv}" -eq 1 ]] && ROUTES+=("aiv|${BASE}/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k4|${BASE}/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k4|${BASE}/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k4")

echo -e "route\tstatus\ttrials\twall_s\tlog" >"$TSV"
{
  echo "# stable Ops12 KEM roundtrip NPU（liboqs fixture → AscendC）"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID} CANNLAB=1"
  echo "- policy: SKIP_CPU=1 SKIP_SIM=1 NPU_TRIALS=${NPU_TRIALS}；每 trial：kg→ep→dp accept→dp reject"
  echo "- git: $(cd "${ROOT}" && git rev-parse --short HEAD 2>/dev/null || echo unknown) $(cd "${ROOT}" && git branch --show-current 2>/dev/null || true)"
  echo
  echo "| route | status | trials | wall_s |"
  echo "|-------|--------|-------:|-------:|"
} >"$SUMMARY"
: >"$LIVE"

pass_n=0; fail_n=0; hang_n=0

for entry in "${ROUTES[@]}"; do
  IFS='|' read -r route kg ep dp <<<"${entry}"
  log="${OUT}/${route}.log"
  fx="${OUT}/rt-${route}"
  echo "[START] ${route} NPU_TRIALS=${NPU_TRIALS} $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
  t0=$(date +%s)
  (
    cd "${ROOT}"
    export SKIP_CPU=1 SKIP_SIM=1 NPU_TRIALS="${NPU_TRIALS}"
    export SOC_VERSION="${SOC}" ASCEND_DEVICE_ID CANNLAB=1
    export KEYGEN_DIR="${ROOT}/${kg}"
    export ENCAPS_DIR="${ROOT}/${ep}"
    export DECAPS_DIR="${ROOT}/${dp}"
    export STABLE_KEM_RT_DIR="${fx}"
    # 首 trial 可复用已编二进制；FORCE_REBUILD=1 覆盖
    export SKIP_BUILD="${SKIP_BUILD:-0}"
    timeout "${BUDGET_ROUTE}" bash scripts/stable_kem_liboqs_roundtrip.sh
  ) >"${log}" 2>&1
  rc=$?
  t1=$(date +%s)
  wall=$((t1 - t0))
  status=FAIL
  if [[ "${rc}" -eq 0 ]] && grep -q '\[SUCCESS\] stable KEM' "${log}"; then
    status=PASS
    pass_n=$((pass_n + 1))
  elif [[ "${rc}" -eq 124 ]]; then
    status=HANG
    hang_n=$((hang_n + 1))
    fail_n=$((fail_n + 1))
    echo "[STOP] hang ${route} budget=${BUDGET_ROUTE}s" | tee -a "$LIVE"
  else
    fail_n=$((fail_n + 1))
  fi
  echo -e "${route}\t${status}\t${NPU_TRIALS}\t${wall}\t${log}" >>"$TSV"
  echo "| ${route} | **${status}** | ${NPU_TRIALS} | ${wall} |" >>"$SUMMARY"
  echo "[DONE] ${route} status=${status} wall=${wall}s rc=${rc}" | tee -a "$LIVE"
  # 失败也继续另一路线，便于一次拉回双路线证据
done

{
  echo
  echo "## 结论"
  echo "- pass=${pass_n} fail=${fail_n} hang=${hang_n}（routes=${#ROUTES[@]}）"
  echo "- 产物：\`${OUT}\`"
} >>"$SUMMARY"

echo "DONE pass=${pass_n} fail=${fail_n} hang=${hang_n}" | tee -a "$LIVE"
exit 0
