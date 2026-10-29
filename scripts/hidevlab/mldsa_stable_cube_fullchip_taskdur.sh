#!/usr/bin/env bash
# ML-DSA stable Cube · HiDevLab 单核+满核 · 主口径 T_io + 次指标 ΣTD
#
# 树：examples/stable/ml-dsa/ml-dsa-{44,65,87}/cube-ntt/stable-fips204-mldsa-{op}-cube-ntt-{ps}
# 口径：
#   - N=1：blockDim=16 BAT 并行（单例）
#   - N>1：blockDim=N 每 AIC 串行 BAT（满核≤20）
#   - **主=T_io**（非 profiler）；op/s=N/(T_io×1e-6)；η=T_io(1)/T_io(N)；ΣTD 旁注；禁 host wall
#
#   bash scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh
#   PS_LIST="44 65 87" OPS="keygen sign verify" NS_CUBE="1 20"
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/mldsa_stable_cube_fullchip_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_CASE="${BUDGET_CASE:-2400}"
BUDGET_PROF="${BUDGET_PROF:-1200}"
FULLCHIP_N="${FULLCHIP_N:-20}"
NS_CUBE="${NS_CUBE:-1 ${FULLCHIP_N}}"
PS_LIST="${PS_LIST:-44 65 87}"
OPS="${OPS:-keygen sign verify}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
LOG="${OUT}/mldsa_stable_cube_fullchip.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== ML-DSA stable Cube fullchip lean start $(date -Is) ====="
echo "OUT=${OUT}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /usr/local/Ascend/cann/set_env.sh 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1 CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

if ! command -v msprof >/dev/null 2>&1; then
  echo "FATAL: msprof missing"; exit 3
fi

echo -e "ps\top\tN\tstatus\ttio_us\tlaunches\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"
{
  echo "# ML-DSA stable Cube · 单核+满核 · 主口径 T_io + 次指标 ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- 树：examples/stable/.../cube-ntt/stable-fips204-mldsa-{op}-cube-ntt-{ps}"
  echo "- NS_CUBE=${NS_CUBE} FULLCHIP_N=${FULLCHIP_N}"
  echo "- N=1 bat16；N>1 serial-bat-per-aic；**T_io** 主口径；op/s=N/(T_io×1e-6)；禁 host wall"
  echo
  echo "| ps | op | N | status | T_io (µs) | launches | ΣTD (µs) | η | op/s |"
  echo "|----|----|---|--------|----------:|---------:|---------:|--:|------:|"
} >"$SUMMARY"

extract_taskdur() {
  local lean_case="$1"
  python3 - "$lean_case" <<'PY'
import csv, glob, os, sys
case = sys.argv[1]
paths = sorted(glob.glob(os.path.join(case, "**", "op_summary*.csv"), recursive=True))
if not paths:
    print("NA"); raise SystemExit(0)
total = 0.0
with open(paths[-1], newline="", encoding="utf-8", errors="replace") as f:
    r = csv.DictReader(f)
    for row in r:
        for k in ("Task Duration(us)", "Task Duration(µs)", "Task Duration"):
            if k in row and row[k]:
                try:
                    total += float(str(row[k]).replace(",", "").split()[0])
                except ValueError:
                    pass
                break
print(f"{total:.3f}" if total > 0 else "NA")
PY
}

find_bin() {
  local d="$1" b
  for b in "${d}/out/bin/ascendc_kernels_bbit" "${d}/ascendc_kernels_bbit" "${d}/build/ascendc_kernels_bbit"; do
    [[ -x "$b" ]] && { echo "$b"; return 0; }
  done
  return 1
}

case_path() {
  local ps="$1" op="$2"
  echo "${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/cube-ntt/stable-fips204-mldsa-${op}-cube-ntt-${ps}"
}

declare -A T1_MAP=()

run_one() {
  local ps="$1" op="$2" n="$3"
  local case tag log lean st td eta ops rc=1 bin work lean_case
  case="$(case_path "$ps" "$op")"
  tag="stable_cube_${ps}_${op}_mi${n}"
  log="$OUT/${tag}.log"
  lean="$OUT/lean/${tag}"
  st="FAIL"; tio="NA"; launches="NA"; td="NA"; eta="NA"; ops="NA"
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Is) ====="

  if [[ ! -d "$case" ]]; then
    echo "FAIL ${tag} missing ${case}"
    echo -e "${ps}\t${op}\t${n}\tMISS\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${ps} | ${op} | ${n} | MISS | NA | NA | NA | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  if [[ "$SKIP_CORRECTNESS" != "1" ]]; then
    (
      cd "$case" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
      export MULTI_INST="$n" RUN_ITERS=1 VERIFY_TC=accept
      rm -rf build out ascendc_kernels_bbit
      timeout --foreground -k 20 "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
    ) >"$log" 2>&1
    rc=$?
    if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
      st="PASS"
    else
      st="FAIL"
      echo "FAIL ${tag} correctness rc=${rc}"
      tail -40 "$log" || true
      echo -e "${ps}\t${op}\t${n}\t${st}\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
      echo "| ${ps} | ${op} | ${n} | ${st} | NA | NA | NA | NA | NA |" >>"$SUMMARY"
      return 1
    fi
    read -r tio launches _ninst tpipe < <(python3 "${ROOT}/scripts/cannlab/parse_tio_from_log.py" "$log") || true
    bin="$(find_bin "$case")" || { echo "FAIL ${tag} no_bin"; return 1; }
  else
    st="SKIP_CORR"; : >"$log"
    bin="$(find_bin "$case")" || { echo "FAIL ${tag} no_bin"; return 1; }
  fi

  work="$OUT/_prof_${tag}"
  rm -rf "$work"; mkdir -p "$work"
  (
    cd "$case" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1
    export MULTI_INST="$n" RUN_ITERS=1 VERIFY_TC=accept
    export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
    cp -f "$bin" ./ascendc_kernels_bbit; chmod +x ./ascendc_kernels_bbit
    mkdir -p input output
    [[ -f scripts/gen_data.py ]] && MULTI_INST="$n" RUN_ITERS=1 VERIFY_TC=accept python3 scripts/gen_data.py >>"$log" 2>&1 || true
    [[ -f scripts/gen_cube_luts.py ]] && python3 scripts/gen_cube_luts.py >>"$log" 2>&1 || true
    local prof_out="${work}/msprof_raw"; mkdir -p "$prof_out"
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="./ascendc_kernels_bbit" --output="$prof_out" --export=on \
      >"${lean}/msprof.log" 2>&1
  )
  lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  if [[ -n "${lean_case}" ]]; then
    cp -a "$lean_case" "$lean/" 2>/dev/null || true
    td="$(extract_taskdur "$lean")"
  else
    echo "${tag}: no PROF_*"; tail -30 "${lean}/msprof.log" 2>/dev/null || true
  fi

  if [[ "$tio" != "NA" ]]; then
    local t1_key="${ps}_${op}"
    [[ "$n" == "1" ]] && T1_MAP["$t1_key"]="$tio"
    if [[ -n "${T1_MAP[$t1_key]:-}" ]]; then
      eta="$(python3 -c "print(f'{float(\"${T1_MAP[$t1_key]}\")/float(\"$tio\"):.4f}')" 2>/dev/null || echo NA)"
    fi
    ops="$(python3 -c "print(round(float(\"$n\")/(float(\"$tio\")*1e-6)))" 2>/dev/null || echo NA)"
    [[ "$st" == "SKIP_CORR" ]] || st="PASS"
  elif [[ "$st" == "PASS" ]]; then
    st="TIO_FAIL"
  fi

  echo -e "${ps}\t${op}\t${n}\t${st}\t${tio}\t${launches}\t${td}\t${eta}\t${ops}\t${log}" >>"$TSV"
  echo "| ${ps} | ${op} | ${n} | ${st} | ${tio} | ${launches} | ${td} | ${eta} | ${ops} |" >>"$SUMMARY"
  echo "RESULT ${tag} ${st} T_io=${tio} µs launches=${launches} ΣTD=${td} µs η=${eta} op/s=${ops}"
  [[ "$st" == "PASS" || "$st" == "SKIP_CORR" ]]
}

fail=0; pass=0
ordered_ns=(); for n in $NS_CUBE; do ordered_ns+=("$n"); done
for n in "${ordered_ns[@]}"; do
  for ps in $PS_LIST; do
    for op in $OPS; do
      if run_one "$ps" "$op" "$n"; then pass=$((pass+1)); else fail=$((fail+1)); fi
    done
  done
done

{
  echo; echo "## results.tsv"; echo '```'; cat "$TSV"; echo '```'
  echo; echo "MLDSA_STABLE_CUBE_FULLCHIP_DONE pass=${pass} fail=${fail} $(date -Is)"
  echo "OUT=${OUT}"
} >>"$SUMMARY"

echo "MLDSA_STABLE_CUBE_FULLCHIP_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$fail"
