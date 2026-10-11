#!/usr/bin/env bash
# SHA2 优化图谱矩阵：S0/S1/S3/S4/B0/MB4/MB8/PI/AIV/H512 × CPU+SIM
# 用法：bash scripts/run_sha2_opt_matrix.sh
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO="$(cd "${ROOT}/../.." && pwd)"
OUT_DIR="/opt/cursor/artifacts/sha2-opt-matrix"
mkdir -p "${OUT_DIR}"
SUMMARY="${OUT_DIR}/summary.tsv"
REPO_COPY="${REPO}/qa/2026-10/artifacts-sha2-opt-matrix-summary.tsv"
echo -e "mode\tcase\trun\trc\ttick\tlog" > "${SUMMARY}"

# mode:case（空 case=用 gen_data 默认）
ROWS=(
  "s0:"
  "s1:"
  "s3:"
  "s4:"
  "b0:"
  "b0:batch32_short"
  "mb4:"
  "mb8:"
  "pi:"
  "aiv:"
  "h512:"
)

extract_tick() {
  local log="$1"
  grep -E 'Total tick:' "${log}" 2>/dev/null | tail -1 | awk -F: '{gsub(/ /,"",$2); print $2+0}'
}

run_one() {
  local mode="$1" case_override="$2" run="$3"
  local tag="${mode}_${run}"
  if [[ -n "${case_override}" ]]; then
    tag="${mode}_${case_override}_${run}"
  fi
  local log="${OUT_DIR}/${tag}.log"
  echo "=== ${tag} ==="
  set +e
  (
    cd "${ROOT}"
    export SHA2_MODE="${mode}"
    if [[ -n "${case_override}" ]]; then
      export SHA2_CASE="${case_override}"
    else
      unset SHA2_CASE || true
    fi
    export SHA2_BLOCK_DIM="${SHA2_BLOCK_DIM:-8}"
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-600}"
    bash run.sh -r "${run}" -v Ascend910B4
  ) >"${log}" 2>&1
  local rc=$?
  set -e
  local tick="NA"
  if [[ "${run}" == "sim" ]]; then
    tick="$(extract_tick "${log}" || true)"
    [[ -n "${tick}" ]] || tick="NA"
  fi
  local case_name
  case_name="$(grep -E '\[gen_data\] SHA2_MODE=' "${log}" 2>/dev/null | tail -1 | sed -n 's/.*SHA2_CASE=\([^ ]*\).*/\1/p')"
  [[ -n "${case_name}" ]] || case_name="${case_override:-?}"
  echo -e "${mode}\t${case_name}\t${run}\t${rc}\t${tick}\t${tag}.log" >> "${SUMMARY}"
  echo "[matrix] ${tag} rc=${rc} tick=${tick} case=${case_name}"
  return "${rc}"
}

fail=0
for row in "${ROWS[@]}"; do
  mode="${row%%:*}"
  case_override="${row#*:}"
  run_one "${mode}" "${case_override}" cpu || fail=1
done
for row in "${ROWS[@]}"; do
  mode="${row%%:*}"
  case_override="${row#*:}"
  run_one "${mode}" "${case_override}" sim || fail=1
done

cp -f "${SUMMARY}" "${REPO_COPY}"
echo "[matrix] done fail=${fail} summary=${SUMMARY}"
cat "${SUMMARY}"
exit "${fail}"
