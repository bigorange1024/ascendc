#!/usr/bin/env bash
# ML-KEM-1024 满卡多实例吞吐：aiv（≤40 AIV）+ cube（≤20 AIC）
#
# 契约：docs/notes/ML-KEM-满卡多实例吞吐模型.md
#   aiv:  ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen   NS_AIV="1 2 40"
#   cube: ascendc-tests/probe-f203-cube-multi-inst-kem-keygen  NS_CUBE="1 2 20"
#
#   ROUTES="aiv cube" bash scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh
#   SKIP_CORRECTNESS=1 …   # 仅 lean msprof（bin 已绿）
#
# 注意：勿用 `bash msprof_run.sh -o …`（无 CLI）；直接 msprof --application。
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/kem1024_fullchip_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
ROUTES="${ROUTES:-aiv cube}"
NS_AIV="${NS_AIV:-1 2 40}"
NS_CUBE="${NS_CUBE:-1 2 20}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-1200}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
echo -e "route\tN\tstatus\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"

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
  echo "# KEM-1024 满卡多实例 · Σ Task Duration"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- ROUTES=${ROUTES}"
  echo "- NS_AIV=${NS_AIV} · NS_CUBE=${NS_CUBE}"
  echo "- SKIP_CORRECTNESS=${SKIP_CORRECTNESS}"
  echo "- 模型：blockDim=N · 每槽 1 完整算子 · 1 launch"
  echo "- **禁止** 用 T(1)/N 假装 T(N)"
  echo "- msprof=$(command -v msprof || echo MISSING)"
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
  local work="$OUT/_prof_${tag}" bin prof_out prof_dir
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
    prof_out="${work}/msprof_raw"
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
  if [[ "$route" == "aiv" ]]; then
    case="${ROOT}/ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen"
    ns="$NS_AIV"
  else
    case="${ROOT}/ascendc-tests/probe-f203-cube-multi-inst-kem-keygen"
    ns="$NS_CUBE"
  fi
  local T1=""
  for N in $ns; do
    local log="$OUT/${route}_N${N}.log"
    local lean="$OUT/lean/${route}_N${N}"
    mkdir -p "$lean"
    echo "===== ${route} MULTI_INST=${N} =====" | tee -a "$SUMMARY"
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
        echo -e "${route}\t${N}\tFAIL\tNA\tNA\tNA\t${log}" >>"$TSV"
        echo "- ${route} N=${N}: FAIL rc=${rc}" >>"$SUMMARY"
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
      ops="$(python3 -c 'import sys; print(f"{float(sys.argv[1])/(float(sys.argv[2])*1e-6):.1f}")' "$N" "$td")"
    fi
    echo -e "${route}\t${N}\tPASS\t${td}\t${eta}\t${ops}\t${log}" >>"$TSV"
    echo "- ${route} N=${N}: PASS · ΣTD≈${td} µs · η≈${eta} · ops/s≈${ops}" >>"$SUMMARY"
  done
}

for r in $ROUTES; do
  run_route "$r"
done

echo "$OUT"
cat "$TSV"
