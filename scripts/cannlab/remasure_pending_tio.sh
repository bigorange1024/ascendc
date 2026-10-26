#!/usr/bin/env bash
# remasure_pending_tio.sh — 尚未按 T_io 刷表的矩阵（卡上跑）
#
# 已完成：KEM/DSA §3/§5/§6；F205 表 C.0
# 本脚本覆盖：
#   1) KEM §4 满核（stable MULTI_INST）
#   2) SLH 表 A（shake+sha2 · N=1+40 · K=1）
#   3) SLH 表 B（shake+sha2 · N×K 链）
#
# 主口径一律 Host T_io；ΣTD 仍采，仅旁注。刷表见：
#   qa/2026-10/2026-10-26-待T_io重测清单.md
#
#   bash scripts/cannlab/which_npu.sh
#   bash scripts/cannlab/remasure_pending_tio.sh
#
set -uo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ -z "${ROOT:-}" ]]; then
  if [[ -d /mnt/workspace/ascendc ]]; then
    ROOT="/mnt/workspace/ascendc"
  else
    ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
  fi
fi
export ROOT
STAMP="${STAMP:-$(date -u +%Y%m%dT%H%M%SZ)}"
if [[ -d /mnt/workspace ]]; then
  OUT_ROOT="${OUT_ROOT:-/mnt/workspace/pending_tio_${STAMP}}"
else
  OUT_ROOT="${OUT_ROOT:-${ROOT}/user_data/pending_tio_${STAMP}}"
fi
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
export ASCEND_DEVICE_ID
mkdir -p "$OUT_ROOT"
echo "$OUT_ROOT" >"${OUT_ROOT%/*}/pending_tio_latest.path" 2>/dev/null || true
SUMMARY="$OUT_ROOT/SUMMARY.md"
{
  echo "# pending T_io remasure"
  echo "- stamp: ${STAMP}"
  echo "- ROOT=${ROOT}"
  echo "- ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- OUT_ROOT=${OUT_ROOT}"
  echo "- 主口径: Host T_io；ΣTD 旁注"
  echo
} >"$SUMMARY"

fail=0
run() {
  local name="$1"; shift
  local sub="$OUT_ROOT/$name"
  mkdir -p "$sub"
  echo "===== ${name} $(date -Is) =====" | tee -a "$SUMMARY"
  set +e
  env ROOT="$ROOT" OUT="$sub" ASCEND_DEVICE_ID="$ASCEND_DEVICE_ID" "$@"
  local rc=$?
  set +e
  echo "- ${name}: rc=${rc} OUT=${sub}" >>"$SUMMARY"
  if [[ $rc -ne 0 ]]; then
    fail=1
  fi
  return 0
}

# 1) KEM §4
run kem_fullchip bash "${ROOT}/scripts/cannlab/kem_fullchip_all_params_taskdur.sh"

# 2) SLH 表 A（N×K=1：N=1 + 满核）
run slh_a_shake env HASH=shake bash "${ROOT}/scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh"
run slh_a_sha2  env HASH=sha2  bash "${ROOT}/scripts/hidevlab/slhdsa_aiv_fullchip_taskdur.sh"

# 3) SLH 表 B（N×K 全参数链）
run slh_b env TREE=stable bash "${ROOT}/scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh"

echo "PENDING_TIO_DONE fail=${fail} OUT_ROOT=${OUT_ROOT}" | tee -a "$SUMMARY"
exit "$fail"
