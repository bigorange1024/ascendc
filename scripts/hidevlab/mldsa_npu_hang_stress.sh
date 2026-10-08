#!/usr/bin/env bash
# ML-DSA stable · NPU 同卡连跑抗卡死（对齐 KEM RUN_ROUNDS hang 门禁）
#
# 目的：同用例编 1 次 → 连续跑 N 轮 kernel+verify，查粘性卡死 / timeout 124 /
#       aclError，尤其是 cube-ntt。
#
# 用法（盒子内，仓库根 = ROOT）：
#   bash scripts/hidevlab/mldsa_npu_hang_stress.sh
#   ROUTES=cube RUN_ROUNDS=30 bash scripts/hidevlab/mldsa_npu_hang_stress.sh
#   ROUTES=both PS_LIST="44 65 87" OPS="keygen sign verify" bash …
#   ONLY=44-cube-sign,87-cube-keygen bash …
#
# 环境：
#   RUN_ROUNDS=30          每用例轮数（默认 30）
#   ROUTES=cube|aiv|both   默认 cube（优先）
#   STOP_ON_HANG=1         首挂即停整矩阵（默认 1）
#   STOP_ON_FAIL=0         非 hang 失败是否停（默认 0：记 FAIL 继续）
#   MULTI_INST=1           单实例连跑（查 hang；满核另脚本）
#   BUDGET_CASE=900        单轮 timeout 秒
#   GEN_DATA_EACH_ROUND=0  1=每轮重 gen_data（更慢；默认复用首轮输入）
#
set -uo pipefail

ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/mldsa_npu_hang_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
RUN_ROUNDS="${RUN_ROUNDS:-30}"
ROUTES="${ROUTES:-cube}"   # cube | aiv | both
PS_LIST="${PS_LIST:-44 65 87}"
OPS="${OPS:-keygen sign verify}"
ONLY="${ONLY:-}"
STOP_ON_HANG="${STOP_ON_HANG:-1}"
STOP_ON_FAIL="${STOP_ON_FAIL:-0}"
MULTI_INST="${MULTI_INST:-1}"
BUDGET_CASE="${BUDGET_CASE:-900}"
GEN_DATA_EACH_ROUND="${GEN_DATA_EACH_ROUND:-0}"
CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

LOG="${OUT}/mldsa_npu_hang.log"
TSV="${OUT}/results.tsv"
SUMMARY="${OUT}/SUMMARY.md"
mkdir -p "$OUT/logs"
exec > >(tee -a "$LOG") 2>&1

echo "===== ML-DSA NPU hang-stress start $(date -Is) ====="
echo "OUT=${OUT} RUN_ROUNDS=${RUN_ROUNDS} ROUTES=${ROUTES} MULTI_INST=${MULTI_INST}"
echo "STOP_ON_HANG=${STOP_ON_HANG} SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /usr/local/Ascend/cann/set_env.sh 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
export MULTI_INST VERIFY_TC="${VERIFY_TC:-accept}" CMAKE_BUILD_JOBS

echo -e "id\troute\tps\top\tstatus\thang\tpass_rounds\trounds\tfail_round\trc\twall_s\tlog" >"$TSV"
{
  echo "# ML-DSA stable · NPU hang-stress（同卡连跑）"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- RUN_ROUNDS=${RUN_ROUNDS} ROUTES=${ROUTES} MULTI_INST=${MULTI_INST}"
  echo "- 政策：编 1 次 → 复用 bin 连跑；首挂即停=${STOP_ON_HANG}"
  echo "- hang 判据：timeout exit 124，或日志含 aclrtSynchronize / hang / 卡死"
  echo
  echo "| id | status | hang | pass/rounds | fail_round | wall_s |"
  echo "|----|--------|------|------------:|-----------:|-------:|"
} >"$SUMMARY"

case_dir() {
  local ps="$1" op="$2" route="$3"
  echo "${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/${route}-ntt/stable-fips204-mldsa-${op}-${route}-ntt-${ps}"
}

find_bin() {
  local d="$1" b
  for b in "${d}/out/bin/ascendc_kernels_bbit" "${d}/ascendc_kernels_bbit"; do
    [[ -x "$b" ]] && { echo "$b"; return 0; }
  done
  return 1
}

is_hang() {
  local rc="$1" logf="$2"
  [[ "$rc" -eq 124 ]] && return 0
  if [[ -f "$logf" ]] && rg -qi 'aclrtSynchronizeStream|aclError:507|hang|卡死|TIMEOUT|timed out' "$logf"; then
    # 507057 在单跑也出现过；连跑场景若反复出现仍记 hang 侧
    return 0
  fi
  return 1
}

run_case() {
  local ps="$1" op="$2" route="$3"
  local id="${ps}-${route}-${op}"
  local d logf bin st hang=0 pass=0 fail_round=0 rc=0 wall t0 t1
  d="$(case_dir "$ps" "$op" "$route")"
  logf="${OUT}/logs/${id}.log"
  : >"$logf"

  if [[ ! -d "$d" ]]; then
    echo -e "${id}\t${route}\t${ps}\t${op}\tMISS_DIR\t0\t0\t${RUN_ROUNDS}\t0\t2\t0\t${logf}" >>"$TSV"
    echo "| ${id} | MISS_DIR | 0 | 0/${RUN_ROUNDS} | — | 0 |" >>"$SUMMARY"
    return 2
  fi

  echo "----- ${id} · build+×${RUN_ROUNDS} $(date -Is) -----" | tee -a "$logf"
  t0=$(date +%s)

  # 1) 编一次（含 gen_data）
  (
    cd "$d" || exit 2
    export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST VERIFY_TC KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_CASE}"
    timeout --foreground -k 30 "$((BUDGET_CASE + 600))" \
      bash run.sh -r npu -v "$SOC"
  ) >>"$logf" 2>&1
  rc=$?
  if [[ $rc -ne 0 ]]; then
    hang=0
    is_hang "$rc" "$logf" && hang=1
    st="BUILD_FAIL"
    [[ $hang -eq 1 ]] && st="HANG"
    t1=$(date +%s)
    echo -e "${id}\t${route}\t${ps}\t${op}\t${st}\t${hang}\t0\t${RUN_ROUNDS}\t1\t${rc}\t$((t1-t0))\t${logf}" >>"$TSV"
    echo "| ${id} | ${st} | ${hang} | 0/${RUN_ROUNDS} | 1 | $((t1-t0)) |" >>"$SUMMARY"
    echo "[${id}] ${st} rc=${rc} at build/round1"
    [[ $hang -eq 1 && $STOP_ON_HANG -eq 1 ]] && return 124
    [[ $STOP_ON_FAIL -eq 1 ]] && return "$rc"
    return "$rc"
  fi
  pass=1

  bin="$(find_bin "$d" || true)"
  if [[ -z "$bin" ]]; then
    t1=$(date +%s)
    echo -e "${id}\t${route}\t${ps}\t${op}\tNO_BIN\t0\t1\t${RUN_ROUNDS}\t1\t3\t$((t1-t0))\t${logf}" >>"$TSV"
    echo "| ${id} | NO_BIN | 0 | 1/${RUN_ROUNDS} | 1 | $((t1-t0)) |" >>"$SUMMARY"
    return 3
  fi
  # 确保用例根有可执行副本（与 run.sh 一致）
  cp -f "$bin" "${d}/ascendc_kernels_bbit"
  chmod +x "${d}/ascendc_kernels_bbit"

  # 2) 轮 2..N：复用 bin
  local r
  for ((r=2; r<=RUN_ROUNDS; r++)); do
    echo "[round] ${r}/${RUN_ROUNDS} ${id}" | tee -a "$logf"
    (
      cd "$d" || exit 2
      export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
      export MULTI_INST VERIFY_TC KERNEL_COMPUTE_BUDGET_SEC="${BUDGET_CASE}"
      export LD_LIBRARY_PATH="${d}/out/lib:${d}/out/lib64:${ASCEND_TOOLKIT_HOME:-}/lib64:${LD_LIBRARY_PATH:-}"
      if [[ "${GEN_DATA_EACH_ROUND}" == "1" ]]; then
        python3 scripts/gen_data.py || exit 11
        [[ -f scripts/gen_cube_luts.py ]] && python3 scripts/gen_cube_luts.py
      fi
      mkdir -p output
      bash "${ROOT}/scripts/kernel-run-timeout.sh" ./ascendc_kernels_bbit || exit $?
      python3 scripts/verify_result.py || exit 12
    ) >>"$logf" 2>&1
    rc=$?
    if [[ $rc -ne 0 ]]; then
      hang=0
      is_hang "$rc" "$logf" && hang=1
      st="FAIL"
      [[ $hang -eq 1 ]] && st="HANG"
      fail_round=$r
      t1=$(date +%s)
      echo -e "${id}\t${route}\t${ps}\t${op}\t${st}\t${hang}\t${pass}\t${RUN_ROUNDS}\t${fail_round}\t${rc}\t$((t1-t0))\t${logf}" >>"$TSV"
      echo "| ${id} | ${st} | ${hang} | ${pass}/${RUN_ROUNDS} | ${fail_round} | $((t1-t0)) |" >>"$SUMMARY"
      echo "[${id}] ${st} rc=${rc} at round ${r}"
      [[ $hang -eq 1 && $STOP_ON_HANG -eq 1 ]] && return 124
      [[ $STOP_ON_FAIL -eq 1 ]] && return "$rc"
      return "$rc"
    fi
    pass=$((pass + 1))
  done

  t1=$(date +%s)
  echo -e "${id}\t${route}\t${ps}\t${op}\tPASS\t0\t${pass}\t${RUN_ROUNDS}\t0\t0\t$((t1-t0))\t${logf}" >>"$TSV"
  echo "| ${id} | PASS | 0 | ${pass}/${RUN_ROUNDS} | — | $((t1-t0)) |" >>"$SUMMARY"
  echo "[${id}] PASS ${pass}/${RUN_ROUNDS} wall=$((t1-t0))s"
  return 0
}

routes=()
case "$ROUTES" in
  cube) routes=(cube) ;;
  aiv) routes=(aiv) ;;
  both) routes=(cube aiv) ;;
  *) echo "FATAL: ROUTES=${ROUTES} (cube|aiv|both)"; exit 2 ;;
esac

declare -a jobs=()
for route in "${routes[@]}"; do
  for ps in $PS_LIST; do
    for op in $OPS; do
      id="${ps}-${route}-${op}"
      if [[ -n "$ONLY" ]]; then
        echo ",${ONLY}," | grep -q ",${id}," || continue
      fi
      jobs+=("${ps}|${op}|${route}")
    done
  done
done

echo "jobs=${#jobs[@]} → ${jobs[*]}"
n_pass=0
n_fail=0
n_hang=0
final_rc=0

for spec in "${jobs[@]}"; do
  IFS='|' read -r ps op route <<<"$spec"
  if run_case "$ps" "$op" "$route"; then
    n_pass=$((n_pass + 1))
  else
    rc=$?
    n_fail=$((n_fail + 1))
    [[ $rc -eq 124 ]] && n_hang=$((n_hang + 1))
    final_rc=1
    if [[ $rc -eq 124 && $STOP_ON_HANG -eq 1 ]]; then
      echo "STOP_ON_HANG: abort remaining"
      break
    fi
    if [[ $STOP_ON_FAIL -eq 1 ]]; then
      echo "STOP_ON_FAIL: abort remaining"
      break
    fi
  fi
done

{
  echo
  echo "## 汇总"
  echo "- pass_cases=${n_pass} fail_cases=${n_fail} hang_cases=${n_hang} jobs=${#jobs[@]}"
  echo "- RUN_ROUNDS=${RUN_ROUNDS} ROUTES=${ROUTES}"
  echo "- 结束 $(date -Is)"
} | tee -a "$SUMMARY"

echo "MLDSA_HANG_STRESS_DONE pass=${n_pass} fail=${n_fail} hang=${n_hang} OUT=${OUT} $(date -Is)"
exit "${final_rc}"
