#!/usr/bin/env bash
# sync_repo_via_bundle.sh — Cursor → CANNLab 无 GitHub 凭据时的代码同步
#
# 根因：CANNLab 容器 origin=https://github.com/... 但无 token，git pull/fetch 必挂。
# 文档里的 `git pull --ff-only` 在本环境不可用；本脚本用 git bundle + scp 推送。
#
# 用法（Cursor 侧，已 push 的 tip 或本地 HEAD）：
#   bash scripts/cannlab/sync_repo_via_bundle.sh
#   bash scripts/cannlab/sync_repo_via_bundle.sh --ref HEAD
#   REMOTE_BASE=auto bash scripts/cannlab/sync_repo_via_bundle.sh
#
# 成功判据：远端 `git rev-parse HEAD` == 本地 tip；打印 SYNC_OK=<sha>
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib_ssh.sh
source "${SCRIPT_DIR}/lib_ssh.sh"

REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
REF="${1:-}"
if [[ "${REF}" == "--ref" ]]; then
  REF="${2:?}"
  shift 2 || true
elif [[ "${REF}" == -* ]]; then
  echo "usage: $0 [--ref REF]" >&2
  exit 2
fi
REF="${REF:-HEAD}"

cd "${REPO_ROOT}"
TIP="$(git rev-parse "${REF}")"
TIP_SHORT="$(git rev-parse --short "${TIP}")"
echo "[sync] local tip=${TIP_SHORT} ($(git log -1 --oneline "${TIP}"))"

cannlab_pick_host
cannlab_ssh_try 'touch /mnt/workspace/.agent_heartbeat; mkdir -p /mnt/workspace/sync'

# Discover a commit the remote already has (prefer main tip, else any HEAD)
REMOTE_BASE="${REMOTE_BASE:-auto}"
if [[ "${REMOTE_BASE}" == "auto" ]]; then
  REMOTE_BASE="$(
    cannlab_ssh_try 'cd /mnt/workspace/ascendc && git rev-parse HEAD 2>/dev/null'
  )" || true
  REMOTE_BASE="$(echo "${REMOTE_BASE}" | grep -E '^[0-9a-f]{40}$' | tail -1 || true)"
fi
if [[ -z "${REMOTE_BASE}" ]]; then
  echo "[sync] FATAL: cannot read remote HEAD" >&2
  exit 1
fi
echo "[sync] remote base=${REMOTE_BASE:0:12}"

if ! git cat-file -t "${REMOTE_BASE}" >/dev/null 2>&1; then
  echo "[sync] WARN: remote HEAD ${REMOTE_BASE:0:12} not in local object DB — falling back to full-ish range origin/main~50..TIP" >&2
  RANGE="HEAD"
  # Prefer a shallow-ish complete bundle of tip alone requires all parents; use --all objects via archive of pack
  BUNDLE="/tmp/ascendc-sync-${TIP_SHORT}.bundle"
  git bundle create "${BUNDLE}" "${TIP}"
else
  if [[ "${REMOTE_BASE}" == "${TIP}" ]]; then
    echo "[sync] already in sync SYNC_OK=${TIP_SHORT}"
    exit 0
  fi
  # 注意：git bundle 对「裸 SHA..裸 SHA」在部分版本会误判 empty；正端必须用 ref（HEAD/分支名）
  RANGE="${REMOTE_BASE}..HEAD"
  BUNDLE="/tmp/ascendc-sync-${TIP_SHORT}.bundle"
  ahead_n="$(git rev-list --count "${REMOTE_BASE}..HEAD" 2>/dev/null || echo 0)"
  if [[ "${ahead_n}" == "0" ]]; then
    echo "[sync] empty ${REMOTE_BASE:0:12}..HEAD (remote ahead/diverged) — bundle HEAD~50..HEAD"
    if git rev-parse --verify "HEAD~50" >/dev/null 2>&1; then
      git bundle create "${BUNDLE}" "HEAD~50..HEAD" HEAD
    else
      git bundle create "${BUNDLE}" HEAD
    fi
  else
    echo "[sync] bundling ${REMOTE_BASE:0:12}..HEAD (commits=${ahead_n})"
    git bundle create "${BUNDLE}" "${REMOTE_BASE}..HEAD"
  fi
fi

ls -lh "${BUNDLE}"
git bundle verify "${BUNDLE}" | head -12

APPLY=/tmp/ascendc-sync-apply.sh
cat >"${APPLY}" <<'REMOTE'
#!/usr/bin/env bash
set -euo pipefail
cd /mnt/workspace/ascendc
touch /mnt/workspace/.agent_heartbeat
BUNDLE=/mnt/workspace/sync/ascendc-sync.bundle
git fetch "${BUNDLE}" "+HEAD:refs/bundle/sync" || git fetch "${BUNDLE}" "+refs/heads/*:refs/bundle/*"
TIP_REF=refs/bundle/sync
if ! git rev-parse --verify "${TIP_REF}" >/dev/null 2>&1; then
  TIP_REF=$(git bundle list-heads "${BUNDLE}" | awk '{print $2; exit}')
  git fetch "${BUNDLE}" "+${TIP_REF}:refs/bundle/sync"
  TIP_REF=refs/bundle/sync
fi
# 远端常有脏改/未跟踪挡 checkout（无 GitHub，只能强制对齐 tip）
git reset --hard HEAD >/tmp/sync_reset_pre.log 2>&1 || true
git clean -fd --exclude=thirdparty --exclude=build --exclude='*.o' >/tmp/sync_clean_pre.log 2>&1 || true
git checkout -f -B main "${TIP_REF}"
git reset --hard "${TIP_REF}"
git clean -fd --exclude=thirdparty --exclude=build --exclude='*.o' >/tmp/sync_clean.log 2>&1 || true
# 勿用 Cursor 侧 host 二进制；若此前 rsync 盖坏，此处纠偏
if [[ -x scripts/ensure_host_arch_liboqs_refs.sh ]]; then
  bash scripts/ensure_host_arch_liboqs_refs.sh || echo "[sync] WARN: ensure_host_arch_liboqs_refs failed" >&2
fi
echo "AFTER=$(git rev-parse --short HEAD) $(git log -1 --oneline)"
echo "SYNC_OK=$(git rev-parse --short HEAD)"
REMOTE

scp_opts=()
cannlab_scp_opts scp_opts
scp "${scp_opts[@]}" "${BUNDLE}" "developer@${SSH_HOST}:/mnt/workspace/sync/ascendc-sync.bundle"
scp "${scp_opts[@]}" "${APPLY}" "developer@${SSH_HOST}:/mnt/workspace/sync/ascendc-sync-apply.sh"
cannlab_ssh_try 'bash /mnt/workspace/sync/ascendc-sync-apply.sh'

# Verify tip match (filter ssh noise)
REMOTE_TIP="$(cannlab_ssh_try 'cd /mnt/workspace/ascendc && git rev-parse HEAD' 2>/dev/null | grep -E '^[0-9a-f]{40}$' | tail -1 || true)"
if [[ "${REMOTE_TIP}" != "${TIP}" ]]; then
  echo "[sync] FATAL: tip mismatch local=${TIP} remote=${REMOTE_TIP:-empty}" >&2
  exit 1
fi
echo "[sync] SYNC_OK=${TIP_SHORT} host=${SSH_HOST}"
