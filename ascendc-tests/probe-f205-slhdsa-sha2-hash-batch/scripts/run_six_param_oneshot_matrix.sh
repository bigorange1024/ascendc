#!/usr/bin/env bash
# 6×SHA2 参数组 · 单核 HashF OneShot：单用例(batch=1) + Batch(batch=35) · CPU 正确性 → SIM ticks
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO="$(cd "${ROOT}/../.." && pwd)"
OUT_DIR="/opt/cursor/artifacts/sha2-six-param-oneshot-matrix"
mkdir -p "${OUT_DIR}"
SUMMARY="${OUT_DIR}/summary.tsv"
REPO_COPY="${REPO}/qa/2026-10/artifacts-sha2-six-param-oneshot-summary.tsv"
echo -e "param\tn\tmode\tbatch\trun\trc\ttick\tlog" > "${SUMMARY}"

PARAMS=(128s 128f 192s 192f 256s 256f)
BATCH_N=35

extract_tick() {
  local log="$1"
  grep -E 'Total tick:' "${log}" 2>/dev/null | tail -1 | awk -F: '{gsub(/ /,"",$2); print $2+0}'
}

run_one() {
  local param="$1" batch="$2" mode="$3" run="$4"
  local tag="${param}_b${batch}_${mode}_${run}"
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
  local tick="NA"
  if [[ "${run}" == "sim" ]]; then
    tick="$(extract_tick "${log}" || true)"
    [[ -n "${tick}" ]] || tick="NA"
  fi
  local n
  case "${param}" in
  128*) n=16 ;;
  192*) n=24 ;;
  256*) n=32 ;;
  esac
  echo -e "${param}\t${n}\t${mode}\t${batch}\t${run}\t${rc}\t${tick}\t${tag}.log" >> "${SUMMARY}"
  echo "[matrix] ${tag} rc=${rc} tick=${tick}"
  return "${rc}"
}

fail=0
echo "----- CPU correctness (batch=1 then 35) -----"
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

echo "----- SIM ticks (after CPU green) -----"
for param in "${PARAMS[@]}"; do
  run_one "${param}" 1 single sim || fail=1
  run_one "${param}" "${BATCH_N}" batch sim || fail=1
done

cp -f "${SUMMARY}" "${REPO_COPY}"
echo "[matrix] done fail=${fail} summary=${SUMMARY}"
cat "${SUMMARY}"
exit "${fail}"
