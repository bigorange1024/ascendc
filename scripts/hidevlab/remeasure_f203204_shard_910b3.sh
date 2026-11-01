#!/usr/bin/env bash
# remasure_f203204_shard_910b3.sh — 在 Ascend910B3 上重测 2026-11-01 作废清单（全量）
#
# 背景：2026-11-01 HiDevLab 实为 910B2；用户钉性能表只认 910B3，B2 数不作数。
# 日日志：qa/2026-11/2026-11-02-HiDevLab-910B2实测作废与910B3重测准备.md
#
# 用法（真机已 READY · ASCEND_DEVICE_ID=0）：
#   bash scripts/hidevlab/remeasure_f203204_shard_910b3.sh
#   STEPS="A C E" bash scripts/hidevlab/remeasure_f203204_shard_910b3.sh   # 子集
#   FORCE_SOC=1 ...   # 跳过 npu-smi 校验（不推荐）
#
# 步：
#   A  DSA shard @16 · base+lean+T_pipe（9 ops）
#   B  DSA shard N=4/8 T_pipe 扫点
#   C  KEM Â T_pipe+lean ×9（最优 N=k²）
#   D  KEM Â T_io 对照（可选）
#   E  Cube KeyGen lean N=1/20 ×3（盖 §4 †）
#
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${REPO_ROOT}"

export SOC_VERSION="${SOC_VERSION:-Ascend910B3}"
export ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
STEPS="${STEPS:-A B C D E}"
FORCE_SOC="${FORCE_SOC:-0}"
STAMP="${STAMP:-$(date -u +%Y%m%dT%H%M%SZ)}"
# CANNLab 默认 /mnt/workspace；HiDevLab 可 OUT_ROOT=/workspace/user_data/...
if [[ -d /mnt/workspace ]]; then
  OUT_ROOT="${OUT_ROOT:-/mnt/workspace/remeasure_910b3_${STAMP}}"
else
  OUT_ROOT="${OUT_ROOT:-/workspace/user_data/remeasure_910b3_${STAMP}}"
fi
mkdir -p "${OUT_ROOT}"
MASTER_LOG="${OUT_ROOT}/master.log"
exec > >(tee -a "${MASTER_LOG}") 2>&1

echo "===== remasure F203/F204 → 910B3  start $(date -Is) ====="
echo "OUT_ROOT=${OUT_ROOT} SOC_VERSION=${SOC_VERSION} STEPS=${STEPS}"
echo "tip=$(git rev-parse --short HEAD 2>/dev/null || echo '?')"

assert_910b3() {
  if [[ "${FORCE_SOC}" == "1" ]]; then
    echo "[warn] FORCE_SOC=1 — skip npu-smi gate"
    return 0
  fi
  if ! command -v npu-smi >/dev/null 2>&1; then
    echo "[FAIL] npu-smi missing; refuse to run without SoC check" >&2
    exit 2
  fi
  # CANNLab/HiDevLab：npu-smi 依赖 driver libc_sec
  export LD_LIBRARY_PATH="/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}"
  local info
  info="$(npu-smi info 2>/dev/null || true)"
  printf '%s\n' "${info}" | head -60 | tee "${OUT_ROOT}/npu-smi.head.txt"
  if ! printf '%s' "${info}" | grep -Eqi '910B3|Ascend910B3'; then
    echo "[FAIL] npu-smi Name 未含 910B3（拒绝误采）。若确为 910B3 可 FORCE_SOC=1。" >&2
    if printf '%s' "${info}" | grep -Eqi '910B2|Ascend910B2'; then
      echo "[FAIL] 检测到 910B2 — 按政策不作数，退出。" >&2
    fi
    exit 3
  fi
  if [[ "${SOC_VERSION}" != "Ascend910B3" ]]; then
    echo "[FAIL] SOC_VERSION=${SOC_VERSION} 必须为 Ascend910B3" >&2
    exit 4
  fi
  echo "[ok] SoC gate: 910B3"
}

run_step() {
  local id="$1"
  shift
  echo
  echo "===== STEP ${id} $(date -Is) ====="
  "$@"
  echo "===== STEP ${id} done $(date -Is) ====="
}

assert_910b3

for s in ${STEPS}; do
  case "${s}" in
    A|a)
      run_step A env \
        ROOT="${REPO_ROOT}" \
        OUT="${OUT_ROOT}/A_dsa_shard_n16" \
        SOC_VERSION=Ascend910B3 \
        ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
        PS_LIST="44 65 87" OPS="keygen sign verify" \
        NS_SHARD="16" RUN_BASELINE=1 SKIP_LEAN=0 PRIORITY=keygen-first \
        bash "${REPO_ROOT}/scripts/hidevlab/mldsa_shard_single_inst_npu.sh"
      ;;
    B|b)
      run_step B env \
        ROOT="${REPO_ROOT}" \
        OUT="${OUT_ROOT}/B_dsa_shard_n48" \
        SOC_VERSION=Ascend910B3 \
        ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
        PS_LIST="44 65 87" OPS="keygen sign verify" \
        NS_SHARD="4 8" RUN_BASELINE=0 SKIP_LEAN=1 PRIORITY=keygen-first \
        bash "${REPO_ROOT}/scripts/hidevlab/mldsa_shard_single_inst_npu.sh"
      ;;
    C|c)
      run_step C env \
        OUT_DIR="${OUT_ROOT}/C_kem_ashard_tpipe_lean" \
        SOC_VERSION=Ascend910B3 \
        ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
        RUN_BASELINE=0 SKIP_LEAN=0 \
        OPS="keygen encaps decaps" PARAMS="512 768 1024" \
        bash "${REPO_ROOT}/scripts/hidevlab/mlkem_ashard_npu_tpipe_lean.sh"
      ;;
    D|d)
      run_step D env \
        OUT_DIR="${OUT_ROOT}/D_kem_ashard_tio" \
        SOC_VERSION=Ascend910B3 \
        ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
        OPS="keygen encaps decaps" PARAMS="512 768 1024" \
        bash "${REPO_ROOT}/scripts/hidevlab/mlkem_ashard_npu_tio.sh"
      ;;
    E|e)
      # Cube KeyGen 满核：N=1/20 · lean ΣTD 次指标（盖 §4 †）
      for param in 512 768 1024; do
        run_step "E-${param}" env \
          ROOT="${REPO_ROOT}" \
          OUT="${OUT_ROOT}/E_cube_kg_${param}" \
          SOC_VERSION=Ascend910B3 \
          ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
          PARAM="${param}" OP=keygen ROUTES=cube \
          NS_CUBE="1 20" NS_AIV="" \
          bash "${REPO_ROOT}/scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh"
      done
      ;;
    *)
      echo "[FAIL] unknown STEP=${s} (want A|B|C|D|E)" >&2
      exit 5
      ;;
  esac
done

{
  echo "# remasure 910B3 SUMMARY"
  echo "- stamp: ${STAMP}"
  echo "- tip: $(git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SOC_VERSION=${SOC_VERSION} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- STEPS=${STEPS}"
  echo "- OUT_ROOT=${OUT_ROOT}"
  echo
  echo "完成后：把 TSV 写入 by-route §7/§8 与（若适用）_910B3 §4 †；关闭 TODO T-remeasure-910b3。"
} | tee "${OUT_ROOT}/SUMMARY.md"

echo "===== remasure ALL requested steps done $(date -Is) ====="
