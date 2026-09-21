#!/usr/bin/env bash
# stable Ops12 512/768 KEM RT NPU · 4 routes (param×route)
# 对标 SIM Part B；调用 scripts/stable_kem_liboqs_roundtrip.sh（NPU_TRIALS）
#
# 用法（NPU 上）：
#   bash /mnt/workspace/ascendc/scripts/cannlab/stable_ops12_512_768_kem_rt_npu.sh
#   ONLY=cube NPU_TRIALS=1 bash ...
set -u

ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/stable_ops12_512_768_kem_rt_$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$OUT"
NPU_TRIALS="${NPU_TRIALS:-1}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
ONLY="${ONLY:-}"   # cube | aiv | 空=两者
BUDGET_ROUTE="${BUDGET_ROUTE:-3600}"  # 单路线 wall 上限（含 build+accept+reject）

LIVE="$OUT/live.txt"
SUMMARY="$OUT/SUMMARY.md"
TSV="$OUT/results.tsv"
echo "$OUT" >/mnt/workspace/stable_ops12_512_768_kem_rt_latest.path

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
  echo "[kem-rt-512-768] FATAL: liboqs ref arch ensure failed" >&2
  exit 2
}

# ONLY=768-aiv|768-cube|512-aiv|512-cube|768|512|aiv|cube|空=全4
ROUTES=()
add_route() {
  local tag=$1 param=$2 route=$3 k=$4
  local base="examples/stable/ml-kem/ml-kem-${param}/${route}-ntt"
  ROUTES+=("${tag}|${base}/stable-fips203-mlkem-kem-keygen-${route}-ntt-k${k}|${base}/stable-fips203-mlkem-kem-encaps-${route}-ntt-k${k}|${base}/stable-fips203-mlkem-kem-decaps-${route}-ntt-k${k}")
}
case "${ONLY}" in
  "")
    add_route 768-cube 768 cube 3; add_route 768-aiv 768 aiv 3
    add_route 512-cube 512 cube 2; add_route 512-aiv 512 aiv 2 ;;
  768) add_route 768-cube 768 cube 3; add_route 768-aiv 768 aiv 3 ;;
  512) add_route 512-cube 512 cube 2; add_route 512-aiv 512 aiv 2 ;;
  cube) add_route 768-cube 768 cube 3; add_route 512-cube 512 cube 2 ;;
  aiv) add_route 768-aiv 768 aiv 3; add_route 512-aiv 512 aiv 2 ;;
  768-cube) add_route 768-cube 768 cube 3 ;;
  768-aiv) add_route 768-aiv 768 aiv 3 ;;
  512-cube) add_route 512-cube 512 cube 2 ;;
  512-aiv) add_route 512-aiv 512 aiv 2 ;;
  *) echo "[kem-rt] UNKNOWN ONLY=${ONLY}" >&2; exit 2 ;;
esac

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
  # tag like 768-cube → MLKEM_PARAM=768
  param_tag="${route%%-*}"
  (
    cd "${ROOT}"
    export SKIP_CPU=1 SKIP_SIM=1 NPU_TRIALS="${NPU_TRIALS}"
    export SOC_VERSION="${SOC}" ASCEND_DEVICE_ID CANNLAB=1
    export MLKEM_PARAM="${param_tag}"
    export KEYGEN_DIR="${ROOT}/${kg}"
    export ENCAPS_DIR="${ROOT}/${ep}"
    export DECAPS_DIR="${ROOT}/${dp}"
    export STABLE_KEM_RT_DIR="${fx}"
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
