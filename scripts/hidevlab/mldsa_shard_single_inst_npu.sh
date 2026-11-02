#!/usr/bin/env bash
# ML-DSA aiv-ntt · 多核单用例分片 · NPU 实测（主口径 T_io + 次指标 lean ΣTD）
#
# 语义（≠ MULTI_INST 满核每核一例）：
#   - 单槽 1 份 KeyGen/Sign/Verify
#   - MULTI_INST=N → N 个 AIV 分片 ExpandA / PREP-S（Host multi-launch，禁 SyncAll）
#   - 对照：同树 flags=0 · MULTI_INST=1（单核单 launch）
#
# 推荐档（SIM 最优）：
#   KeyGen  POLY_SHARD=1 PREP_SHARD=1 N=16
#   Sign    A_SHARD=1 N=16
#   Verify  A_SHARD=1 N=16
#
# HiDevLab:
#   bash scripts/hidevlab/mldsa_shard_single_inst_npu.sh
# CANNLab（同脚本可 ROOT=/mnt/workspace/ascendc）:
#   bash scripts/cannlab/mldsa_shard_single_inst_npu.sh
#   或: bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard
#
# 环境：ROOT SOC ASCEND_DEVICE_ID
#       SHARD_TREE=stable|incubating   # 默认 stable（aiv-ntt-shard）；incubating 回归用
#       PS_LIST="44 65 87" OPS="keygen sign verify"
#       NS_SHARD="16"          # 分片核数（可 "4 8 16"）
#       RUN_BASELINE=1         # 同树 N=1 无分片对照
#       SKIP_LEAN=0            # 1=只跑正确性+T_io
#       PRIORITY=keygen-first  # keygen-first|all
#       FORCE_SOC=1            # 跳过 npu-smi 910B3 门禁（不推荐）
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/mldsa_shard_si_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
SHARD_TREE="${SHARD_TREE:-stable}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-900}"
PS_LIST="${PS_LIST:-44 65 87}"
OPS="${OPS:-keygen sign verify}"
NS_SHARD="${NS_SHARD:-16}"
RUN_BASELINE="${RUN_BASELINE:-1}"
SKIP_LEAN="${SKIP_LEAN:-0}"
PRIORITY="${PRIORITY:-keygen-first}"
LOG="${OUT}/mldsa_shard_single_inst.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== ML-DSA shard single-instance NPU start $(date -Is) ====="
echo "OUT=${OUT} ROOT=${ROOT} SHARD_TREE=${SHARD_TREE}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /usr/local/Ascend/cann/set_env.sh 2>/dev/null \
  || source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
export CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

# 真机 SoC 门禁：性能表只认 910B3（与 remasure_f203204_shard_910b3.sh 同口径）
if [[ "${FORCE_SOC:-0}" == "1" ]]; then
  echo "[warn] FORCE_SOC=1 — skip npu-smi gate"
else
  if ! command -v npu-smi >/dev/null 2>&1; then
    echo "[FAIL] npu-smi missing; refuse to run without SoC check" >&2
    exit 2
  fi
  info="$(npu-smi info 2>/dev/null || true)"
  printf '%s\n' "${info}" | head -60 | tee "${OUT}/npu-smi.head.txt"
  if ! printf '%s' "${info}" | grep -Eqi '910B3|Ascend910B3'; then
    echo "[FAIL] npu-smi Name 未含 910B3（拒绝误采）。若确为 910B3 可 FORCE_SOC=1。" >&2
    exit 2
  fi
  if [[ "${SOC}" != "Ascend910B3" ]]; then
    echo "[FAIL] SOC_VERSION=${SOC} 必须为 Ascend910B3" >&2
    exit 2
  fi
  echo "[ok] SoC gate: 910B3 SHARD_TREE=${SHARD_TREE}"
fi

case "${SHARD_TREE}" in
  stable|incubating) ;;
  *)
    echo "[FAIL] SHARD_TREE=${SHARD_TREE} 须为 stable|incubating" >&2
    exit 3
    ;;
esac

PARSE_TIO="${ROOT}/scripts/cannlab/parse_tio_from_log.py"
if [[ ! -f "$PARSE_TIO" ]]; then
  PARSE_TIO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/cannlab/parse_tio_from_log.py"
fi

echo -e "ps\top\tmode\tN\tstatus\ttio_us\ttpipe_us\tlaunches\ttask_dur_us\teta_tio_vs_base\tlog" >"$TSV"
{
  echo "# ML-DSA aiv-ntt · 多核单用例分片 · NPU"
  echo "- stamp: $(basename "$OUT")"
  echo "- tip: $(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo '?')"
  echo "- SHARD_TREE=${SHARD_TREE}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- PS_LIST=${PS_LIST} OPS=${OPS} NS_SHARD=${NS_SHARD}"
  echo "- RUN_BASELINE=${RUN_BASELINE} SKIP_LEAN=${SKIP_LEAN} PRIORITY=${PRIORITY}"
  echo "- 语义：**单槽** 1 用例；N=分片核数（非每核一例）"
  echo "- 口径：正确性=[SUCCESS]；**1-launch→ΣTD**；**多-launch→T_pipe**；T_io 旁注；禁 host wall"
  echo "- msprof=$(command -v msprof || echo MISSING)"
  echo
  echo "| ps | op | mode | N | status | T_io (µs) | T_pipe (µs) | launches | ΣTD (µs) | η_Tio vs base |"
  echo "|----|----|------|--:|--------|----------:|-----------:|---------:|---------:|---------------:|"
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
  # SHARD_TREE=stable → examples/stable/.../aiv-ntt-shard/stable-…
  # SHARD_TREE=incubating → examples/incubating/.../aiv-ntt/exp-…（回归对照）
  local ps="$1" op="$2"
  if [[ "${SHARD_TREE}" == "stable" ]]; then
    case "$op" in
      keygen)
        echo "${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/aiv-ntt-shard/stable-fips204-mldsa-keygen-aiv-ntt-${ps}-row-shard"
        ;;
      sign)
        echo "${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/aiv-ntt-shard/stable-fips204-mldsa-sign-aiv-ntt-${ps}-a-shard"
        ;;
      verify)
        echo "${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/aiv-ntt-shard/stable-fips204-mldsa-verify-aiv-ntt-${ps}-a-shard"
        ;;
      *) return 1 ;;
    esac
  else
    case "$op" in
      keygen)
        echo "${ROOT}/examples/incubating/ml-dsa/ml-dsa-${ps}/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-${ps}-row-shard"
        ;;
      sign)
        echo "${ROOT}/examples/incubating/ml-dsa/ml-dsa-${ps}/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-${ps}-a-shard"
        ;;
      verify)
        echo "${ROOT}/examples/incubating/ml-dsa/ml-dsa-${ps}/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-${ps}-a-shard"
        ;;
      *) return 1 ;;
    esac
  fi
}

export_flags() {
  local op="$1" mode="$2"
  # clear all shard flags first
  export DSA_KEYGEN_ROW_SHARD=0 DSA_KEYGEN_POLY_SHARD=0 DSA_KEYGEN_PREP_SHARD=0
  export DSA_SIGN_A_SHARD=0 DSA_VERIFY_A_SHARD=0
  if [[ "$mode" == "base" ]]; then
    return 0
  fi
  case "$op" in
    keygen)
      export DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 DSA_KEYGEN_ROW_SHARD=0
      ;;
    sign)
      export DSA_SIGN_A_SHARD=1
      ;;
    verify)
      export DSA_VERIFY_A_SHARD=1
      ;;
  esac
}

# cache baseline T_io: ps_op -> us
declare -A TBASE_MAP=()
pass=0
fail=0

run_one() {
  local ps="$1" op="$2" mode="$3" n="$4"
  local case tag log lean st tio tpipe launches td eta rc=1 bin work lean_case
  case="$(case_path "$ps" "$op")"
  tag="${ps}_${op}_${mode}_N${n}"
  log="$OUT/${tag}.log"
  lean="$OUT/lean/${tag}"
  st="FAIL"
  tio="NA"
  tpipe="NA"
  launches="NA"
  td="NA"
  eta="NA"
  mkdir -p "$lean"
  echo "===== ${tag} $(date -Is) ====="

  if [[ ! -d "$case" ]]; then
    echo "${tag}: MISSING_DIR ${case}"
    echo -e "${ps}\t${op}\t${mode}\t${n}\tMISSING\t${tio}\t${tpipe}\t${launches}\t${td}\t${eta}\t${log}" >>"$TSV"
    echo "| ${ps} | ${op} | ${mode} | ${n} | MISSING | — | — | — | — | — |" >>"$SUMMARY"
    fail=$((fail + 1))
    return 1
  fi

  (
    cd "$case" || exit 91
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" RUN_ITERS=1
    export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
    export_flags "$op" "$mode"
    timeout --foreground -k 20 "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  rc=$?
  if ! grep -qE '\[SUCCESS\]' "$log" || [[ $rc -ne 0 ]]; then
    echo "${tag} correctness FAIL rc=${rc}"
    tail -40 "$log" || true
    echo -e "${ps}\t${op}\t${mode}\t${n}\tFAIL\t${tio}\t${tpipe}\t${launches}\t${td}\t${eta}\t${log}" >>"$TSV"
    echo "| ${ps} | ${op} | ${mode} | ${n} | FAIL | — | — | — | — | — |" >>"$SUMMARY"
    fail=$((fail + 1))
    return 1
  fi
  st="PASS"

  if [[ -f "$PARSE_TIO" ]]; then
    local parsed
    parsed="$(python3 "$PARSE_TIO" "$log" 2>/dev/null || echo $'NA\tNA\tNA\tNA')"
    tio="$(echo "$parsed" | awk '{print $1}')"
    launches="$(echo "$parsed" | awk '{print $2}')"
    tpipe="$(echo "$parsed" | awk '{print $4}')"
  else
    tio="$(grep -oE '\[T_io\] us=[0-9]+' "$log" | tail -1 | sed 's/.*us=//' || true)"
    [[ -z "$tio" ]] && tio="NA"
    launches="$(grep -oE 'launches=[0-9]+' "$log" | tail -1 | sed 's/launches=//' || true)"
    [[ -z "$launches" ]] && launches="NA"
    tpipe="$(grep -oE '\[T_pipe\] us=[0-9]+' "$log" | tail -1 | sed 's/.*us=//' || true)"
    [[ -z "$tpipe" ]] && tpipe="NA"
  fi

  if [[ "$mode" == "base" && "$tio" != "NA" ]]; then
    TBASE_MAP["${ps}_${op}"]="$tio"
  fi
  local tbase="${TBASE_MAP[${ps}_${op}]:-}"
  if [[ -n "$tbase" && "$tio" != "NA" ]]; then
    eta="$(python3 -c "print(f'{float(\"$tbase\")/float(\"$tio\"):.3f}')")"
  fi

  if [[ "$SKIP_LEAN" != "1" ]] && command -v msprof >/dev/null 2>&1; then
    bin="$(find_bin "$case" || true)"
    if [[ -n "${bin:-}" ]]; then
      work="$OUT/_prof_${tag}"
      rm -rf "$work"
      mkdir -p "$work/msprof_raw"
      (
        cd "$case" || exit 91
        export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
        export MULTI_INST="$n" RUN_ITERS=1
        export KEYGEN_MEM=gm
        export_flags "$op" "$mode"
        # run.sh puts shared kernel under out/lib; msprof re-launch needs it on path
        export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:$(pwd)/lib:${LD_LIBRARY_PATH:-}"
        # Prefer in-tree relative path (same as other lean scripts); fall back to abs
        app_bin="./out/bin/ascendc_kernels_bbit"
        [[ -x "$app_bin" ]] || app_bin="$bin"
        # gen already done by run.sh; re-launch binary under msprof
        timeout --foreground -k 20 "$BUDGET_PROF" \
          msprof --application="$app_bin" --output="$work/msprof_raw" --export=on \
          >"${lean}/msprof.log" 2>&1
      )
      td="$(extract_taskdur "$work")"
      lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
      [[ -n "$lean_case" ]] && cp -a "$lean_case" "$lean/" 2>/dev/null || true
      [[ "$td" == "NA" ]] && td="$(extract_taskdur "$lean")"
    fi
  fi

  pass=$((pass + 1))
  echo -e "${ps}\t${op}\t${mode}\t${n}\t${st}\t${tio}\t${tpipe}\t${launches}\t${td}\t${eta}\t${log}" >>"$TSV"
  echo "| ${ps} | ${op} | ${mode} | ${n} | ${st} | ${tio} | ${tpipe} | ${launches} | ${td} | ${eta} |" >>"$SUMMARY"
  echo "RESULT ${tag} st=${st} T_io=${tio} T_pipe=${tpipe} launches=${launches} ΣTD=${td} η_Tio=${eta}"
}


# build run matrix
declare -a MATRIX=()
if [[ "$PRIORITY" == "keygen-first" ]]; then
  for ps in $PS_LIST; do
    if echo " $OPS " | grep -q " keygen "; then
      [[ "$RUN_BASELINE" == "1" ]] && MATRIX+=("$ps keygen base 1")
      for n in $NS_SHARD; do MATRIX+=("$ps keygen shard $n"); done
    fi
  done
  for op in sign verify; do
    if echo " $OPS " | grep -q " ${op} "; then
      for ps in $PS_LIST; do
        [[ "$RUN_BASELINE" == "1" ]] && MATRIX+=("$ps $op base 1")
        for n in $NS_SHARD; do MATRIX+=("$ps $op shard $n"); done
      done
    fi
  done
else
  for ps in $PS_LIST; do
    for op in $OPS; do
      [[ "$RUN_BASELINE" == "1" ]] && MATRIX+=("$ps $op base 1")
      for n in $NS_SHARD; do MATRIX+=("$ps $op shard $n"); done
    done
  done
fi

for entry in "${MATRIX[@]}"; do
  # shellcheck disable=SC2086
  run_one $entry || true
done

{
  echo
  echo "## 读数"
  echo "- 多-launch 主读 **T_pipe**；1-launch 主读 ΣTD；η_Tio 仅旁注"
  echo "- SIM 预期：KeyGen ~2.5–4.2×；Sign/Verify ~1.3–1.5×（Body 仍串行）"
  echo "- pass=${pass} fail=${fail}"
  echo
  echo "===== done pass=${pass} fail=${fail} $(date -Is) ====="
} >>"$SUMMARY"
echo "===== done pass=${pass} fail=${fail} $(date -Is) ====="
[[ "$fail" -eq 0 ]]
