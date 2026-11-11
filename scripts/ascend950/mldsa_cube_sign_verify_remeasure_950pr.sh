#!/usr/bin/env bash
# ML-DSA probe-stable-ops-950 · Cube Sign/Verify · Ascend950PR 正确性 + lean ΣTD 重测
#
# 背景：设备 ExpandA 已成为生产路径；旧 PERF 表 Cube Sign/Verify 含 Host-Â 捷径，须整栏刷新。
# KeyGen / AIV 本波不重测。
#
# 覆盖：
#   1) path gate：无 A_expand Host I/O；ntt.cpp 已接 SignExpandA/VerExpandA
#   2) Verify reject × {44,65,87}（N=1）
#   3) lean：Sign+Verify × MI=1 + 满核 N=FULLCHIP_CUBE_N（默认 28）· ΣTD + T_io
#
# 用法（HiDevLab 950PR 卡上，已 source CANN 9.1）：
#   bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh --check-paths
#   bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh
#
# Cursor 侧开机后推荐：
#   HIDEVLAB_HOST=hidevlab-950 bash scripts/hidevlab/agent_connect.sh
#   bash scripts/hidevlab/sync_paths.sh \
#     ascend950-tests/probe-stable-ops-950/ml-dsa \
#     ascend950-tests/probe-stable-ops-950/scripts \
#     scripts/ascend950
#   bash scripts/hidevlab/agent_connect.sh --exec \
#     'cd /workspace/ascendc && source scripts/ascend950/use-cann91.sh && \
#      SKIP_BUILD=0 bash scripts/ascend950/mldsa_cube_sign_verify_remeasure_950pr.sh'
#
# 写回：ascend950-tests/PERF-950PR-probe-stable-ops-lean.md §3/§4 Cube Sign+Verify 行
#
set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ -z "${ROOT:-}" ]]; then
  if [[ -d /workspace/ascendc ]]; then
    ROOT="/workspace/ascendc"
  else
    ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
  fi
fi
export ROOT

PROBE_ROOT="${PROBE_ROOT:-${ROOT}/ascend950-tests/probe-stable-ops-950}"
LEAN_SH="${PROBE_ROOT}/scripts/run-perf-lean-950pr.sh"
SOC="${SOC_VERSION:-Ascend950PR_9599}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
PS_LIST="${PS_LIST:-44 65 87}"
FULLCHIP_CUBE_N="${FULLCHIP_CUBE_N:-28}"
# ExpandA 后 cube ntt.cpp 950 编译可达超 40min；2400 会在编完后被 timeout 误杀
BUDGET_CASE="${BUDGET_CASE:-7200}"
BUDGET_PROF="${BUDGET_PROF:-1800}"
SKIP_BUILD="${SKIP_BUILD:-0}"   # ExpandA 改码后首轮必须重编；有 bin 后可 SKIP_BUILD=1
SKIP_REJECT="${SKIP_REJECT:-0}"
REQUIRE_VERIFY="${REQUIRE_VERIFY:-1}"
STAMP="${STAMP:-$(date -u +%Y%m%dT%H%M%SZ)}"

if [[ -d /workspace/user_data ]]; then
  OUT_ROOT="${OUT_ROOT:-/workspace/user_data/mldsa_cube_sv_remeasure_950_${STAMP}}"
else
  OUT_ROOT="${OUT_ROOT:-/opt/cursor/artifacts/mldsa_cube_sv_remeasure_950_${STAMP}}"
fi

CHECK_ONLY=0
if [[ "${1:-}" == "--check-paths" || "${1:-}" == "dryrun" ]]; then
  CHECK_ONLY=1
fi

mkdir -p "${OUT_ROOT}"
SUMMARY="${OUT_ROOT}/SUMMARY.md"
LOG="${OUT_ROOT}/remeasure.log"
exec > >(tee -a "${LOG}") 2>&1

{
  echo "# ML-DSA Cube Sign/Verify · Ascend950PR remasure"
  echo "- stamp: ${STAMP}"
  echo "- ROOT=${ROOT}"
  echo "- PROBE_ROOT=${PROBE_ROOT}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- FULLCHIP_CUBE_N=${FULLCHIP_CUBE_N} SKIP_BUILD=${SKIP_BUILD}"
  echo "- reason: device ExpandA mandatory; refresh PERF lean §3/§4 Cube SV"
  echo "- writeback: ascend950-tests/PERF-950PR-probe-stable-ops-lean.md §3 MI=1 + §4 fullchip Cube sign/verify"
  echo
} >"${SUMMARY}"

echo "===== mldsa cube SV 950 remasure start $(date -Is) ====="
echo "OUT_ROOT=${OUT_ROOT}"

fail=0

case_path() {
  local ps="$1" op="$2"
  echo "${PROBE_ROOT}/ml-dsa/ml-dsa-${ps}/cube-ntt/stable-fips204-mldsa-${op}-cube-ntt-${ps}"
}

echo "## path check" >>"${SUMMARY}"
for ps in ${PS_LIST}; do
  for op in sign verify; do
    c="$(case_path "$ps" "$op")"
    if [[ -d "$c" && -f "$c/run.sh" ]]; then
      echo "- OK ${ps}/${op}: ${c}" | tee -a "${SUMMARY}"
      if grep -qE 'A_expand\.bin|expand_a\(' "${c}/scripts/gen_data.py" "${c}/main.cpp" 2>/dev/null; then
        echo "  FAIL: still references A_expand in gen_data/main" | tee -a "${SUMMARY}"
        fail=1
      else
        echo "  OK: no A_expand Host I/O" | tee -a "${SUMMARY}"
      fi
      if ! grep -qE 'SignExpandA\(|VerExpandA\(' "${c}/vendor/cube_ntt/ntt.cpp" 2>/dev/null; then
        echo "  FAIL: device ExpandA call missing" | tee -a "${SUMMARY}"
        fail=1
      else
        echo "  OK: device ExpandA wired" | tee -a "${SUMMARY}"
      fi
    else
      echo "- MISS ${ps}/${op}: ${c}" | tee -a "${SUMMARY}"
      fail=1
    fi
  done
done

if [[ ! -f "${LEAN_SH}" ]]; then
  echo "FATAL: missing ${LEAN_SH}" | tee -a "${SUMMARY}"
  exit 3
fi

if [[ "${CHECK_ONLY}" == "1" ]]; then
  {
    echo "## lean job preview (dsa-cube-sv)"
    for ps in ${PS_LIST}; do
      for op in sign verify; do
        echo "- mi1 N=1 cube ${ps} ${op}"
      done
    done
    for ps in ${PS_LIST}; do
      for op in sign verify; do
        echo "- fullchip N=${FULLCHIP_CUBE_N} cube ${ps} ${op}"
      done
    done
    echo "CHECK_PATHS_DONE fail=${fail} OUT_ROOT=${OUT_ROOT}"
  } | tee -a "${SUMMARY}"
  exit "${fail}"
fi

if [[ "${fail}" != "0" ]]; then
  echo "ABORT: path/ExpandA gate failed" | tee -a "${SUMMARY}"
  exit 2
fi

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source "${ROOT}/scripts/ascend950/use-cann91.sh" 2>/dev/null \
  || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null \
  || true
set -u
export ASCEND_DEVICE_ID HIDEVLAB=1 ASCENDC_TRACK=ascend950 ASCENDC_CASE_SUPPORTS_NPU=1
export SOC_VERSION="${SOC}" CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

# --- Phase A: Verify reject ---
echo "## Phase A · Verify reject" >>"${SUMMARY}"
if [[ "${SKIP_REJECT}" == "1" ]]; then
  echo "- SKIP_REJECT=1" >>"${SUMMARY}"
else
  for ps in ${PS_LIST}; do
    c="$(case_path "$ps" verify)"
    tag="verify_${ps}_reject_n1"
    logf="${OUT_ROOT}/${tag}.log"
    echo "===== ${tag} $(date -Is) ====="
    (
      cd "$c" || exit 91
      export MULTI_INST=1 RUN_ITERS=1 VERIFY_TC=reject
      rm -rf build out ascendc_kernels_bbit
      timeout --foreground -k 20 "${BUDGET_CASE}" bash run.sh -r npu -v "${SOC}"
    ) >"${logf}" 2>&1
    rc=$?
    if grep -qE '\[SUCCESS\]' "${logf}" && [[ $rc -eq 0 ]]; then
      echo "- PASS ${tag}" | tee -a "${SUMMARY}"
    else
      echo "- FAIL ${tag} rc=${rc} log=${logf}" | tee -a "${SUMMARY}"
      tail -40 "${logf}" || true
      fail=1
    fi
  done
fi

# --- Phase B: lean MI=1 + fullchip ---
echo "## Phase B · lean dsa-cube-sv" >>"${SUMMARY}"
LEAN_OUT="${OUT_ROOT}/lean"
mkdir -p "${LEAN_OUT}"
set +e
env ROOT="${ROOT}" OUT="${LEAN_OUT}" SOC_VERSION="${SOC}" ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
  FULLCHIP_CUBE_N="${FULLCHIP_CUBE_N}" SKIP_BUILD="${SKIP_BUILD}" REQUIRE_VERIFY="${REQUIRE_VERIFY}" \
  BUDGET_CASE="${BUDGET_CASE}" BUDGET_PROF="${BUDGET_PROF}" \
  bash "${LEAN_SH}" dsa-cube-sv
rc_b=$?
set -e
echo "- lean rc=${rc_b} OUT=${LEAN_OUT}" >>"${SUMMARY}"
if [[ -f "${LEAN_OUT}/results.tsv" ]]; then
  cp -f "${LEAN_OUT}/results.tsv" "${OUT_ROOT}/results.tsv"
fi
if [[ -f "${LEAN_OUT}/SUMMARY.md" ]]; then
  {
    echo
    echo "### lean SUMMARY"
    echo
    cat "${LEAN_OUT}/SUMMARY.md"
  } >>"${SUMMARY}"
fi
if [[ $rc_b -ne 0 ]]; then
  fail=1
fi

{
  echo
  echo "## writeback checklist"
  echo "1. Replace Cube Sign/Verify rows in \`ascend950-tests/PERF-950PR-probe-stable-ops-lean.md\` §3 (N=1) and §4 (N=${FULLCHIP_CUBE_N})"
  echo "2. Note stamp=${STAMP} tip=\`$(git -C "${ROOT}" rev-parse --short HEAD 2>/dev/null || echo unknown)\` · FULLCHIP_CUBE_N=${FULLCHIP_CUBE_N}（950 真满核 28，非旧表 20）"
  echo "3. Do **not** rewrite AIV / KeyGen Cube / shard unless separately approved"
  echo
  echo "MLDSA_CUBE_SV_REMEASURE_950_DONE fail=${fail} $(date -Is)"
  echo "OUT_ROOT=${OUT_ROOT}"
} >>"${SUMMARY}"

echo "MLDSA_CUBE_SV_REMEASURE_950_DONE fail=${fail} OUT_ROOT=${OUT_ROOT} $(date -Is)"
exit "${fail}"
