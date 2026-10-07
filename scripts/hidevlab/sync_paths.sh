#!/usr/bin/env bash
# sync_paths.sh — HiDevLab 增量同步：只推指定相对路径（推荐日常用法）
#
# 前提：人侧 READY + agent_connect CONNECT_OK（本脚本会再探活一次）。
# 远端根：/workspace/ascendc
#
# 用法：
#   bash scripts/hidevlab/sync_paths.sh ascendc-tests/add_custom scripts/env.sh scripts/runtime_env.sh scripts/npu_device_map.sh scripts/hidevlab
#   bash scripts/hidevlab/sync_paths.sh --smoke-add-custom   # 预设冒烟所需路径
#
# 成功：打印各路径 sha256 本机/远端对照；SYNC_PATHS_OK
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
# shellcheck source=lib_ssh.sh
source "${SCRIPT_DIR}/lib_ssh.sh"

PATHS=()
while [ $# -gt 0 ]; do
  case "$1" in
    --smoke-add-custom)
      PATHS+=(
        ascendc-tests/add_custom
        scripts/env.sh
        scripts/runtime_env.sh
        scripts/npu_device_map.sh
        scripts/hidevlab
      )
      shift
      ;;
    -h|--help)
      sed -n '2,16p' "$0"
      exit 0
      ;;
    *)
      PATHS+=("$1")
      shift
      ;;
  esac
done

if [ "${#PATHS[@]}" -eq 0 ]; then
  echo "usage: $0 <rel-path> [<rel-path>...] | --smoke-add-custom" >&2
  exit 2
fi

cd "${REPO_ROOT}"
hidevlab_ensure_connect
HOST="${HIDEVLAB_HOST:-hidevlab-npu}"
ROOT="${HIDEVLAB_REMOTE_ROOT}"
RSH="$(hidevlab_rsync_rsh)"

mapfile -t EX_ART < <(hidevlab_rsync_exclude_artifacts)
mapfile -t EX_BIN < <(hidevlab_rsync_exclude_host_bins)

hidevlab_ssh "mkdir -p '${ROOT}'"

for rel in "${PATHS[@]}"; do
  rel="${rel#./}"
  if [ ! -e "${REPO_ROOT}/${rel}" ]; then
    echo "[sync-paths] FATAL: missing local ${rel}" >&2
    exit 1
  fi
  echo "[sync-paths] → ${HOST}:${ROOT}/${rel}"
  if [ -d "${REPO_ROOT}/${rel}" ]; then
    hidevlab_ssh "mkdir -p '${ROOT}/${rel}'"
    # trailing slash: sync contents into dest dir
    rsync -az --delete --timeout=120 \
      -e "$RSH" \
      "${EX_ART[@]}" "${EX_BIN[@]}" \
      "${REPO_ROOT}/${rel}/" "root@${HOST}:${ROOT}/${rel}/"
  else
    parent="$(dirname "${rel}")"
    hidevlab_ssh "mkdir -p '${ROOT}/${parent}'"
    rsync -az --timeout=120 \
      -e "$RSH" \
      "${EX_BIN[@]}" \
      "${REPO_ROOT}/${rel}" "root@${HOST}:${ROOT}/${rel}"
  fi
done

echo "[sync-paths] verify sha256 (sample files)"
ok=1
for rel in "${PATHS[@]}"; do
  rel="${rel#./}"
  if [ -f "${REPO_ROOT}/${rel}" ]; then
    files=("${rel}")
  else
    # up to 5 regular files under tree（避开 rsync 排除的产物目录）
    mapfile -t files < <(cd "${REPO_ROOT}" && find "${rel}" -type f \
      ! -path '*/build/*' ! -path '*/build_*/*' ! -path '*/sim_log/*' \
      ! -path '*/npuchk/*' ! -path '*/cceprint/*' ! -path '*/OPPROF_*/*' \
      ! -path '*/input/*' ! -path '*/output/*' ! -path '*/__pycache__/*' \
      ! -name '*.o' ! -name '*.so' ! -name '*.bin' | head -5)
  fi
  for f in "${files[@]}"; do
    local_h="$(sha256sum "${REPO_ROOT}/${f}" | awk '{print $1}')"
    remote_h="$(hidevlab_ssh "sha256sum '${ROOT}/${f}'" | awk '{print $1}')"
    if [ "${local_h}" = "${remote_h}" ] && [ -n "${local_h}" ]; then
      echo "  OK  ${f}"
    else
      echo "  FAIL ${f} local=${local_h:-?} remote=${remote_h:-?}" >&2
      ok=0
    fi
  done
done

if [ "$ok" != 1 ]; then
  echo "[sync-paths] FATAL: checksum mismatch" >&2
  exit 1
fi
echo "SYNC_PATHS_OK host=${HOST} root=${ROOT} npaths=${#PATHS[@]}"
