#!/usr/bin/env bash
# Ascend950 · 自研 stable 算子矩阵（默认 FAIL-FAST）
#
# 任一用例：编译失败 / 运行非 0 / 对拍失败 → 立即退出，写 FAIL 报告，不再继续后面的用例。
# 禁止「跑完全矩阵才汇总」；修完再重跑本脚本。
#
# Usage:
#   source ../../scripts/ascend950/use-cann91.sh   # 或本脚本自动 source
#   bash scripts/run-matrix-failfast.sh            # 默认 smoke 再 ops12
#   bash scripts/run-matrix-failfast.sh smoke
#   bash scripts/run-matrix-failfast.sh kem-ops12
#   bash scripts/run-matrix-failfast.sh dsa18          # ML-DSA aiv+cube × 44/65/87 = 18
#   bash scripts/run-matrix-failfast.sh dsa-shard9     # ML-DSA aiv-ntt-shard = 9
#   bash scripts/run-matrix-failfast.sh dsa27          # dsa18 + shard9
#   bash scripts/run-matrix-failfast.sh slh36          # SLH-DSA SHAKE+SHA2 × 6 params × 3 ops
#   bash scripts/run-matrix-failfast.sh all            # kem + dsa27 + slh36
#   bash scripts/run-matrix-failfast.sh lint           # 仅静态门禁（跨 launch GM）
#   ONLY=dsa-keygen-aiv-44 bash scripts/run-matrix-failfast.sh dsa18
#   FAIL_FAST=0 bash ...   # 显式关闭（不推荐）
#
# 流程债门禁（见 GATE_950.md）：
#   - aiv-ntt-shard 用例必须带真实 shard 环境变量（禁止默认 A_SHARD=0 假绿）
#   - 跑前静态扫描跨 Host launch 标量 GM 写
#   - 日志断言 shard 标志已生效；verify_result 由各 run.sh 执行
set -euo pipefail

PROBE_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${PROBE_ROOT}/../.." && pwd)"
MODE="${1:-default}"
SOC_VERSION="${SOC_VERSION:-Ascend950PR_9599}"
RUN_MODE="${RUN_MODE:-npu}"
FAIL_FAST="${FAIL_FAST:-1}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
DSA_SHARD_N="${DSA_SHARD_N:-16}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
OUT="${OUT:-${PROBE_ROOT}/runs/failfast-${STAMP}}"
mkdir -p "${OUT}"
LIVE="${OUT}/live.txt"
SUMMARY="${OUT}/SUMMARY.md"
: >"${LIVE}"

export ASCEND_DEVICE_ID
export ASCENDC_TRACK=ascend950
export ASCENDC_CASE_SUPPORTS_NPU=1
# HiDevLab cann set_env.sh 在 set -u 下会读未定义 PYTHONPATH/CMAKE_PREFIX_PATH
export PYTHONPATH="${PYTHONPATH:-}"
export CMAKE_PREFIX_PATH="${CMAKE_PREFIX_PATH:-}"
export ASCEND91_SET_ENV="${ASCEND91_SET_ENV:-/usr/local/Ascend/cann/set_env.sh}"

log() { printf '%s\n' "$*" | tee -a "${LIVE}"; }

# lint 模式：不需要 CANN / numpy / ACVP，只跑静态门禁
if [[ "${MODE}" == "lint" ]]; then
  log "[lint] cross-launch GM static check"
  set +e
  python3 "${PROBE_ROOT}/scripts/check_cross_launch_gm_950.py" | tee -a "${LIVE}"
  rc=$?
  set -e
  {
    echo "# probe-stable-ops-950 lint"
    echo "- stamp: ${STAMP}"
    echo "- cross_launch_gm_rc: ${rc}"
  } >"${SUMMARY}"
  if [[ "${rc}" -ne 0 ]]; then
    log "[FAIL] lint cross-launch-gm rc=${rc}"
    exit "${rc}"
  fi
  log "[PASS] lint"
  exit 0
fi

if [[ "${ASCENDC_TRACK}" == "ascend950" ]]; then
  set +u
  # shellcheck source=/dev/null
  source "${REPO_ROOT}/scripts/ascend950/use-cann91.sh"
  set -u
fi

# Host gen_data / verify / liboqs-ref 依赖（HiDevLab 精简镜像常缺）
if command -v apt-get >/dev/null 2>&1; then
  need_apt=()
  python3 -c "import numpy" 2>/dev/null || need_apt+=(python3-numpy)
  # PKE ref 链接 -lcrypto；缺 headers/libs 时 ensure_host_arch_liboqs_refs 会炸
  if ! pkg-config --exists libcrypto 2>/dev/null && [[ ! -f /usr/include/openssl/crypto.h ]]; then
    need_apt+=(libssl-dev)
  fi
  if ((${#need_apt[@]})); then
    log "[deps] apt-get install ${need_apt[*]}"
    export DEBIAN_FRONTEND=noninteractive
    apt-get update -qq
    apt-get install -y -qq "${need_apt[@]}"
  fi
elif ! python3 -c "import numpy" 2>/dev/null; then
  log "[deps] pip install numpy"
  python3 -m pip install --user -q numpy
fi
if ! python3 -c "import numpy" 2>/dev/null; then
  echo "[FATAL] numpy still missing" >&2
  exit 3
fi
# 确保 host-arch liboqs refs 齐（缺 PKE/MLDSA 脚本时 gen_data 会 FATAL）
if [[ -f "${REPO_ROOT}/scripts/ensure_host_arch_liboqs_refs.sh" ]]; then
  log "[deps] ensure_host_arch_liboqs_refs"
  bash "${REPO_ROOT}/scripts/ensure_host_arch_liboqs_refs.sh"
fi
# HiDevLab 精简同步常漏 verify/fixture 脚本；缺则 fail-fast 前硬停
_missing=()
for _req in \
  scripts/kernel-run-timeout.sh \
  scripts/liboqs_kem_fixture.py \
  scripts/liboqs_kem_vs_ascendc_verify.py \
  scripts/liboqs_pke_fixture.py \
  scripts/liboqs_pke_vs_ascendc_verify.py \
  scripts/liboqs_mldsa_fixture.py \
  scripts/liboqs_mldsa_vs_ascendc_verify.py \
  AGENTS.md
do
  [[ -e "${REPO_ROOT}/${_req}" ]] || _missing+=("${_req}")
done
# DSA/SLH gen_data 依赖 ACVP JSON（rsync 默认排除 thirdparty/，需单独 sync_paths）
case "${MODE}" in
dsa18 | dsa-shard9 | shard9 | dsa27 | dsa | all)
  for _req in \
    thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-keyGen-FIPS204/internalProjection.json \
    thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-sigGen-FIPS204/internalProjection.json \
    thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-sigVer-FIPS204/internalProjection.json
  do
    [[ -e "${REPO_ROOT}/${_req}" ]] || _missing+=("${_req}")
  done
  ;;
esac
case "${MODE}" in
slh36 | slh | all)
  for _req in \
    thirdparty/liboqs/tests/ACVP_Vectors/SLH-DSA-keyGen-FIPS205/internalProjection.json \
    thirdparty/liboqs/tests/ACVP_Vectors/SLH-DSA-sigGen-FIPS205/internalProjection.json \
    thirdparty/liboqs/tests/ACVP_Vectors/SLH-DSA-sigVer-FIPS205/internalProjection.json
  do
    [[ -e "${REPO_ROOT}/${_req}" ]] || _missing+=("${_req}")
  done
  ;;
esac
if ((${#_missing[@]})); then
  echo "[FATAL] missing host files (sync from agent workspace): ${_missing[*]}" >&2
  exit 3
fi

fail_stop() {
  local id="$1" rc="$2" logf="$3"
  {
    echo "# FAIL-FAST STOP"
    echo "- stamp: ${STAMP}"
    echo "- failed_id: \`${id}\`"
    echo "- rc: ${rc}"
    echo "- log: \`${logf}\`"
    echo "- policy: **stopped immediately**; fix comprehensively before re-run"
    echo
    echo "## Tail"
    echo '```'
    tail -80 "${logf}" 2>/dev/null || true
    echo '```'
  } >"${SUMMARY}"
  log "[FAIL-FAST] STOP id=${id} rc=${rc} → ${SUMMARY}"
  exit "${rc}"
}

# id|relpath_under_probe
SMOKE=(
  "smoke-ep-cube-768|ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3"
  "smoke-ep-aiv-768|ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k3"
)

KEM_OPS12=()
for param_k in "512:k2" "768:k3" "1024:k4"; do
  param="${param_k%%:*}"
  ks="${param_k##*:}"
  for route in cube-ntt aiv-ntt; do
    rshort="${route%-ntt}"
    for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
      id="${op}-${rshort}-${param}"
      dir="ml-kem/ml-kem-${param}/${route}/stable-fips203-mlkem-${op}-${route}-${ks}"
      KEM_OPS12+=("${id}|${dir}")
    done
  done
done

DSA18=()
for param in 44 65 87; do
  for route in cube-ntt aiv-ntt; do
    rshort="${route%-ntt}"
    for op in keygen sign verify; do
      id="dsa-${op}-${rshort}-${param}"
      dir="ml-dsa/ml-dsa-${param}/${route}/stable-fips204-mldsa-${op}-${route}-${param}"
      DSA18+=("${id}|${dir}")
    done
  done
done

# aiv-ntt-shard：keygen=row-shard，sign/verify=a-shard
DSA_SHARD9=()
for param in 44 65 87; do
  for op in keygen sign verify; do
    if [[ "${op}" == "keygen" ]]; then
      suffix="row-shard"
    else
      suffix="a-shard"
    fi
    id="dsa-${op}-aiv-shard-${param}"
    dir="ml-dsa/ml-dsa-${param}/aiv-ntt-shard/stable-fips204-mldsa-${op}-aiv-ntt-${param}-${suffix}"
    DSA_SHARD9+=("${id}|${dir}")
  done
done

# SLH-DSA：SHAKE+SHA2 × {128s,128f,192s,192f,256s,256f} × keygen/sign/verify = 36
SLH36=()
for hash in shake sha2; do
  for param in 128s 128f 192s 192f 256s 256f; do
    for op in keygen sign verify; do
      id="slh-${hash}-${op}-${param}"
      dir="slh-dsa/${hash}/slh-dsa-${hash}-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
      SLH36+=("${id}|${dir}")
    done
  done
done

select_cases() {
  case "${MODE}" in
  smoke) printf '%s\n' "${SMOKE[@]}" ;;
  kem-ops12 | ops12) printf '%s\n' "${KEM_OPS12[@]}" ;;
  dsa18) printf '%s\n' "${DSA18[@]}" ;;
  dsa-shard9 | shard9) printf '%s\n' "${DSA_SHARD9[@]}" ;;
  dsa27 | dsa)
    printf '%s\n' "${DSA18[@]}"
    printf '%s\n' "${DSA_SHARD9[@]}"
    ;;
  slh36 | slh) printf '%s\n' "${SLH36[@]}" ;;
  default)
    printf '%s\n' "${SMOKE[@]}"
    printf '%s\n' "${KEM_OPS12[@]}"
    ;;
  all)
    printf '%s\n' "${SMOKE[@]}"
    printf '%s\n' "${KEM_OPS12[@]}"
    printf '%s\n' "${DSA18[@]}"
    printf '%s\n' "${DSA_SHARD9[@]}"
    printf '%s\n' "${SLH36[@]}"
    ;;
  *)
    echo "unknown mode: ${MODE}" >&2
    exit 2
    ;;
  esac
}

mapfile -t CASES < <(select_cases)
if [[ -n "${ONLY:-}" ]]; then
  IFS=',' read -r -a only_ids <<<"${ONLY}"
  filtered=()
  for row in "${CASES[@]}"; do
    id="${row%%|*}"
    for want in "${only_ids[@]}"; do
      if [[ "${id}" == "${want}" ]]; then
        filtered+=("${row}")
      fi
    done
  done
  CASES=("${filtered[@]}")
fi

{
  echo "# probe-stable-ops-950 fail-fast matrix"
  echo "- stamp: ${STAMP}"
  echo "- mode: ${MODE}"
  echo "- SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} FAIL_FAST=${FAIL_FAST}"
  echo "- DSA_SHARD_N=${DSA_SHARD_N}"
  echo "- cases: ${#CASES[@]}"
  echo "- gates: cross-launch-gm + shard-env assert（见 GATE_950.md）"
  echo
} >"${SUMMARY}"

# 跑前静态门禁：跨 Host launch 标量 GM 写（流程债推广）
log "[gate] cross-launch GM static check"
set +e
python3 "${PROBE_ROOT}/scripts/check_cross_launch_gm_950.py" | tee -a "${LIVE}"
_gm_rc=$?
set -e
if [[ "${_gm_rc}" -ne 0 ]]; then
  echo "cross-launch GM static check failed" >"${OUT}/lint-cross-launch-gm.log"
  fail_stop "lint-cross-launch-gm" "${_gm_rc}" "${OUT}/lint-cross-launch-gm.log"
fi

# 按用例路径导出真实 shard 环境（禁止默认 A_SHARD=0 / POLY=0 假绿）
shard_env_for() {
  local rel="$1"
  local -n _out="$2"
  _out=()
  case "${rel}" in
  *aiv-ntt-shard*sign*a-shard* | *aiv-ntt-shard*/*-sign-*-a-shard*)
    _out+=(DSA_SIGN_A_SHARD=1 "MULTI_INST=${DSA_SHARD_N}" RUN_ITERS=1)
    ;;
  *aiv-ntt-shard*verify*a-shard* | *aiv-ntt-shard*/*-verify-*-a-shard*)
    _out+=(DSA_VERIFY_A_SHARD=1 "MULTI_INST=${DSA_SHARD_N}" RUN_ITERS=1)
    ;;
  *aiv-ntt-shard*keygen*row-shard* | *aiv-ntt-shard*/*-keygen-*-row-shard*)
    # 与 lean / 910B3 by-route §7 对齐：POLY+PREP（ROW 与 POLY 互斥）
    _out+=(DSA_KEYGEN_POLY_SHARD=1 DSA_KEYGEN_PREP_SHARD=1 DSA_KEYGEN_ROW_SHARD=0
      "MULTI_INST=${DSA_SHARD_N}" RUN_ITERS=1 KEYGEN_MEM=gm)
    ;;
  esac
}

# 日志断言：shard 路径确实开了分片（防 env 被吞 / 默认 0）
assert_shard_log() {
  local rel="$1" logf="$2"
  case "${rel}" in
  *aiv-ntt-shard*sign*a-shard* | *aiv-ntt-shard*/*-sign-*-a-shard*)
    grep -qE '\[DSA_SIGN_A_SHARD\] 1|A_SHARD=1' "${logf}" || return 1
    ;;
  *aiv-ntt-shard*verify*a-shard* | *aiv-ntt-shard*/*-verify-*-a-shard*)
    grep -qE '\[DSA_VERIFY_A_SHARD\] 1|A_SHARD=1' "${logf}" || return 1
    ;;
  *aiv-ntt-shard*keygen*row-shard* | *aiv-ntt-shard*/*-keygen-*-row-shard*)
    grep -qE '\[DSA_KEYGEN_POLY_SHARD\] 1|POLY_SHARD=1' "${logf}" || return 1
    ;;
  esac
  return 0
}

log "[start] mode=${MODE} cases=${#CASES[@]} SOC=${SOC_VERSION} FAIL_FAST=${FAIL_FAST} DSA_SHARD_N=${DSA_SHARD_N} out=${OUT}"

pass=0
for row in "${CASES[@]}"; do
  id="${row%%|*}"
  rel="${row#*|}"
  case_dir="${PROBE_ROOT}/${rel}"
  logf="${OUT}/${id}.log"
  if [[ ! -x "${case_dir}/run.sh" && ! -f "${case_dir}/run.sh" ]]; then
    log "[MISS] ${id} → ${rel}"
    if [[ "${FAIL_FAST}" == "1" ]]; then
      echo "missing run.sh" >"${logf}"
      fail_stop "${id}" 3 "${logf}"
    fi
    continue
  fi
  shard_env=()
  shard_env_for "${rel}" shard_env
  if ((${#shard_env[@]})); then
    log "[RUN] ${id} env=${shard_env[*]}"
  else
    log "[RUN] ${id}"
  fi
  set +e
  (
    cd "${case_dir}"
    for kv in "${shard_env[@]+"${shard_env[@]}"}"; do
      # shellcheck disable=SC2163
      export "${kv}"
    done
    bash run.sh -r "${RUN_MODE}" -v "${SOC_VERSION}"
  ) >"${logf}" 2>&1
  rc=$?
  set -e
  if [[ "${rc}" -ne 0 ]]; then
    log "[FAIL] ${id} rc=${rc} log=${logf}"
    if [[ "${FAIL_FAST}" == "1" ]]; then
      fail_stop "${id}" "${rc}" "${logf}"
    fi
  elif ! assert_shard_log "${rel}" "${logf}"; then
    {
      echo "[FAIL] shard-env assert: expected real shard flags in log for ${rel}"
      echo "hint: failfast must export DSA_*_SHARD=1 (see GATE_950.md)"
      tail -40 "${logf}" || true
    } >>"${logf}"
    log "[FAIL] ${id} shard-env assert (A_SHARD/POLY still 0?) log=${logf}"
    if [[ "${FAIL_FAST}" == "1" ]]; then
      fail_stop "${id}" 4 "${logf}"
    fi
  else
    pass=$((pass + 1))
    log "[PASS] ${id}"
    echo "- PASS \`${id}\`" >>"${SUMMARY}"
  fi
done

{
  echo
  echo "## Result"
  echo "- PASS: ${pass}/${#CASES[@]}"
  echo "- FAIL_FAST did not trigger"
} >>"${SUMMARY}"
log "[done] PASS ${pass}/${#CASES[@]} → ${SUMMARY}"
