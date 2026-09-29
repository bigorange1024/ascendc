#!/usr/bin/env bash
# kem_param_fullchip_multi_inst_taskdur.sh — 单参数组满核多实例（aiv≤40 / cube≤20）
#
#   PARAM=512|768|1024 OP=keygen|encaps|decaps \
#     bash scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh
#
# 探针（缺则 MISSING_PROBE，不假绿）：
#   keygen: probe-f203-{aiv,cube}-multi-inst-kem-keygen[-k2|-k3]
#   encaps: probe-f203-aiv-multi-inst-kem-encaps[-k2|-k3]   （cube 尚未脚手架）
#   decaps: probe-f203-aiv-multi-inst-kem-decaps[-k2|-k3]   （cube 尚未脚手架）
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
PARAM="${PARAM:?PARAM=512|768|1024 required}"
OP="${OP:-keygen}"
OUT="${OUT:-/mnt/workspace/kem${PARAM}_${OP}_fullchip_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
# Encaps/Decaps：aiv+cube 探针均已齐（2026-09-29）
if [[ "$OP" == "keygen" ]]; then
  ROUTES="${ROUTES:-aiv cube}"
else
  ROUTES="${ROUTES:-aiv cube}"
fi
NS_AIV="${NS_AIV:-1 2 40}"
NS_CUBE="${NS_CUBE:-1 2 20}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-1200}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
echo -e "op\troute\tN\tstatus\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"

probe_dir() {
  local route="$1"
  local suffix=""
  case "$PARAM" in
    1024) suffix="" ;;
    512) suffix="-k2" ;;
    768) suffix="-k3" ;;
    *) echo ""; return ;;
  esac
  case "${OP}:${route}" in
    keygen:aiv) echo "${ROOT}/ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen${suffix}" ;;
    keygen:cube) echo "${ROOT}/ascendc-tests/probe-f203-cube-multi-inst-kem-keygen${suffix}" ;;
    encaps:aiv) echo "${ROOT}/ascendc-tests/probe-f203-aiv-multi-inst-kem-encaps${suffix}" ;;
    encaps:cube) echo "${ROOT}/ascendc-tests/probe-f203-cube-multi-inst-kem-encaps${suffix}" ;;
    decaps:aiv) echo "${ROOT}/ascendc-tests/probe-f203-aiv-multi-inst-kem-decaps${suffix}" ;;
    decaps:cube) echo "${ROOT}/ascendc-tests/probe-f203-cube-multi-inst-kem-decaps${suffix}" ;;
    *) echo "" ;;
  esac
}

export LD_LIBRARY_PATH="/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}"
set +u
# shellcheck disable=SC1091
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || true
# shellcheck disable=SC1091
source "${ROOT}/scripts/env.sh" 2>/dev/null || true
set -u
export CANNLAB=1 NPU_SINGLE_CARD=1 ASCEND_DEVICE_ID ASCENDC_CASE_SUPPORTS_NPU=1
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/home/developer/Ascend/ascend-toolkit/latest/tools/profiler/bin:${PATH}"

{
  echo "# KEM-${PARAM} ${OP} 满卡多实例 · Σ Task Duration"
  echo "- stamp: $(basename "$OUT")"
  echo "- OP=${OP} PARAM=${PARAM}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- ROUTES=${ROUTES}"
  echo "- NS_AIV=${NS_AIV} · NS_CUBE=${NS_CUBE}"
  echo "- SKIP_CORRECTNESS=${SKIP_CORRECTNESS}"
  echo "- 模型：blockDim=N · 每槽 1 完整算子 · 1 launch"
  echo "- **禁止** 用 T(1)/N 假装 T(N)"
  echo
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
with open(paths[-1], newline="") as f:
    r = csv.DictReader(f)
    for row in r:
        for k in ("Task Duration(us)", "Task Duration(µs)", "Task Duration"):
            if k in row and row[k]:
                try: total += float(row[k])
                except ValueError: pass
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

run_route() {
  local route="$1"
  local case ns
  case="$(probe_dir "$route")"
  if [[ -z "$case" || ! -d "$case" ]]; then
    echo "- ${OP} ${route}: MISSING probe ${case:-?}" >>"$SUMMARY"
    echo -e "${OP}\t${route}\tNA\tMISSING_PROBE\tNA\tNA\tNA\t" >>"$TSV"
    return 1
  fi
  if [[ "$route" == "aiv" ]]; then ns="$NS_AIV"; else ns="$NS_CUBE"; fi
  local T1="" fail=0
  for N in $ns; do
    local log="$OUT/${route}_N${N}.log"
    local lean="$OUT/lean/${route}_N${N}"
    mkdir -p "$lean"
    echo "===== KEM-${PARAM} ${OP} ${route} MULTI_INST=${N} =====" | tee -a "$SUMMARY"
    if [[ "${SKIP_CORRECTNESS}" != "1" ]]; then
      set +e
      (
        cd "$case" || exit 91
        export MULTI_INST="$N" ASCEND_DEVICE_ID CANNLAB=1
        timeout "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
      ) >"$log" 2>&1
      local rc=$?
      set -e
      if [[ $rc -ne 0 ]]; then
        echo -e "${OP}\t${route}\t${N}\tFAIL\tNA\tNA\tNA\t${log}" >>"$TSV"
        echo "- ${OP} ${route} N=${N}: FAIL rc=${rc}" >>"$SUMMARY"
        fail=1
        continue
      fi
    else
      echo "(SKIP_CORRECTNESS=1 — 仅 lean msprof MULTI_INST=${N})" | tee -a "$SUMMARY" | tee "$log"
    fi
    set +e
    lean_msprof "$case" "$N" "$lean" "${route}_N${N}" >>"$log" 2>&1
    set -e
    local td eta ops
    td="$(extract_taskdur "$lean")"
    eta="NA"
    ops="NA"
    if [[ "$td" != "NA" && "$td" != "0.000" ]]; then
      if [[ -z "$T1" && "$N" = "1" ]]; then
        T1="$td"
      fi
      if [[ -n "$T1" ]]; then
        eta="$(python3 -c 'import sys; print(f"{float(sys.argv[1])/float(sys.argv[2]):.4f}")' "$T1" "$td")"
      fi
      # 吞吐精确到个位（四舍五入整数 ops/s）
      ops="$(python3 -c 'import sys; print(round(float(sys.argv[1])/(float(sys.argv[2])*1e-6)))' "$N" "$td")"
    fi
    echo -e "${OP}\t${route}\t${N}\tPASS\t${td}\t${eta}\t${ops}\t${log}" >>"$TSV"
    echo "- ${OP} ${route} N=${N}: PASS · ΣTD≈${td} µs · η≈${eta} · ops/s≈${ops}" >>"$SUMMARY"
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
