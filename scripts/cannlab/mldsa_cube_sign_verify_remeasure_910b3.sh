#!/usr/bin/env bash
# ML-DSA stable Cube · Sign/Verify · Ascend910B3 正确性 + 性能重测
#
# 背景：设备 ExpandA 已成为 Sign/Verify 生产路径（禁 Host A_expand.bin）。
# 旧 §5/§6 Cube Sign/Verify ΣTD 在 Host-Â 捷径下测得，必须整栏刷新。
# KeyGen cube 未改 Host-Â 捷径 → 本脚本默认不重测 KeyGen。
#
# 覆盖：
#   1) Verify reject 正确性（accept 在满核矩阵内）
#   2) Sign+Verify × {44,65,87} × N∈{1,20}：正确性 + T_io + lean ΣTD
#      （复用 scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh）
#
# 用法（CANNLab / HiDevLab 卡上）：
#   bash scripts/cannlab/mldsa_cube_sign_verify_remeasure_910b3.sh
#   bash scripts/cannlab/mldsa_cube_sign_verify_remeasure_910b3.sh --check-paths   # 干跑
#
# Cursor 侧一键（须机已 bootstrap）：
#   bash scripts/cannlab/sync_then_run_from_agent.sh dsa-cube-sv
#
# 写回目标（跑完人工/Agent 刷表）：
#   qa/pqc_operators_perf_910B3.md §5 Cube Sign/Verify 列 + §6 Cube Sign/Verify 行
#   qa/pqc_operators_perf_by_route.md §4 ML-DSA Cube-NTT
#
set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ -z "${ROOT:-}" ]]; then
  if [[ -d /mnt/workspace/ascendc ]]; then
    ROOT="/mnt/workspace/ascendc"
  elif [[ -d /workspace/ascendc ]]; then
    ROOT="/workspace/ascendc"
  else
    ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
  fi
fi
export ROOT

SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
PS_LIST="${PS_LIST:-44 65 87}"
OPS="${OPS:-sign verify}"
NS_CUBE="${NS_CUBE:-1 20}"
FULLCHIP_N="${FULLCHIP_N:-20}"
BUDGET_CASE="${BUDGET_CASE:-2400}"
BUDGET_PROF="${BUDGET_PROF:-1200}"
SKIP_REJECT="${SKIP_REJECT:-0}"
STAMP="${STAMP:-$(date -u +%Y%m%dT%H%M%SZ)}"

if [[ -d /mnt/workspace ]]; then
  OUT_ROOT="${OUT_ROOT:-/mnt/workspace/mldsa_cube_sv_remeasure_${STAMP}}"
elif [[ -d /workspace/user_data ]]; then
  OUT_ROOT="${OUT_ROOT:-/workspace/user_data/mldsa_cube_sv_remeasure_${STAMP}}"
else
  OUT_ROOT="${OUT_ROOT:-/opt/cursor/artifacts/mldsa_cube_sv_remeasure_${STAMP}}"
fi

CHECK_ONLY=0
if [[ "${1:-}" == "--check-paths" || "${1:-}" == "dryrun" ]]; then
  CHECK_ONLY=1
fi

FULLCHIP_SH="${ROOT}/scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh"
PARSE_TIO="${ROOT}/scripts/cannlab/parse_tio_from_log.py"

mkdir -p "${OUT_ROOT}"
SUMMARY="${OUT_ROOT}/SUMMARY.md"
LOG="${OUT_ROOT}/remeasure.log"
exec > >(tee -a "${LOG}") 2>&1

{
  echo "# ML-DSA Cube Sign/Verify · 910B3 remasure"
  echo "- stamp: ${STAMP}"
  echo "- ROOT=${ROOT}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- OPS=${OPS} PS_LIST=${PS_LIST} NS_CUBE=${NS_CUBE}"
  echo "- reason: device ExpandA mandatory; purge Host A_expand; refresh §5/§6 Cube SV"
  echo "- writeback: qa/pqc_operators_perf_910B3.md §5/§6 Cube Sign+Verify; by-route §4"
  echo
} >"${SUMMARY}"

echo "===== mldsa cube SV remasure start $(date -Is) ====="
echo "OUT_ROOT=${OUT_ROOT}"

fail=0
miss=0

case_path() {
  local ps="$1" op="$2"
  echo "${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/cube-ntt/stable-fips204-mldsa-${op}-cube-ntt-${ps}"
}

echo "## path check" >>"${SUMMARY}"
for ps in ${PS_LIST}; do
  for op in ${OPS}; do
    c="$(case_path "$ps" "$op")"
    if [[ -d "$c" && -f "$c/run.sh" ]]; then
      echo "- OK ${ps}/${op}: ${c}" | tee -a "${SUMMARY}"
      # Host A_expand must be gone from gen_data / main
      if grep -qE 'A_expand\.bin|expand_a\(' "${c}/scripts/gen_data.py" "${c}/main.cpp" 2>/dev/null; then
        echo "  FAIL: still references A_expand in gen_data/main" | tee -a "${SUMMARY}"
        fail=1
      else
        echo "  OK: no A_expand Host I/O in gen_data/main" | tee -a "${SUMMARY}"
      fi
      if ! grep -qE 'SignExpandA\(|VerExpandA\(' "${c}/vendor/cube_ntt/ntt.cpp" 2>/dev/null; then
        echo "  FAIL: device ExpandA call missing in ntt.cpp" | tee -a "${SUMMARY}"
        fail=1
      else
        echo "  OK: device ExpandA wired" | tee -a "${SUMMARY}"
      fi
    else
      echo "- MISS ${ps}/${op}: ${c}" | tee -a "${SUMMARY}"
      miss=1
      fail=1
    fi
  done
done

if [[ ! -x "${FULLCHIP_SH}" && ! -f "${FULLCHIP_SH}" ]]; then
  echo "FATAL: missing ${FULLCHIP_SH}" | tee -a "${SUMMARY}"
  exit 3
fi
if [[ ! -f "${PARSE_TIO}" ]]; then
  echo "FATAL: missing ${PARSE_TIO}" | tee -a "${SUMMARY}"
  exit 3
fi

if [[ "${CHECK_ONLY}" == "1" ]]; then
  echo "CHECK_PATHS_DONE fail=${fail} miss=${miss} OUT_ROOT=${OUT_ROOT}" | tee -a "${SUMMARY}"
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
source /usr/local/Ascend/cann/set_env.sh 2>/dev/null \
  || source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1 SOC_VERSION="${SOC}"
export CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

# --- Phase A: Verify reject correctness (N=1) ---
echo "## Phase A · Verify reject" >>"${SUMMARY}"
if [[ "${SKIP_REJECT}" == "1" ]]; then
  echo "- SKIP_REJECT=1" >>"${SUMMARY}"
else
  for ps in ${PS_LIST}; do
    c="$(case_path "$ps" verify)"
    tag="verify_${ps}_reject_n1"
    log="${OUT_ROOT}/${tag}.log"
    echo "===== ${tag} $(date -Is) ====="
    (
      cd "$c" || exit 91
      export MULTI_INST=1 RUN_ITERS=1 VERIFY_TC=reject
      rm -rf build out ascendc_kernels_bbit
      timeout --foreground -k 20 "${BUDGET_CASE}" bash run.sh -r npu -v "${SOC}"
    ) >"${log}" 2>&1
    rc=$?
    if grep -qE '\[SUCCESS\]' "${log}" && [[ $rc -eq 0 ]]; then
      echo "- PASS ${tag}" | tee -a "${SUMMARY}"
    else
      echo "- FAIL ${tag} rc=${rc} log=${log}" | tee -a "${SUMMARY}"
      tail -40 "${log}" || true
      fail=1
    fi
  done
fi

# --- Phase B: Sign+Verify N=1 + N=20 correctness + T_io + ΣTD ---
echo "## Phase B · fullchip Sign/Verify" >>"${SUMMARY}"
CUBE_OUT="${OUT_ROOT}/cube_fullchip"
mkdir -p "${CUBE_OUT}"
set +e
env ROOT="${ROOT}" OUT="${CUBE_OUT}" SOC_VERSION="${SOC}" ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
  PS_LIST="${PS_LIST}" OPS="${OPS}" NS_CUBE="${NS_CUBE}" FULLCHIP_N="${FULLCHIP_N}" \
  BUDGET_CASE="${BUDGET_CASE}" BUDGET_PROF="${BUDGET_PROF}" \
  bash "${FULLCHIP_SH}"
rc_b=$?
set -e
echo "- fullchip rc=${rc_b} OUT=${CUBE_OUT}" >>"${SUMMARY}"
if [[ -f "${CUBE_OUT}/SUMMARY.md" ]]; then
  {
    echo
    echo "### cube_fullchip SUMMARY (excerpt)"
    echo
    cat "${CUBE_OUT}/SUMMARY.md"
  } >>"${SUMMARY}"
fi
if [[ -f "${CUBE_OUT}/results.tsv" ]]; then
  cp -f "${CUBE_OUT}/results.tsv" "${OUT_ROOT}/results.tsv"
fi
if [[ $rc_b -ne 0 ]]; then
  fail=1
fi

{
  echo
  echo "## writeback checklist"
  echo "1. Copy Cube Sign/Verify ΣTD + T_io from \`${OUT_ROOT}/results.tsv\` into:"
  echo "   - \`qa/pqc_operators_perf_910B3.md\` §5 (Cube columns) and §6 (Cube rows)"
  echo "   - \`qa/pqc_operators_perf_by_route.md\` §4"
  echo "2. Stamp tip=\`$(git -C "${ROOT}" rev-parse --short HEAD 2>/dev/null || echo unknown)\` + OUT_ROOT"
  echo "3. Do **not** touch AIV columns; do **not** rewrite KeyGen Cube unless separately approved"
  echo
  echo "MLDSA_CUBE_SV_REMEASURE_DONE fail=${fail} $(date -Is)"
  echo "OUT_ROOT=${OUT_ROOT}"
} >>"${SUMMARY}"

echo "MLDSA_CUBE_SV_REMEASURE_DONE fail=${fail} OUT_ROOT=${OUT_ROOT} $(date -Is)"
pkill -f 'agent_link_keepalive' 2>/dev/null || true
echo "NO_KEEPALIVE"
exit "${fail}"
