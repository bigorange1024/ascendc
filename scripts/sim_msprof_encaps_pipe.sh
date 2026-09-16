#!/usr/bin/env bash
# SIM 采集 Encaps 流水（msprof op simulator → OPPROF_*/prof_sim）
# 用法：
#   bash scripts/sim_msprof_encaps_pipe.sh EP07
#   bash scripts/sim_msprof_encaps_pipe.sh AE-P
#   bash scripts/sim_msprof_encaps_pipe.sh both
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck source=/dev/null
source "${ROOT}/scripts/env.sh"

SOC="${SOC_VERSION:-Ascend910B4}"
ART="${ART_DIR:-${ROOT}/qa/artifacts/sim-pipe-encaps}"
MSPROF_TIMEOUT_MIN="${MSPROF_TIMEOUT_MIN:-120}"
MSPROF_WALL_TIMEOUT_SEC="${MSPROF_WALL_TIMEOUT_SEC:-7200}"
MSPROF_AIC_METRICS_SIM="${MSPROF_AIC_METRICS_SIM:-PipeUtilization}"
MSPROF_LAUNCH_COUNT_SIM="${MSPROF_LAUNCH_COUNT_SIM:-1}"
KEEP_SIM_DUMPS="${KEEP_SIM_DUMPS:-1}"  # 保留 dump 便于对图
export KEEP_SIM_DUMPS

mkdir -p "${ART}"

profile_one() {
  local id="$1"
  local case_dir="$2"
  local stamp
  stamp="$(date -u +%Y%m%dT%H%M%SZ)"
  local log="${ART}/${id}-${stamp}.log"
  local prof_out="${case_dir}/prof_sim"
  local art_case="${ART}/${id}"

  echo "[${id}] case=${case_dir}" | tee "${log}"
  cd "${case_dir}"

  # 1) 编 sim 二进制（可 SKIP_BUILD=1）
  echo "[${id}] build/gen via SIM_DIRECT=1 (golden path)…" | tee -a "${log}"
  SIM_DIRECT=1 KEEP_SIM_DUMPS="${KEEP_SIM_DUMPS}" \
    bash run.sh -r sim -v "${SOC}" 2>&1 | tee -a "${log}"
  test -x ./ascendc_kernels_bbit

  # 2) 重刷输入（msprof 会再跑一遍 kernel）
  rm -rf input output
  mkdir -p input output
  python3 scripts/gen_data.py

  # 3) 绑定 SIM 环境
  # shellcheck source=/dev/null
  source "${ROOT}/scripts/sim_env.sh"
  # 强制非 DIRECT：msprof 路径；sim_env 默认会写回 SIM_DIRECT=1，这里覆盖
  sim_env_export "${case_dir}" "${ROOT}"
  export SIM_DIRECT=0
  # shellcheck source=/dev/null
  source "${ROOT}/scripts/camodel_sim_log.sh" "${case_dir}"
  export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"

  rm -rf "${prof_out}"
  mkdir -p "${prof_out}"
  # 清掉旧 OPPROF，避免认错
  find . -maxdepth 1 -type d -name 'OPPROF_*' -exec rm -rf {} + 2>/dev/null || true

  echo "[${id}] msprof op simulator → ${prof_out}" | tee -a "${log}"
  echo "[${id}] metrics=${MSPROF_AIC_METRICS_SIM} launch=${MSPROF_LAUNCH_COUNT_SIM} timeout=${MSPROF_TIMEOUT_MIN}min wall=${MSPROF_WALL_TIMEOUT_SEC}s" | tee -a "${log}"

  local rc=0
  local cmd=(
    msprof op simulator ./ascendc_kernels_bbit
    --soc-version="${SOC}"
    --output="${prof_out}"
    --aic-metrics="${MSPROF_AIC_METRICS_SIM}"
    --launch-count="${MSPROF_LAUNCH_COUNT_SIM}"
    --timeout="${MSPROF_TIMEOUT_MIN}"
  )
  if command -v timeout >/dev/null 2>&1 && [[ "${MSPROF_WALL_TIMEOUT_SEC}" != "0" ]]; then
    timeout --foreground "${MSPROF_WALL_TIMEOUT_SEC}" "${cmd[@]}" 2>&1 | tee -a "${log}" || rc=$?
  else
    "${cmd[@]}" 2>&1 | tee -a "${log}" || rc=$?
  fi

  chmod -R u+rwX,go+rX "${prof_out}" 2>/dev/null || true
  local opprof
  opprof="$(ls -dt "${case_dir}"/OPPROF_* 2>/dev/null | head -1 || true)"
  if [[ -n "${opprof}" ]]; then
    chmod -R u+rwX,go+rX "${opprof}" 2>/dev/null || true
    ln -sfn "${opprof}" "${prof_out}/latest" 2>/dev/null || true
  fi

  mkdir -p "${art_case}"
  {
    echo "id=${id}"
    echo "rc=${rc}"
    echo "case=${case_dir}"
    echo "prof_sim=${prof_out}"
    echo "opprof=${opprof:-}"
    echo "stamp=${stamp}"
  } >"${art_case}/PATHS.txt"

  # 索引关键产物
  {
    echo "=== csv ==="
    find "${prof_out}" ${opprof:+"${opprof}"} -type f -name '*.csv' 2>/dev/null | sort
    echo "=== json ==="
    find "${prof_out}" ${opprof:+"${opprof}"} -type f -name '*.json' 2>/dev/null | sort
    echo "=== html ==="
    find "${prof_out}" ${opprof:+"${opprof}"} -type f -name '*.html' 2>/dev/null | sort
    echo "=== pipe/timeline-ish ==="
    find "${prof_out}" ${opprof:+"${opprof}"} -type f \( -iname '*pipe*' -o -iname '*timeline*' -o -iname '*trace*' -o -iname '*chrome*' \) 2>/dev/null | sort
  } | tee "${art_case}/ARTIFACT_INDEX.txt" | tee -a "${log}"

  # 复制轻量可读文件到 artifacts（避免整树 GB dump）
  if [[ -n "${opprof}" && -d "${opprof}" ]]; then
    rsync -a --include='*/' \
      --include='*.json' --include='*.csv' --include='*.html' --include='*.txt' --include='*.md' \
      --exclude='*' \
      "${opprof}/" "${art_case}/opprof-light/" 2>/dev/null || true
  fi
  rsync -a --include='*/' \
    --include='*.json' --include='*.csv' --include='*.html' --include='*.txt' \
    --exclude='*' \
    "${prof_out}/" "${art_case}/prof_sim-light/" 2>/dev/null || true

  echo "[${id}] done rc=${rc}" | tee -a "${log}"
  return "${rc}"
}

target="${1:-both}"
rc_all=0
case "${target}" in
  EP07|ep07|cann)
    profile_one EP07 "${ROOT}/graph-tests/enc_cann_ntt/EP07-encaps-1launch" || rc_all=$?
    ;;
  AE-P|aep|aiv)
    profile_one AE-P "${ROOT}/graph-tests/aiv-kem-vector-sim/AE-P-encaps" || rc_all=$?
    ;;
  both)
    profile_one EP07 "${ROOT}/graph-tests/enc_cann_ntt/EP07-encaps-1launch" || rc_all=$?
    profile_one AE-P "${ROOT}/graph-tests/aiv-kem-vector-sim/AE-P-encaps" || rc_all=$?
    ;;
  *)
    echo "usage: $0 EP07|AE-P|both" >&2
    exit 2
    ;;
esac
exit "${rc_all}"
