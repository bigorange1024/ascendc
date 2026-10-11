#!/usr/bin/env bash
# 6×SHA2 参数组 · HashF Bridge：CPU（必跑）+ 可选 SIM · vs liboqs h_f
#   INCLUDE_SIM=1 bash scripts/run_six_param_liboqs_matrix.sh
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO="$(cd "${ROOT}/../.." && pwd)"
OUT_DIR="/opt/cursor/artifacts/sha2-hash-batch-liboqs-matrix"
mkdir -p "${OUT_DIR}"
SUMMARY="${OUT_DIR}/summary.tsv"
REPO_COPY="${REPO}/qa/2026-10/artifacts-sha2-hash-batch-liboqs-summary.tsv"
echo -e "param\tn\tmode\tbatch\trun\trc\tnote\tlog" > "${SUMMARY}"

PARAMS=(128s 128f 192s 192f 256s 256f)
BATCH_N=35
INCLUDE_SIM="${INCLUDE_SIM:-0}"

run_one() {
  local param="$1" batch="$2" mode="$3" run="$4"
  local tag="${param}_b${batch}_${mode}_${run}_liboqs"
  local log="${OUT_DIR}/${tag}.log"
  echo "=== ${tag} ==="
  set +e
  (
    cd "${ROOT}"
    export SLH_PROBE=bridge_oneshot
    export SLH_PARAM="${param}"
    export SLH_BATCH="${batch}"
    export KERNEL_COMPUTE_BUDGET_SEC="${KERNEL_COMPUTE_BUDGET_SEC:-600}"
    bash run.sh -r "${run}" -v Ascend910B4
  ) >"${log}" 2>&1
  local rc=$?
  set -e
  local note="NA"
  if grep -q 'hashlib == liboqs HashF' "${log}"; then
    note="hashlib==liboqs"
  fi
  if grep -q 'golden_y == liboqs h_f' "${log}"; then
    note="${note};verify_liboqs"
  fi
  if grep -q 'vs=liboqs+hashlib' "${log}"; then
    note="${note};PASS"
  fi
  local n
  case "${param}" in
  128*) n=16 ;;
  192*) n=24 ;;
  256*) n=32 ;;
  esac
  echo -e "${param}\t${n}\t${mode}\t${batch}\t${run}\t${rc}\t${note}\t${tag}.log" >> "${SUMMARY}"
  echo "[matrix] ${tag} rc=${rc} note=${note}"
  return "${rc}"
}

fail=0
echo "----- CPU vs liboqs (batch=1 then 35) -----"
for param in "${PARAMS[@]}"; do
  run_one "${param}" 1 single cpu || fail=1
  run_one "${param}" "${BATCH_N}" batch cpu || fail=1
done

if [[ "${fail}" -ne 0 ]]; then
  echo "[matrix] CPU failed; skip SIM"
  cp -f "${SUMMARY}" "${REPO_COPY}"
  cat "${SUMMARY}"
  exit "${fail}"
fi

if [[ "${INCLUDE_SIM}" == "1" ]]; then
  echo "----- SIM vs liboqs (embedded golden = liboqs) -----"
  for param in "${PARAMS[@]}"; do
    run_one "${param}" 1 single sim || fail=1
    run_one "${param}" "${BATCH_N}" batch sim || fail=1
  done
fi

cp -f "${SUMMARY}" "${REPO_COPY}"
echo "[matrix] done fail=${fail} summary=${SUMMARY}"
cat "${SUMMARY}"
exit "${fail}"
