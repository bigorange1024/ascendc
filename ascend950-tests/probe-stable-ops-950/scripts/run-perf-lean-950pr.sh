#!/usr/bin/env bash
# Ascend950PR · probe-stable-ops-950 · 性能矩阵（口径对齐 910B3 qa 表）
#
# 主口径：
#   - KEM/DSA 1-launch（含满核 MULTI_INST=N、每核 1 份）：**ΣTD**（lean msprof Task Duration 求和）
#   - DSA aiv-ntt-shard / SLH SHARD+图：多-launch → **T_pipe**；1-launch 仍记 ΣTD
# 旁注：T_io；禁止 host wall 填主栏；禁止与批处理 ops/s 混表
#
# Usage:
#   source ../../scripts/ascend950/use-cann91.sh
#   bash scripts/run-perf-lean-950pr.sh              # 默认 all
#   bash scripts/run-perf-lean-950pr.sh smoke        # Encaps-768 aiv MI=1
#   bash scripts/run-perf-lean-950pr.sh mi1          # 全量 MULTI_INST=1
#   bash scripts/run-perf-lean-950pr.sh fullchip     # MI=1 + 真满核（AIV56/Cube28）
#   bash scripts/run-perf-lean-950pr.sh mc950        # 仅真满核：fullchip(KEM/DSA/SLH) + SLH shard@56
#   bash scripts/run-perf-lean-950pr.sh dsa-cube-sv  # 仅 DSA cube Sign/Verify · MI=1 + 满核 N=FULLCHIP_CUBE_N
#   bash scripts/run-perf-lean-950pr.sh all          # mi1 + fullchip + shard + slh-shard
#   LIST_ONLY=1 bash ... mc950                       # 只打印 job 表，不上板
#   ONLY=kem-encaps-aiv-768 bash ... mi1
#   SKIP_BUILD=0 ...                                 # mc950 默认强制重编（cube cap 28）
set -euo pipefail

PROBE_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${PROBE_ROOT}/../.." && pwd)"
MODE="${1:-all}"
SOC_VERSION="${SOC_VERSION:-Ascend950PR_9599}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
OUT="${OUT:-${PROBE_ROOT}/runs/perf-lean-${STAMP}}"
# mc950：必须重编（Host kMaxMultiInst 已从 20→28）；其它 mode 仍默认可 SKIP_BUILD
# 用 case 匹配（避免 [[ == ]] 在部分环境下对 MODE 误判）；未显式传 SKIP_BUILD 时才填默认
case "${MODE}" in
mc950)
  : "${SKIP_BUILD:=0}"
  ;;
*)
  : "${SKIP_BUILD:=1}"
  ;;
esac
# SKIP_BUILD 直跑二进制时默认强制跑 verify_result.py（禁止仅凭 [OK]/[T_io] 记 PASS）
REQUIRE_VERIFY="${REQUIRE_VERIFY:-1}"
RESUME="${RESUME:-0}"
LIST_ONLY="${LIST_ONLY:-0}"
BUDGET_CASE="${BUDGET_CASE:-900}"
BUDGET_PROF="${BUDGET_PROF:-900}"
# 950PR 拓扑：28 AIC / 56 AIV（MIX 1AIC+2AIV）。勿再默认 910B3 的 40/20。
# 历史 lean 表 stamp perf-lean-20261105T205059Z 曾误用 40/20（仅 ~71% 核）；重测后换表。
FULLCHIP_AIV_N="${FULLCHIP_AIV_N:-56}"
FULLCHIP_CUBE_N="${FULLCHIP_CUBE_N:-28}"
DSA_SHARD_N="${DSA_SHARD_N:-16}"   # 单用例分片宽（非吃满卡）；与 910 交付栏一致
SLH_SHARD_N="${SLH_SHARD_N:-56}"   # SHARD+图吃满可用 AIV；旧表曾用 35

# 拒绝用 910B3 核数套 950 满核安排（对照实验须显式 ALLOW_910_N=1）
if [[ "${ALLOW_910_N:-0}" != "1" ]]; then
  if [[ "${FULLCHIP_AIV_N}" == "40" || "${FULLCHIP_CUBE_N}" == "20" || "${SLH_SHARD_N}" == "35" ]]; then
    echo "[FATAL] refusing 910B3-era N (AIV=${FULLCHIP_AIV_N} CUBE=${FULLCHIP_CUBE_N} SLH_SHARD=${SLH_SHARD_N})." >&2
    echo "        950PR defaults: FULLCHIP_AIV_N=56 FULLCHIP_CUBE_N=28 SLH_SHARD_N=56" >&2
    echo "        override with ALLOW_910_N=1 only for explicit underfill对照." >&2
    exit 4
  fi
fi
case "${MODE}" in
mc950)
  if [[ "${FULLCHIP_AIV_N}" -ne 56 || "${FULLCHIP_CUBE_N}" -ne 28 || "${SLH_SHARD_N}" -ne 56 ]]; then
    if [[ "${ALLOW_UNDERFILL:-0}" != "1" ]]; then
      echo "[FATAL] mc950 requires AIV=56 CUBE=28 SLH_SHARD=56 (got ${FULLCHIP_AIV_N}/${FULLCHIP_CUBE_N}/${SLH_SHARD_N})." >&2
      echo "        set ALLOW_UNDERFILL=1 to override." >&2
      exit 4
    fi
  fi
  if [[ "${SKIP_BUILD}" == "1" && "${ALLOW_STALE_BIN:-0}" != "1" ]]; then
    echo "[FATAL] mc950 needs SKIP_BUILD=0 (cube Host cap raised 20→28). ALLOW_STALE_BIN=1 to force." >&2
    exit 4
  fi
  ;;
esac

export ASCEND_DEVICE_ID PYTHONPATH="${PYTHONPATH:-}" CMAKE_PREFIX_PATH="${CMAKE_PREFIX_PATH:-}"
export ASCENDC_TRACK=ascend950 ASCENDC_CASE_SUPPORTS_NPU=1
export ASCEND91_SET_ENV="${ASCEND91_SET_ENV:-/usr/local/Ascend/cann/set_env.sh}"
export PATH="/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH}"

TSV="${OUT}/results.tsv"
SUMMARY="${OUT}/SUMMARY.md"
LIVE="${OUT}/live.txt"
declare -A SKIP_TAGS=()
log_resume_note=0

if [[ "${LIST_ONLY}" != "1" ]]; then
  set +u
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/ascend950/use-cann91.sh"
  set -u

  mkdir -p "${OUT}/lean" "${OUT}/logs"
  if [[ "${RESUME}" == "1" && -f "${TSV}" ]]; then
    # 续跑：只保留已 PASS 行（FAIL/METRIC_FAIL 会重跑）；LIVE 追加
    local_tmp="${TSV}.passkeep"
    {
      head -1 "${TSV}"
      awk -F'\t' 'NR>1 && $7=="PASS"' "${TSV}"
    } >"${local_tmp}"
    mv "${local_tmp}" "${TSV}"
    while IFS=$'\t' read -r family route param op n mode_tag status _rest; do
      [[ "${family}" == "family" ]] && continue
      SKIP_TAGS["${family}_${route}_${param}_${op}_N${n}_${mode_tag}"]=1
    done <"${TSV}"
    log_resume_note=1
  else
    : >"${LIVE}"
    echo -e "family\troute\tparam\top\tN\tmode_tag\tstatus\tprimary\tprimary_us\ttio_us\ttpipe_us\tsigma_td_us\tops_per_s\teta\tlog" >"${TSV}"
    log_resume_note=0
  fi
fi

log() { printf '%s\n' "$*" | tee -a "${LIVE}"; }

if [[ "${LIST_ONLY}" != "1" ]]; then
  if ! command -v msprof >/dev/null 2>&1; then
    echo "[FATAL] msprof not on PATH (need CANN profiler bin)" >&2
    exit 3
  fi

  if [[ "${log_resume_note}" == "1" ]]; then
    {
      echo
      echo "## Resume ${STAMP}"
      echo "- RESUME=1 SKIP_BUILD=${SKIP_BUILD} skip_pass=${#SKIP_TAGS[@]}"
      echo "- mode=${MODE}"
    } >>"${SUMMARY}"
    log "[resume] out=${OUT} skip_pass=${#SKIP_TAGS[@]} SKIP_BUILD=${SKIP_BUILD}"
  else
    {
      echo "# probe-stable-ops-950 · Ascend950PR lean perf"
      echo "- stamp: ${STAMP}"
      echo "- SOC=${SOC_VERSION} mode=${MODE}"
      echo "- 口径：KEM/DSA 1-launch/**满核每核单用例** 主栏=**ΣTD**；DSA shard / SLH SHARD+图 主栏=**T_pipe**；T_io 旁注"
      echo "- FULLCHIP_AIV_N=${FULLCHIP_AIV_N} FULLCHIP_CUBE_N=${FULLCHIP_CUBE_N} DSA_SHARD_N=${DSA_SHARD_N} SLH_SHARD_N=${SLH_SHARD_N}"
      echo "- msprof=$(command -v msprof)"
      echo
    } >"${SUMMARY}"
  fi
fi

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
  # Prefer build/（本机 NPU 编出）over out/bin（常被 rsync 带回 CPU/旧 ELF）over case 根
  for b in \
    "${d}/build/ascendc_kernels_bbit" \
    "${d}/out/bin/ascendc_kernels_bbit" \
    "${d}/ascendc_kernels_bbit" \
    "${d}/build/slhdsa_shake_npu" \
    "${d}/out/bin/slhdsa_shake_npu" \
    "${d}/slhdsa_shake_npu" \
    "${d}/build/slhdsa_sha2_npu" \
    "${d}/out/bin/slhdsa_sha2_npu" \
    "${d}/slhdsa_sha2_npu"
  do
    [[ -x "$b" ]] && { echo "$b"; return 0; }
  done
  return 1
}

# primary metric: sigma_td | t_pipe
declare -A T1_PRIMARY=()

append_row() {
  # args: family route param op N mode_tag status primary primary_us tio tpipe td ops eta log
  printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$@" >>"${TSV}"
  echo "| $1 | $2 | $3 | $4 | $5 | $6 | $7 | $8=$9 | tio=$10 | tpipe=$11 | ΣTD=$12 | ops=$13 | η=$14 |" >>"${SUMMARY}"
}

run_case() {
  local family="$1" route="$2" param="$3" op="$4" n="$5" mode_tag="$6" rel="$7" primary="$8"
  shift 8 || true
  # remaining: extra env assignments as KEY=VAL
  local case_dir="${PROBE_ROOT}/${rel}"
  local tag="${family}_${route}_${param}_${op}_N${n}_${mode_tag}"
  local logf="${OUT}/logs/${tag}.log"
  local lean="${OUT}/lean/${tag}"
  local work="${OUT}/_prof_${tag}"
  local st="FAIL" tio="NA" tpipe="NA" td="NA" ops="NA" eta="NA" primary_us="NA" bin=""
  mkdir -p "${lean}"
  log "[RUN] ${tag}"

  if [[ ! -d "${case_dir}" ]]; then
    log "[MISS] ${tag} → ${rel}"
    append_row "$family" "$route" "$param" "$op" "$n" "$mode_tag" "MISS" "$primary" NA NA NA NA NA NA "$logf"
    return 1
  fi

  (
    cd "${case_dir}" || exit 91
    export ASCEND_DEVICE_ID HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1 ASCENDC_TRACK=ascend950
    export MULTI_INST="$n" RUN_ITERS=1 BATCH_INST="${BATCH_INST:-1}"
    export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
    # extra env
    local kv
    for kv in "$@"; do
      # shellcheck disable=SC2163
      export "$kv"
    done
    # SKIP_BUILD=1：二进制 + case 本地 libascendc_kernels_npu.so 齐全才跳过重编
    use_skip=0
    if [[ "${SKIP_BUILD}" == "1" ]] && bin="$(find_bin "${case_dir}")"; then
      export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:$(pwd)/build/lib:$(pwd)/lib:${ASCEND_HOME_PATH:-/usr/local/Ascend/cann-9.1.0}/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64:${LD_LIBRARY_PATH:-}"
      if [[ -f "$(pwd)/out/lib/libascendc_kernels_npu.so" || -f "$(pwd)/build/lib/libascendc_kernels_npu.so" || -f "$(pwd)/lib/libascendc_kernels_npu.so" ]]; then
        use_skip=1
      else
        echo "[runtime_env] SKIP_BUILD skipped: no libascendc_kernels_npu.so beside ${bin}"
      fi
    fi
    if [[ "${use_skip}" == "1" ]]; then
      {
        echo "[runtime_env] SKIP_BUILD=1 bin=${bin} REQUIRE_VERIFY=${REQUIRE_VERIFY}"
        echo "SOC=${SOC_VERSION} RUN_MODE=npu"
        if [[ -f scripts/gen_data.py ]]; then
          MULTI_INST="$n" RUN_ITERS=1 BATCH_INST="${BATCH_INST:-1}" python3 scripts/gen_data.py
        elif [[ -f gen_data.py ]]; then
          MULTI_INST="$n" RUN_ITERS=1 BATCH_INST="${BATCH_INST:-1}" python3 gen_data.py
        fi
        # 行缓冲：非 TTY 下 printf 全缓冲会导致 hang 时日志空白
        set +e
        timeout --foreground -k 20 "${BUDGET_CASE}" stdbuf -oL -eL "$bin"
        bin_rc=$?
        set -e
        if [[ "${bin_rc}" -ne 0 ]]; then
          echo "[FAIL] binary rc=${bin_rc}"
          exit "${bin_rc}"
        fi
        # 流程债：SKIP_BUILD 跳过了 run.sh 里的 verify_result.py → 这里补跑
        if [[ "${REQUIRE_VERIFY}" == "1" ]]; then
          if [[ -f scripts/verify_result.py ]]; then
            echo "[gate] REQUIRE_VERIFY=1 → scripts/verify_result.py"
            python3 scripts/verify_result.py
          elif [[ -f verify_result.py ]]; then
            echo "[gate] REQUIRE_VERIFY=1 → verify_result.py"
            python3 verify_result.py
          else
            echo "[gate] REQUIRE_VERIFY=1 but no verify_result.py — skip (case has no host check)"
          fi
        fi
      }
    else
      timeout --foreground -k 20 "${BUDGET_CASE}" bash run.sh -r npu -v "${SOC_VERSION}"
    fi
  ) >"${logf}" 2>&1 || true

  # run.sh：[SUCCESS]；SKIP_BUILD：需 [OK]/[T_io] 且 verify 门禁未 FAIL
  if grep -qE '\[SUCCESS\]|\[PASS\]|PASS:|done mode=|\[OK\]' "${logf}" \
    || (grep -qE '\[T_io\]' "${logf}" && ! grep -qE '\[FAIL\]|FAIL:' "${logf}"); then
    if grep -qE '\[FAIL\]|FAIL:|FAIL ' "${logf}"; then
      # SLH/DSA sometimes print FAIL after SUCCESS in retries — prefer last status
      if tail -40 "${logf}" | grep -qE '\[FAIL\]|FAIL:'; then
        st="FAIL"
      else
        st="PASS"
      fi
    else
      st="PASS"
    fi
  else
    st="FAIL"
  fi
  # REQUIRE_VERIFY：若存在 verify 脚本，日志须含 verify [PASS]/[SUCCESS] 痕迹或至少无 FAIL
  if [[ "$st" == "PASS" && "${REQUIRE_VERIFY}" == "1" ]]; then
    if [[ -f "${case_dir}/scripts/verify_result.py" || -f "${case_dir}/verify_result.py" ]]; then
      # DSA/KEM verify_result 常打 [OK] sig/pk match；run.sh 打 [SUCCESS]/[PASS]
      if ! grep -qE '\[PASS\]|\[SUCCESS\]|verify.*PASS|PASS\]|\[OK\].*match|\[OK\]' "${logf}"; then
        # SKIP_BUILD 路径应已跑 verify；若只有 [T_io] 而无 OK/PASS → 门禁失败
        if grep -qE '\[gate\] REQUIRE_VERIFY' "${logf}"; then
          st="FAIL"
          echo "[FAIL] ${tag} REQUIRE_VERIFY: verify_result ran but no PASS/OK marker" >>"${logf}"
        elif grep -qE 'SKIP_BUILD=1' "${logf}"; then
          st="FAIL"
          echo "[FAIL] ${tag} REQUIRE_VERIFY: SKIP_BUILD path missing verify gate" >>"${logf}"
        fi
      fi
    fi
  fi

  if [[ "$st" != "PASS" ]]; then
    log "[FAIL] ${tag} correctness (see ${logf})"
    append_row "$family" "$route" "$param" "$op" "$n" "$mode_tag" "$st" "$primary" NA NA NA NA NA NA "$logf"
    return 1
  fi

  read -r tio launches _ninst tpipe < <(python3 "${REPO_ROOT}/scripts/cannlab/parse_tio_from_log.py" "${logf}") || true
  [[ -z "${tio}" ]] && tio="NA"
  [[ -z "${tpipe}" ]] && tpipe="NA"

  bin="$(find_bin "${case_dir}")" || {
    log "[FAIL] ${tag} no binary after PASS"
    append_row "$family" "$route" "$param" "$op" "$n" "$mode_tag" "NO_BIN" "$primary" NA "$tio" "$tpipe" NA NA NA "$logf"
    return 1
  }

  # lean msprof（ΣTD）
  rm -rf "${work}"
  mkdir -p "${work}/msprof_raw"
  local bin_base bin_name
  bin_base="$(basename "$bin")"
  (
    cd "${case_dir}" || exit 91
    export ASCEND_DEVICE_ID HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
    export MULTI_INST="$n" RUN_ITERS=1 BATCH_INST="${BATCH_INST:-1}"
    export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
    local kv
    for kv in "$@"; do
      export "$kv"
    done
    export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:$(pwd)/build/lib:$(pwd)/lib:${ASCEND_HOME_PATH:-/usr/local/Ascend/cann-9.1.0}/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64:${LD_LIBRARY_PATH:-}"
    # place runnable next to cwd for msprof --application
    cp -f "$bin" "./${bin_base}"
    chmod +x "./${bin_base}"
    if [[ -f scripts/gen_data.py ]]; then
      MULTI_INST="$n" RUN_ITERS=1 BATCH_INST="${BATCH_INST:-1}" python3 scripts/gen_data.py >>"${logf}" 2>&1 || true
    elif [[ -f gen_data.py ]]; then
      MULTI_INST="$n" RUN_ITERS=1 BATCH_INST="${BATCH_INST:-1}" python3 gen_data.py >>"${logf}" 2>&1 || true
    fi
    timeout --foreground -k 20 "${BUDGET_PROF}" \
      msprof --application="./${bin_base}" --output="${work}/msprof_raw" --export=on \
      >"${lean}/msprof.log" 2>&1
  ) || true

  local lean_case
  lean_case="$(find "${work}" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
  if [[ -n "${lean_case}" ]]; then
    cp -a "${lean_case}" "${lean}/" 2>/dev/null || true
    td="$(extract_taskdur "${lean}")"
  else
    log "[WARN] ${tag} no PROF_* — see ${lean}/msprof.log"
    td="NA"
  fi

  if [[ "${primary}" == "sigma_td" ]]; then
    primary_us="${td}"
  else
    primary_us="${tpipe}"
  fi

  local t1_key="${family}_${route}_${param}_${op}_${mode_tag}_${primary}"
  if [[ "$n" == "1" && "${primary_us}" != "NA" ]]; then
    T1_PRIMARY["$t1_key"]="${primary_us}"
  fi
  if [[ -n "${T1_PRIMARY[$t1_key]:-}" && "${primary_us}" != "NA" ]]; then
    eta="$(python3 -c "print(f'{float(\"${T1_PRIMARY[$t1_key]}\")/float(\"${primary_us}\"):.4f}')" 2>/dev/null || echo NA)"
  fi
  if [[ "${primary_us}" != "NA" ]]; then
    ops="$(python3 -c "print(round(float(\"$n\")/(float(\"${primary_us}\")*1e-6)))" 2>/dev/null || echo NA)"
  fi

  if [[ "${primary_us}" == "NA" ]]; then
    st="METRIC_FAIL"
  fi

  log "[${st}] ${tag} primary=${primary}:${primary_us} T_io=${tio} T_pipe=${tpipe} ΣTD=${td} ops/s=${ops}"
  append_row "$family" "$route" "$param" "$op" "$n" "$mode_tag" "$st" "$primary" "$primary_us" "$tio" "$tpipe" "$td" "$ops" "$eta" "$logf"
  [[ "$st" == "PASS" ]]
}

# ---------- case lists ----------
build_mi1_jobs() {
  local param ks route op rshort id dir
  for param_k in "512:k2" "768:k3" "1024:k4"; do
    param="${param_k%%:*}"; ks="${param_k##*:}"
    for route in aiv-ntt cube-ntt; do
      rshort="${route%-ntt}"
      for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
        dir="ml-kem/ml-kem-${param}/${route}/stable-fips203-mlkem-${op}-${route}-${ks}"
        echo "kem|${rshort}|${param}|${op}|1|mi1|${dir}|sigma_td"
      done
    done
  done
  for param in 44 65 87; do
    for route in aiv-ntt cube-ntt; do
      rshort="${route%-ntt}"
      for op in keygen sign verify; do
        dir="ml-dsa/ml-dsa-${param}/${route}/stable-fips204-mldsa-${op}-${route}-${param}"
        echo "dsa|${rshort}|${param}|${op}|1|mi1|${dir}|sigma_td"
      done
    done
  done
  for hash in shake sha2; do
    for param in 128s 128f 192s 192f 256s 256f; do
      for op in keygen sign verify; do
        dir="slh-dsa/${hash}/slh-dsa-${hash}-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
        echo "slh-${hash}|aiv|${param}|${op}|1|mi1|${dir}|sigma_td"
      done
    done
  done
}

build_fullchip_jobs() {
  # 仅调度真正支持 MULTI_INST 的 1-launch 满核用例。
  # PKE（aiv/cube）Host 无 ParseMultiInst：旧表 N=40/20 实为 N=1 假标，不再排入 fullchip。
  local param ks route op rshort dir n
  for param_k in "512:k2" "768:k3" "1024:k4"; do
    param="${param_k%%:*}"; ks="${param_k##*:}"
    for route in aiv-ntt cube-ntt; do
      rshort="${route%-ntt}"
      n="${FULLCHIP_AIV_N}"
      [[ "$route" == cube-ntt ]] && n="${FULLCHIP_CUBE_N}"
      for op in kem-keygen kem-encaps kem-decaps; do
        dir="ml-kem/ml-kem-${param}/${route}/stable-fips203-mlkem-${op}-${route}-${ks}"
        echo "kem|${rshort}|${param}|${op}|${n}|fullchip|${dir}|sigma_td"
      done
    done
  done
  for param in 44 65 87; do
    for route in aiv-ntt cube-ntt; do
      rshort="${route%-ntt}"
      n="${FULLCHIP_AIV_N}"
      [[ "$route" == cube-ntt ]] && n="${FULLCHIP_CUBE_N}"
      for op in keygen sign verify; do
        dir="ml-dsa/ml-dsa-${param}/${route}/stable-fips204-mldsa-${op}-${route}-${param}"
        echo "dsa|${rshort}|${param}|${op}|${n}|fullchip|${dir}|sigma_td"
      done
    done
  done
  for hash in shake sha2; do
    for param in 128s 128f 192s 192f 256s 256f; do
      for op in keygen sign verify; do
        dir="slh-dsa/${hash}/slh-dsa-${hash}-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
        echo "slh-${hash}|aiv|${param}|${op}|${FULLCHIP_AIV_N}|fullchip|${dir}|sigma_td"
      done
    done
  done
}

# 仅 Cube Sign/Verify（设备 ExpandA 后重测）；不含 KeyGen/AIV/shard
build_dsa_cube_sv_jobs() {
  local param op dir n
  for param in 44 65 87; do
    for op in sign verify; do
      dir="ml-dsa/ml-dsa-${param}/cube-ntt/stable-fips204-mldsa-${op}-cube-ntt-${param}"
      echo "dsa|cube|${param}|${op}|1|mi1|${dir}|sigma_td"
    done
  done
  n="${FULLCHIP_CUBE_N}"
  for param in 44 65 87; do
    for op in sign verify; do
      dir="ml-dsa/ml-dsa-${param}/cube-ntt/stable-fips204-mldsa-${op}-cube-ntt-${param}"
      echo "dsa|cube|${param}|${op}|${n}|fullchip|${dir}|sigma_td"
    done
  done
}

build_shard_jobs() {
  local param op suffix dir
  # DSA shard: N=DSA_SHARD_N, primary T_pipe
  for param in 44 65 87; do
    for op in keygen sign verify; do
      if [[ "$op" == keygen ]]; then suffix="row-shard"; else suffix="a-shard"; fi
      dir="ml-dsa/ml-dsa-${param}/aiv-ntt-shard/stable-fips204-mldsa-${op}-aiv-ntt-${param}-${suffix}"
      echo "dsa-shard|aiv-shard|${param}|${op}|${DSA_SHARD_N}|shard|${dir}|t_pipe"
    done
  done
}

build_slh_shard_jobs() {
  local hash param op dir
  for hash in shake sha2; do
    for param in 128s 128f 192s 192f 256s 256f; do
      for op in keygen sign verify; do
        dir="slh-dsa/${hash}/slh-dsa-${hash}-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
        echo "slh-${hash}-shard|aiv|${param}|${op}|${SLH_SHARD_N}|slh-shard|${dir}|t_pipe"
      done
    done
  done
}

select_jobs() {
  case "${MODE}" in
  smoke)
    echo "kem|aiv|768|kem-encaps|1|smoke|ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k3|sigma_td"
    ;;
  mi1) build_mi1_jobs ;;
  fullchip)
    build_mi1_jobs
    build_fullchip_jobs
    ;;
  fullchip-only)
    # 仅真满核 1-launch（无 mi1）；PKE 已剔除
    build_fullchip_jobs
    ;;
  mc950)
    # 950PR 真满核重测：KEM/DSA/SLH MULTI_INST=56|28 + SLH SHARD+图 N=56
    # 不含 mi1（单核已测）；不含 DSA shard（N=16 设计宽，非满核）
    build_fullchip_jobs
    build_slh_shard_jobs
    ;;
  dsa-cube-sv|cube-sv|dsa-cube-sign-verify)
    build_dsa_cube_sv_jobs
    ;;
  shard) build_shard_jobs ;;
  slh-shard) build_slh_shard_jobs ;;
  all)
    build_mi1_jobs
    build_fullchip_jobs
    build_shard_jobs
    build_slh_shard_jobs
    ;;
  *)
    echo "unknown mode: ${MODE}" >&2
    echo "want: smoke|mi1|fullchip|fullchip-only|mc950|dsa-cube-sv|shard|slh-shard|all" >&2
    exit 2
    ;;
  esac
}

mapfile -t JOBS < <(select_jobs)
if [[ -n "${ONLY:-}" ]]; then
  filtered=()
  for row in "${JOBS[@]}"; do
    IFS='|' read -r family route param op n mode_tag rel primary <<<"${row}"
    id="${family}-${op}-${route}-${param}"
    [[ "${id}" == *"${ONLY}"* || "${ONLY}" == "${id}" || "${mode_tag}" == "${ONLY}" ]] && filtered+=("${row}")
  done
  JOBS=("${filtered[@]}")
fi

if [[ "${LIST_ONLY}" == "1" ]]; then
  printf '# LIST_ONLY mode=%s jobs=%d AIV=%s CUBE=%s SLH_SHARD=%s DSA_SHARD=%s SKIP_BUILD=%s\n' \
    "${MODE}" "${#JOBS[@]}" "${FULLCHIP_AIV_N}" "${FULLCHIP_CUBE_N}" "${SLH_SHARD_N}" "${DSA_SHARD_N}" "${SKIP_BUILD}"
  printf 'family|route|param|op|N|mode_tag|rel|primary\n'
  printf '%s\n' "${JOBS[@]}"
  exit 0
fi

# 流程债：含 shard 的 mode 跑前静态门禁（与 failfast lint 同源）
case "${MODE}" in
shard | slh-shard | all | fullchip | fullchip-only | mc950)
  log "[gate] cross-launch GM static check"
  set +e
  python3 "${PROBE_ROOT}/scripts/check_cross_launch_gm_950.py" | tee -a "${LIVE}"
  _gm_rc=$?
  set -e
  if [[ "${_gm_rc}" -ne 0 ]]; then
    log "[FAIL] cross-launch-gm gate rc=${_gm_rc}"
    exit "${_gm_rc}"
  fi
  ;;
esac

log "[start] mode=${MODE} jobs=${#JOBS[@]} SOC=${SOC_VERSION} REQUIRE_VERIFY=${REQUIRE_VERIFY} out=${OUT} resume_skip=${#SKIP_TAGS[@]} AIV=${FULLCHIP_AIV_N} CUBE=${FULLCHIP_CUBE_N} SLH_SHARD=${SLH_SHARD_N}"
pass=0
fail=0
skip=0
for row in "${JOBS[@]}"; do
  IFS='|' read -r family route param op n mode_tag rel primary <<<"${row}"
  tag="${family}_${route}_${param}_${op}_N${n}_${mode_tag}"
  if [[ -n "${SKIP_TAGS[$tag]:-}" ]]; then
    skip=$((skip + 1))
    continue
  fi
  extra=()
  case "${mode_tag}" in
  shard)
    if [[ "${op}" == keygen ]]; then
      # 与 910B3 by-route §7 对齐：POLY+PREP（ROW 与 POLY 互斥）
      extra+=(DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1)
    elif [[ "${op}" == sign ]]; then
      extra+=(DSA_SIGN_A_SHARD=1)
    else
      extra+=(DSA_VERIFY_A_SHARD=1)
    fi
    ;;
  slh-shard)
    # enable leaf/auth shard + graph orch when supported by run.sh
    extra+=(SLH_GRAPH_ORCH=1)
    if [[ "${op}" == keygen ]]; then
      extra+=(SLH_KEYGEN_LEAF_SHARD=1 KEYGEN_LEAF_SHARD=ON)
    elif [[ "${op}" == sign ]]; then
      extra+=(SLH_SIGN_AUTH_SHARD=1)
    else
      extra+=(SLH_VERIFY_AUTH_SHARD=1)
    fi
    # hash-specific param for gen_data
    if [[ "${family}" == slh-shake-shard ]]; then
      extra+=(SLH_PARAM="${param}" SLH_MODE="${op}" HASH=shake)
    else
      extra+=(SLH_PARAM="${param}" SLH_MODE="${op}" HASH=sha2)
    fi
    ;;
  mi1|fullchip|smoke)
    if [[ "${family}" == slh-shake || "${family}" == slh-sha2 ]]; then
      extra+=(SLH_PARAM="${param}" SLH_MODE="${op}")
      [[ "${family}" == slh-shake ]] && extra+=(HASH=shake)
      [[ "${family}" == slh-sha2 ]] && extra+=(HASH=sha2)
      # ensure 1-launch no shard
      extra+=(SLH_KEYGEN_LEAF_SHARD=0 KEYGEN_LEAF_SHARD=OFF)
    fi
    ;;
  esac

  set +e
  if run_case "$family" "$route" "$param" "$op" "$n" "$mode_tag" "$rel" "$primary" "${extra[@]}"; then
    pass=$((pass + 1))
  else
    fail=$((fail + 1))
  fi
  set -e
done

{
  echo
  echo "## Result"
  echo "- PASS/METRIC_OK (this run): ${pass}"
  echo "- FAIL (this run): ${fail}"
  echo "- skipped_pass: ${skip}"
  echo "- jobs: ${#JOBS[@]}"
  echo "- tsv: \`${TSV}\`"
} >>"${SUMMARY}"
log "[done] pass=${pass} fail=${fail} skip=${skip} → ${SUMMARY}"
# non-zero if any fail — caller may continue aggregating
exit "$([[ "${fail}" -eq 0 ]] && echo 0 || echo 1)"
