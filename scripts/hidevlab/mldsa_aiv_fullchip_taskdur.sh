#!/usr/bin/env bash
# ML-DSA AIV · HiDevLab 满核 MULTI_INST · 主口径 T_io + 次指标 ΣTD
#
# 口径（对齐 F205 / qa/pqc_operators_perf_910B3.md）：
#   - blockDim=N；每 AIV 1 份完整算子（非 Host 串行×N）
#   - **主指标 = T_io**（非 profiler；input 已在 NPU → 标准输出 Host 可读）
#   - op/s = N / (T_io×1e-6)；η = T_io(N=1) / T_io(N=full)
#   - ΣTD 仍采 msprof，仅作设备分解；**禁** host wall；**禁** T(1)/N 假装 T(N)
#   - AIV 满核默认 N=40；本脚本只跑 aiv-ntt（Cube 满核见 mldsa_stable_cube_fullchip_taskdur.sh）
#
#   bash scripts/hidevlab/mldsa_aiv_fullchip_taskdur.sh
#   PS_LIST="44 65 87" OPS="keygen sign verify" NS_AIV="1 40"
#   TREE=stable|incubating|both  SKIP_BUILD=0
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/mldsa_aiv_fullchip_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-900}"
FULLCHIP_N="${FULLCHIP_N:-40}"
NS_AIV="${NS_AIV:-1 ${FULLCHIP_N}}"
PS_LIST="${PS_LIST:-44 65 87}"
OPS="${OPS:-keygen sign verify}"
TREE="${TREE:-stable}"   # stable | incubating | both
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
SKIP_BUILD="${SKIP_BUILD:-0}"
LOG="${OUT}/mldsa_aiv_fullchip.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== ML-DSA AIV fullchip lean start $(date -Is) ====="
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

echo -e "tree\tps\top\tN\tstatus\ttio_us\tlaunches\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"
{
  echo "# ML-DSA AIV 满核 · 主口径 T_io + 次指标 ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- TREE=${TREE} PS_LIST=${PS_LIST} OPS=${OPS}"
  echo "- NS_AIV=${NS_AIV} FULLCHIP_N=${FULLCHIP_N}"
  echo "- 语义：blockDim=N → N 个 AIV 各跑 1 份完整用例"
  echo "- 口径：**T_io** µs（正确性日志）；op/s=N/(T_io×1e-6)；η=T1/TN；ΣTD 旁注；**禁 host wall**"
  echo "- msprof=$(command -v msprof)"
  echo
  echo "| tree | ps | op | N | status | T_io (µs) | launches | ΣTD (µs) | η | op/s |"
  echo "|------|----|----|---|--------|----------:|---------:|---------:|--:|------:|"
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
  for b in \
    "${d}/out/bin/ascendc_kernels_bbit" \
    "${d}/ascendc_kernels_bbit" \
    "${d}/build/ascendc_kernels_bbit"
  do
    [[ -x "$b" ]] && { echo "$b"; return 0; }
  done
  return 1
}

case_path() {
  local tree="$1" ps="$2" op="$3"
  case "$tree" in
    stable)
      echo "${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/aiv-ntt/stable-fips204-mldsa-${op}-aiv-ntt-${ps}"
      ;;
    incubating)
      echo "${ROOT}/examples/incubating/ml-dsa/ml-dsa-${ps}/aiv-ntt/exp-fips204-mldsa-${op}-aiv-ntt-${ps}"
      ;;
    *) return 1 ;;
  esac
}

# T1 cache key: tree_ps_op
declare -A T1_MAP=()

run_one() {
  local tree="$1" ps="$2" op="$3" n="$4"
  local case tag log lean st tio launches td eta ops rc=1 bin work lean_case
  case="$(case_path "$tree" "$ps" "$op")"
  tag="${tree}_${ps}_${op}_mi${n}"
  log="$OUT/${tag}.log"
  lean="$OUT/lean/${tag}"
  st="FAIL"
  tio="NA"
  launches="NA"
  td="NA"
  eta="NA"
  ops="NA"
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Is) ====="

  if [[ ! -d "$case" ]]; then
    echo "FAIL ${tag} missing ${case}"
    echo -e "${tree}\t${ps}\t${op}\t${n}\tMISS\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "| ${tree} | ${ps} | ${op} | ${n} | MISS | NA | NA | NA | NA | NA |" >>"$SUMMARY"
    return 1
  fi

  local need_build=0
  if ! bin="$(find_bin "$case")"; then
    need_build=1
  elif [[ "$SKIP_BUILD" != "1" && "$SKIP_CORRECTNESS" != "1" ]]; then
    need_build=0
  fi

  if [[ "$SKIP_CORRECTNESS" != "1" ]]; then
    (
      cd "$case" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
      export MULTI_INST="$n" RUN_ITERS=1
      export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
      if [[ "$need_build" == "1" ]] || [[ ! -x "$(find_bin "$case" 2>/dev/null || true)" ]]; then
        :
      fi
      timeout --foreground -k 20 "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
    ) >"$log" 2>&1
    rc=$?
    if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
      st="PASS"
    else
      st="FAIL"
      echo "FAIL ${tag} correctness rc=${rc}"
      echo -e "${tree}\t${ps}\t${op}\t${n}\t${st}\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
      echo "| ${tree} | ${ps} | ${op} | ${n} | ${st} | NA | NA | NA | NA | NA |" >>"$SUMMARY"
      return 1
    fi
    read -r tio launches _ninst tpipe < <(python3 "${ROOT}/scripts/cannlab/parse_tio_from_log.py" "$log") || true
    bin="$(find_bin "$case")" || { echo "FAIL ${tag} no_bin"; return 1; }
  else
    st="SKIP_CORR"
    : >"$log"
    bin="$(find_bin "$case")" || { echo "FAIL ${tag} no_bin"; return 1; }
  fi

  work="$OUT/_prof_${tag}"
  rm -rf "$work"
  mkdir -p "$work"
  (
    cd "$case" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1
    export MULTI_INST="$n" RUN_ITERS=1
    export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
    export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
    cp -f "$bin" ./ascendc_kernels_bbit
    chmod +x ./ascendc_kernels_bbit
    mkdir -p input output
    if [[ -f scripts/gen_data.py ]]; then
      MULTI_INST="$n" RUN_ITERS=1 VERIFY_TC=accept python3 scripts/gen_data.py >>"$log" 2>&1 || true
    fi
    local prof_out="${work}/msprof_raw"
    mkdir -p "$prof_out"
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="./ascendc_kernels_bbit" --output="$prof_out" --export=on \
      >"${lean}/msprof.log" 2>&1
  )
  lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  if [[ -n "${lean_case}" ]]; then
    cp -a "$lean_case" "$lean/" 2>/dev/null || true
    td="$(extract_taskdur "$lean")"
  else
    echo "${tag}: no PROF_* (see ${lean}/msprof.log)"
    tail -30 "${lean}/msprof.log" 2>/dev/null || true
  fi

  # 吞吐/η 用 T_io；无 T_io 时不回退到 ΣTD 冒充主口径
  if [[ "$tio" != "NA" ]]; then
    local t1_key="${tree}_${ps}_${op}"
    if [[ "$n" == "1" ]]; then
      T1_MAP["$t1_key"]="$tio"
    fi
    if [[ -n "${T1_MAP[$t1_key]:-}" ]]; then
      eta="$(python3 -c "print(f'{float(\"${T1_MAP[$t1_key]}\")/float(\"$tio\"):.4f}')" 2>/dev/null || echo NA)"
    fi
    ops="$(python3 -c "print(round(float(\"$n\")/(float(\"$tio\")*1e-6)))" 2>/dev/null || echo NA)"
    [[ "$st" == "SKIP_CORR" ]] || st="PASS"
  elif [[ "$st" == "PASS" ]]; then
    st="TIO_FAIL"
  fi

  echo -e "${tree}\t${ps}\t${op}\t${n}\t${st}\t${tio}\t${launches}\t${td}\t${eta}\t${ops}\t${log}" >>"$TSV"
  echo "| ${tree} | ${ps} | ${op} | ${n} | ${st} | ${tio} | ${launches} | ${td} | ${eta} | ${ops} |" >>"$SUMMARY"
  echo "RESULT ${tag} ${st} T_io=${tio} µs launches=${launches} ΣTD=${td} µs η=${eta} op/s=${ops}"
  [[ "$st" == "PASS" || "$st" == "SKIP_CORR" ]]
}

trees=()
case "$TREE" in
  stable) trees=(stable) ;;
  incubating) trees=(incubating) ;;
  both) trees=(stable incubating) ;;
  *) echo "FATAL: TREE=${TREE}"; exit 2 ;;
esac

fail=0
pass=0
# 先全部 N=1，再满核（早失败；且保证 T1 可算 η）
ordered_ns=()
for n in $NS_AIV; do ordered_ns+=("$n"); done

for n in "${ordered_ns[@]}"; do
  for tree in "${trees[@]}"; do
    for ps in $PS_LIST; do
      for op in $OPS; do
        if run_one "$tree" "$ps" "$op" "$n"; then
          pass=$((pass + 1))
        else
          fail=$((fail + 1))
        fi
      done
    done
  done
done

{
  echo
  echo "## results.tsv"
  echo '```'
  cat "$TSV"
  echo '```'
  echo
  echo "MLDSA_AIV_FULLCHIP_DONE pass=${pass} fail=${fail} $(date -Is)"
  echo "OUT=${OUT}"
  echo
  echo "> Cube 满核：见 scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh（stable cube · N≤20）。"
} >>"$SUMMARY"

echo "MLDSA_AIV_FULLCHIP_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$fail"
