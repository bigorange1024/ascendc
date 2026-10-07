#!/usr/bin/env bash
# ML-DSA stable cube-ntt · CPU + SIM_DIRECT accept (+ Verify reject)
set -uo pipefail
ROOT="${ROOT:-/workspace}"
OUT="${OUT:-/opt/cursor/artifacts/mldsa_cube_stable_cpu_sim_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B4}"
BUDGET_CPU="${BUDGET_CPU:-1200}"
BUDGET_SIM="${BUDGET_SIM:-7200}"
PS_LIST="${PS_LIST:-44 65 87}"
OPS="${OPS:-keygen sign verify}"
mkdir -p "$OUT"
TSV="$OUT/results.tsv"
LOG="$OUT/matrix.log"
exec > >(tee -a "$LOG") 2>&1

echo "===== mldsa cube stable CPU+SIM start $(date -Is) ====="
echo "OUT=$OUT"

set +u
# shellcheck disable=SC1091
source /home/ubuntu/Ascend/cann/set_env.sh 2>/dev/null \
  || source /home/ubuntu/Ascend/cann-9.0.0/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null || true
set -u
export ASCENDC_CASE_SUPPORTS_NPU=1 CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

echo -e "ps\top\tmode\ttc\tstatus\tlog" >"$TSV"
pass=0; fail=0

run_one() {
  local ps=$1 op=$2 mode=$3 tc=${4:-accept}
  local case tag log st rc=1
  case="${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/cube-ntt/stable-fips204-mldsa-${op}-cube-ntt-${ps}"
  tag="${ps}_${op}_${mode}_${tc}"
  log="$OUT/${tag}.log"
  st="FAIL"
  echo "===== ${tag} $(date -Is) ====="
  if [[ ! -d "$case" ]]; then
    echo -e "${ps}\t${op}\t${mode}\t${tc}\tMISS\t${log}" >>"$TSV"
    fail=$((fail+1)); return 1
  fi
  (
    cd "$case" || exit 91
    export MULTI_INST=1 RUN_ITERS=1 VERIFY_TC="$tc"
    rm -rf build out ascendc_kernels_bbit input output
    local budget=$BUDGET_CPU
    [[ "$mode" == "sim" ]] && budget=$BUDGET_SIM
    if [[ "$mode" == "sim" ]]; then
      export SIM_DIRECT=1
      timeout --foreground -k 30 "$budget" bash run.sh -r sim -v "$SOC"
    else
      timeout --foreground -k 30 "$budget" bash run.sh -r cpu -v "$SOC"
    fi
  ) >"$log" 2>&1
  rc=$?
  if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
    st="PASS"; pass=$((pass+1))
  else
    st="FAIL"; fail=$((fail+1))
    echo "FAIL ${tag} rc=${rc}"; tail -30 "$log" || true
  fi
  echo -e "${ps}\t${op}\t${mode}\t${tc}\t${st}\t${log}" >>"$TSV"
  echo "RESULT ${tag} ${st}"
  [[ "$st" == "PASS" ]]
}

# Phase 1: all CPU accept
for ps in $PS_LIST; do
  for op in $OPS; do
    run_one "$ps" "$op" cpu accept || true
  done
done
# Phase 1b: Verify CPU reject
for ps in $PS_LIST; do
  run_one "$ps" verify cpu reject || true
done

# Phase 2: all SIM accept
for ps in $PS_LIST; do
  for op in $OPS; do
    run_one "$ps" "$op" sim accept || true
  done
done
# Phase 2b: Verify SIM reject
for ps in $PS_LIST; do
  run_one "$ps" verify sim reject || true
done

{
  echo "# ML-DSA stable cube CPU+SIM"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=$SOC"
  echo "- pass=$pass fail=$fail"
  echo
  echo '```'
  cat "$TSV"
  echo '```'
  echo
  echo "MLDSA_CUBE_STABLE_CPU_SIM_DONE pass=${pass} fail=${fail} $(date -Is)"
} >"$OUT/SUMMARY.md"

echo "MLDSA_CUBE_STABLE_CPU_SIM_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$fail"
