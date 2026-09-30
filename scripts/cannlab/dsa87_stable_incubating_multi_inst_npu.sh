#!/usr/bin/env bash
# ML-DSA-87 aiv-ntt · incubating + stable · NPU 单核/满核（每核一例）
#
# 用户口径（2026-09-30）：
#   - stable 云侧可不补 SIM；上机直接 NPU
#   - 单核单用例 MULTI_INST=1 + 满核每核一例 MULTI_INST≤40（默认 40）
#   - incubating exp-* 与 stable-* 一并测；禁改 AscendC 业务核
#
# 远端（CANNLab /mnt/workspace/ascendc）：
#   bash scripts/cannlab/dsa87_stable_incubating_multi_inst_npu.sh
# Cursor 一键：
#   bash scripts/cannlab/sync_then_run_from_agent.sh dsa-mi
#
# 环境：ROOT ASCEND_DEVICE_ID SOC；可选 FULLCHIP_N SKIP_INCUBATING SKIP_STABLE
#       NS="1 40" SKIP_CORRECTNESS=1（仅 lean，一般勿用）
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/dsa87_mi_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-900}"
FULLCHIP_N="${FULLCHIP_N:-40}"
NS="${NS:-1 ${FULLCHIP_N}}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
SKIP_INCUBATING="${SKIP_INCUBATING:-0}"
SKIP_STABLE="${SKIP_STABLE:-0}"
LEAN_MI="${LEAN_MI:-1}"   # 仅对 MULTI_INST=LEAN_MI 采 lean ΣTD（默认只单核）

INC_ROOT="${ROOT}/examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt"
ST_ROOT="${ROOT}/examples/stable/ml-dsa/ml-dsa-87/aiv-ntt"

mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
echo -e "tree\top\tmulti_inst\tstatus\ttask_dur_us\tlog" >"$TSV"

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
  echo "# DSA-87 aiv-ntt · incubating+stable · NPU MULTI_INST"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- NS=${NS} FULLCHIP_N=${FULLCHIP_N} LEAN_MI=${LEAN_MI}"
  echo "- SKIP_INCUBATING=${SKIP_INCUBATING} SKIP_STABLE=${SKIP_STABLE}"
  echo "- 语义：blockDim=N → N 个 AIV 各跑 1 份完整用例（非 Host 串行×N）"
  echo "- 口径：正确性 = run.sh [SUCCESS]；性能 = lean Σ Task Duration（µs）；禁 host wall"
  echo "- msprof=$(command -v msprof || echo MISSING)"
  echo
  echo "| tree | op | N | status | ΣTD µs |"
  echo "|------|----|---|--------|--------|"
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

case_path() {
  local tree="$1" op="$2"
  case "$tree" in
    incubating)
      echo "${INC_ROOT}/exp-fips204-mldsa-${op}-aiv-ntt-87"
      ;;
    stable)
      echo "${ST_ROOT}/stable-fips204-mldsa-${op}-aiv-ntt-87"
      ;;
    *) return 1 ;;
  esac
}

run_one() {
  local tree="$1" op="$2" n="$3"
  local case tag log lean st td rc=1 bin work lean_case
  case="$(case_path "$tree" "$op")"
  tag="${tree}_${op}_mi${n}"
  log="$OUT/${tag}.log"
  lean="$OUT/lean/${tag}"
  st="FAIL"
  td="NA"
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Iseconds) =====" | tee -a "$SUMMARY"

  if [[ ! -d "$case" ]]; then
    echo "${tag}: MISSING_DIR ${case}" | tee -a "$SUMMARY"
    echo -e "${tree}\t${op}\t${n}\tMISSING\t${td}\t${log}" >>"$TSV"
    echo "| ${tree} | ${op} | ${n} | MISSING | — |" >>"$SUMMARY"
    return 1
  fi

  if [[ "${SKIP_CORRECTNESS}" != "1" ]]; then
    (
      cd "$case" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1 MULTI_INST="$n"
      export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
      timeout --foreground -k 20 "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
    ) >"$log" 2>&1
    rc=$?
    if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
      st="PASS"
    else
      st="FAIL"
      echo "${tag} correctness FAIL rc=${rc}" | tee -a "$SUMMARY"
      echo -e "${tree}\t${op}\t${n}\t${st}\t${td}\t${log}" >>"$TSV"
      echo "| ${tree} | ${op} | ${n} | ${st} | ${td} |" >>"$SUMMARY"
      return 1
    fi
  else
    st="SKIP_CORR"
    : >"$log"
  fi

  # lean：默认仅单核；满核正确性已覆盖并行切片
  if [[ "$n" == "${LEAN_MI}" ]] && command -v msprof >/dev/null 2>&1; then
    work="$OUT/_prof_${tag}"
    rm -rf "$work"
    mkdir -p "$work"
    if bin="$(find_bin "$case")"; then
      (
        cd "$case" || exit 91
        export ASCEND_DEVICE_ID CANNLAB=1 MULTI_INST="$n"
        export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
        export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
        if [[ ! -x ./ascendc_kernels_bbit ]]; then
          cp -f "$bin" ./ascendc_kernels_bbit
          chmod +x ./ascendc_kernels_bbit
        fi
        if [[ -f scripts/gen_data.py ]]; then
          mkdir -p input output
          MULTI_INST="$n" python3 scripts/gen_data.py >/dev/null 2>&1 || true
        fi
        mkdir -p "${work}/msprof_raw"
        timeout --foreground -k 20 "$BUDGET_PROF" \
          msprof --application="./ascendc_kernels_bbit" --output="${work}/msprof_raw" --export=on \
          >"${lean}/msprof.log" 2>&1
      )
      lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1)"
      if [[ -n "${lean_case}" ]]; then
        cp -a "$lean_case" "$lean/" 2>/dev/null || true
        td="$(extract_taskdur "$lean")"
      fi
    else
      echo "${tag}: no_bin for lean" | tee -a "$SUMMARY"
    fi
  fi

  echo -e "${tree}\t${op}\t${n}\t${st}\t${td}\t${log}" >>"$TSV"
  echo "| ${tree} | ${op} | ${n} | ${st} | ${td} |" >>"$SUMMARY"
  [[ "$st" == "PASS" || "$st" == "SKIP_CORR" ]]
}

fail=0
trees=()
[[ "${SKIP_INCUBATING}" != "1" ]] && trees+=(incubating)
[[ "${SKIP_STABLE}" != "1" ]] && trees+=(stable)

# 先全部单核，再全部满核（早失败；满核前确认单核绿）
ordered_ns=()
for n in $NS; do ordered_ns+=("$n"); done

for n in "${ordered_ns[@]}"; do
  for tree in "${trees[@]}"; do
    for op in keygen sign verify; do
      run_one "$tree" "$op" "$n" || fail=1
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
  echo "OUT=${OUT}"
  echo "DSA87_MI_NPU_DONE fail=${fail} $(date -Iseconds)"
} >>"$SUMMARY"

echo "DSA87_MI_NPU_DONE fail=${fail} OUT=${OUT}"
cat "$TSV"
exit "${fail}"
