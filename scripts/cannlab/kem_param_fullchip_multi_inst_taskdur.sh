#!/usr/bin/env bash
# kem_param_fullchip_multi_inst_taskdur.sh — 单参数组满核多实例（stable · T_io 主口径）
#
#   PARAM=512|768|1024 OP=keygen|encaps|decaps \
#     bash scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh
#
# 路径：examples/stable/ml-kem/...（不再用 ascendc-tests history 探针）
# 口径（对齐 F205 / DSA / qa/pqc_operators_perf_910B3.md）：
#   - blockDim=N；每 AIV/AIC 1 份完整算子（非 Host 串行×N）
#   - **主指标 = T_io**（正确性日志 `[T_io]`）；ΣTD 次指标
#   - op/s = N/(T_io×1e-6)；η = T_io(N=1)/T_io(N)
#   - AIV 满核默认 N∈{1,40}；Cube N∈{1,20}
#
set -uo pipefail
ROOT="${ROOT:-/mnt/workspace/ascendc}"
PARAM="${PARAM:?PARAM=512|768|1024 required}"
OP="${OP:-keygen}"
OUT="${OUT:-/mnt/workspace/kem${PARAM}_${OP}_fullchip_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
ROUTES="${ROUTES:-aiv cube}"
NS_AIV="${NS_AIV:-1 40}"
NS_CUBE="${NS_CUBE:-1 20}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-1200}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
LOG="$OUT/run.log"
exec > >(tee -a "$LOG") 2>&1

echo -e "op\troute\tN\tstatus\ttio_us\tlaunches\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"

k_suffix() {
  case "$PARAM" in
    512) echo "k2" ;;
    768) echo "k3" ;;
    1024) echo "k4" ;;
    *) echo ""; return 1 ;;
  esac
}

case_dir() {
  local route="$1"
  local ks
  ks="$(k_suffix)" || { echo ""; return 1; }
  local parent="${ROOT}/examples/stable/ml-kem/ml-kem-${PARAM}/${route}-ntt"
  local d
  d="$(find "$parent" -maxdepth 1 -type d -name "stable-fips203-mlkem-kem-${OP}-${route}-ntt-${ks}" 2>/dev/null | head -1)"
  echo "${d:-}"
}

export LD_LIBRARY_PATH="/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}"
set +u
# shellcheck disable=SC1091
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null \
  || true
# shellcheck disable=SC1091
source "${ROOT}/scripts/env.sh" 2>/dev/null || true
set -u
export CANNLAB=1 NPU_SINGLE_CARD=1 ASCEND_DEVICE_ID ASCENDC_CASE_SUPPORTS_NPU=1
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/home/developer/Ascend/ascend-toolkit/latest/tools/profiler/bin:${PATH}"

{
  echo "# KEM-${PARAM} ${OP} 满卡多实例 · 主口径 T_io + 次指标 ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- OP=${OP} PARAM=${PARAM}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- ROUTES=${ROUTES}"
  echo "- NS_AIV=${NS_AIV} · NS_CUBE=${NS_CUBE}"
  echo "- tree: examples/stable/ml-kem（MULTI_INST + [T_io]）"
  echo "- 模型：blockDim=N · 每槽 1 完整算子 · 1 launch"
  echo "- 口径：**T_io** µs；op/s=N/(T_io×1e-6)；η=T1/TN；ΣTD 旁注；**禁 host wall**；**禁** T(1)/N 假装 T(N)"
  echo "- SKIP_CORRECTNESS=${SKIP_CORRECTNESS}"
  echo
  echo "| op | route | N | status | T_io (µs) | launches | ΣTD (µs) | η | op/s |"
  echo "|----|-------|---|--------|----------:|---------:|---------:|--:|------:|"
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
print(f"{total:.3f}" if total else "NA")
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

lean_msprof() {
  local case="$1" N="$2" lean="$3" tag="$4"
  local work="$OUT/_prof_${tag}" bin
  rm -rf "$work"
  mkdir -p "$work" "$lean"
  if ! bin="$(find_bin "$case")"; then
    echo "no_bin" >"$lean/SKIP.txt"
    return 1
  fi
  (
    cd "$case" || exit 91
    export MULTI_INST="$N" ASCEND_DEVICE_ID CANNLAB=1
    export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
    if [[ ! -x ./ascendc_kernels_bbit ]]; then
      cp -f "$bin" ./ascendc_kernels_bbit
      chmod +x ./ascendc_kernels_bbit
    fi
    if [[ -f scripts/gen_data.py ]]; then
      mkdir -p input output
      MULTI_INST="$N" python3 scripts/gen_data.py >/dev/null 2>&1 || true
    fi
    local prof_out="${work}/msprof_raw"
    mkdir -p "$prof_out"
    timeout --foreground -k 20 "$BUDGET_PROF" \
      msprof --application="./ascendc_kernels_bbit" --output="${prof_out}" \
      >"${work}/msprof.log" 2>&1
  )
  local rc=$?
  if [[ $rc -ne 0 ]]; then
    echo "msprof_rc=${rc}" >"$lean/SKIP.txt"
    tail -20 "${work}/msprof.log" >>"$SUMMARY" || true
    return "$rc"
  fi
  local prof_dir
  prof_dir="$(find "${work}/msprof_raw" -maxdepth 3 -type d -name 'PROF_*' 2>/dev/null | head -1)"
  if [[ -z "${prof_dir}" ]]; then
    echo "no_PROF" >"$lean/SKIP.txt"
    return 1
  fi
  timeout --foreground -k 10 300 msprof --export=on --output="${prof_dir}" >"${work}/export.log" 2>&1 || true
  find "${prof_dir}" -type f \( -name 'op_summary*.csv' -o -name 'op_statistic*.csv' -o -name 'task_time*.csv' \) \
    -exec cp -f {} "${lean}/" \;
  return 0
}

declare -A T1_MAP=()

run_route() {
  local route="$1"
  local case ns
  case="$(case_dir "$route")"
  if [[ -z "$case" || ! -d "$case" ]]; then
    echo "- ${OP} ${route}: MISSING stable ${case:-?}" >>"$SUMMARY"
    echo -e "${OP}\t${route}\tNA\tMISSING\tNA\tNA\tNA\tNA\tNA\t" >>"$TSV"
    return 1
  fi
  if [[ "$route" == "aiv" ]]; then ns="$NS_AIV"; else ns="$NS_CUBE"; fi
  local fail=0
  for N in $ns; do
    local log="$OUT/${route}_N${N}.log"
    local lean="$OUT/lean/${route}_N${N}"
    local st="FAIL" tio="NA" launches="NA" td="NA" eta="NA" ops="NA"
    mkdir -p "$lean"
    echo "===== KEM-${PARAM} ${OP} ${route} MULTI_INST=${N} =====" | tee -a "$SUMMARY"
    if [[ "${SKIP_CORRECTNESS}" != "1" ]]; then
      set +e
      (
        cd "$case" || exit 91
        export MULTI_INST="$N" ASCEND_DEVICE_ID CANNLAB=1
        timeout --foreground -k 20 "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
      ) >"$log" 2>&1
      local rc=$?
      set -e
      if [[ $rc -ne 0 ]]; then
        echo -e "${OP}\t${route}\t${N}\tFAIL\tNA\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
        echo "| ${OP} | ${route} | ${N} | FAIL | NA | NA | NA | NA | NA |" >>"$SUMMARY"
        echo "- ${OP} ${route} N=${N}: FAIL rc=${rc}" >>"$SUMMARY"
        fail=1
        continue
      fi
      st="PASS"
      read -r tio launches _ninst tpipe < <(python3 "${ROOT}/scripts/cannlab/parse_tio_from_log.py" "${log}") || true
    else
      st="SKIP_CORR"
      echo "(SKIP_CORRECTNESS=1 — 仅 lean msprof MULTI_INST=${N})" | tee -a "$SUMMARY" | tee "$log"
    fi
    set +e
    lean_msprof "$case" "$N" "$lean" "${route}_N${N}" >>"$log" 2>&1
    set -e
    td="$(extract_taskdur "$lean")"

    if [[ "$tio" != "NA" ]]; then
      local t1_key="${route}"
      if [[ "$N" == "1" ]]; then
        T1_MAP["$t1_key"]="$tio"
      fi
      if [[ -n "${T1_MAP[$t1_key]:-}" ]]; then
        eta="$(python3 -c "print(f'{float(\"${T1_MAP[$t1_key]}\")/float(\"$tio\"):.4f}')" 2>/dev/null || echo NA)"
      fi
      ops="$(python3 -c "print(round(float(\"$N\")/(float(\"$tio\")*1e-6)))" 2>/dev/null || echo NA)"
      [[ "$st" == "SKIP_CORR" ]] || st="PASS"
    elif [[ "$st" == "PASS" ]]; then
      st="TIO_FAIL"
      fail=1
    fi

    echo -e "${OP}\t${route}\t${N}\t${st}\t${tio}\t${launches}\t${td}\t${eta}\t${ops}\t${log}" >>"$TSV"
    echo "| ${OP} | ${route} | ${N} | ${st} | ${tio} | ${launches} | ${td} | ${eta} | ${ops} |" >>"$SUMMARY"
    echo "- ${OP} ${route} N=${N}: ${st} · T_io=${tio} · launches=${launches} · ΣTD=${td} · η=${eta} · op/s=${ops}"
  done
  return "$fail"
}

fail=0
for r in $ROUTES; do
  set +e
  run_route "$r"
  rc=$?
  set -e
  [[ $rc -ne 0 ]] && fail=1
done

echo "$OUT"
cat "$TSV"
exit "$fail"
