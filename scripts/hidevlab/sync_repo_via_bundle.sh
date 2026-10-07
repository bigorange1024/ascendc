#!/usr/bin/env bash
# sync_repo_via_bundle.sh — HiDevLab：本机 git bundle → scp → 远端 fetch/checkout
#
# 借鉴 scripts/cannlab/sync_repo_via_bundle.sh，但：
#   - SSH 走 agent_connect（SOCKS / tailscale nc）
#   - 远端根固定 /workspace/ascendc
#   - 无 cannlab 分卡 / developer@ 逻辑
#
# 远端尚无 .git 时：git init 后从 bundle 拉 tip（bundle 含 HEAD 可达对象，体积较大；
# 日常小改动请优先 sync_paths.sh）。
#
# 用法：
#   bash scripts/hidevlab/sync_repo_via_bundle.sh
#   bash scripts/hidevlab/sync_repo_via_bundle.sh --ref HEAD
#
# 成功：远端 git rev-parse HEAD == 本地 tip；SYNC_OK=<sha>
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
# shellcheck source=lib_ssh.sh
source "${SCRIPT_DIR}/lib_ssh.sh"

REF=HEAD
if [ "${1:-}" = "--ref" ]; then
  REF="${2:?}"
  shift 2 || true
fi

cd "${REPO_ROOT}"
TIP="$(git rev-parse "${REF}")"
TIP_SHORT="$(git rev-parse --short "${TIP}")"
echo "[sync] local tip=${TIP_SHORT} ($(git log -1 --oneline "${TIP}"))"

hidevlab_ensure_connect
ROOT="${HIDEVLAB_REMOTE_ROOT}"
HOST="${HIDEVLAB_HOST:-hidevlab-npu}"

hidevlab_ssh "mkdir -p '${ROOT}' /workspace/user_data/sync"

REMOTE_BASE="$(
  hidevlab_ssh "cd '${ROOT}' && git rev-parse HEAD 2>/dev/null" | grep -E '^[0-9a-f]{40}$' | tail -1 || true
)"
BUNDLE="/tmp/ascendc-hidevlab-sync-${TIP_SHORT}.bundle"

if [ -z "${REMOTE_BASE}" ]; then
  echo "[sync] remote has no git HEAD — create tip bundle (may be large)"
  git bundle create "${BUNDLE}" HEAD
elif [ "${REMOTE_BASE}" = "${TIP}" ]; then
  echo "[sync] already in sync SYNC_OK=${TIP_SHORT}"
  exit 0
else
  ahead_n="$(git rev-list --count "${REMOTE_BASE}..HEAD" 2>/dev/null || echo 0)"
  if [ "${ahead_n}" = "0" ] || ! git cat-file -t "${REMOTE_BASE}" >/dev/null 2>&1; then
    echo "[sync] remote base unknown/empty ahead — bundle HEAD~30..HEAD or HEAD"
    if git rev-parse --verify HEAD~30 >/dev/null 2>&1; then
      git bundle create "${BUNDLE}" "HEAD~30..HEAD" HEAD
    else
      git bundle create "${BUNDLE}" HEAD
    fi
  else
    echo "[sync] bundling ${REMOTE_BASE:0:12}..HEAD (commits=${ahead_n})"
    git bundle create "${BUNDLE}" "${REMOTE_BASE}..HEAD"
  fi
fi

ls -lh "${BUNDLE}"
git bundle verify "${BUNDLE}" | head -8

APPLY=/tmp/ascendc-hidevlab-sync-apply.sh
cat >"${APPLY}" <<REMOTE
#!/usr/bin/env bash
set -euo pipefail
ROOT='${ROOT}'
BUNDLE=/workspace/user_data/sync/ascendc-sync.bundle
mkdir -p "\${ROOT}" /workspace/user_data/sync
cd "\${ROOT}"
if [ ! -d .git ]; then
  git init
  git checkout -B main 2>/dev/null || true
fi
git fetch "\${BUNDLE}" "+HEAD:refs/bundle/sync" || \
  git fetch "\${BUNDLE}" "+refs/heads/*:refs/bundle/*" || \
  git fetch "\${BUNDLE}"
TIP_REF=refs/bundle/sync
if ! git rev-parse --verify "\${TIP_REF}" >/dev/null 2>&1; then
  TIP_REF=\$(git bundle list-heads "\${BUNDLE}" | awk '{print \$2; exit}')
  git fetch "\${BUNDLE}" "+\${TIP_REF}:refs/bundle/sync"
  TIP_REF=refs/bundle/sync
fi
git reset --hard HEAD >/tmp/hidevlab_sync_reset_pre.log 2>&1 || true
git clean -fd --exclude=thirdparty --exclude=build --exclude='*.o' >/tmp/hidevlab_sync_clean_pre.log 2>&1 || true
git checkout -f -B main "\${TIP_REF}"
git reset --hard "\${TIP_REF}"
git clean -fd --exclude=thirdparty --exclude=build --exclude='*.o' >/tmp/hidevlab_sync_clean.log 2>&1 || true
echo "AFTER=\$(git rev-parse --short HEAD) \$(git log -1 --oneline)"
echo "SYNC_OK=\$(git rev-parse --short HEAD)"
REMOTE

RSH="$(hidevlab_rsync_rsh)"
# scp via rsync single-file (same ProxyCommand)
rsync -az -e "$RSH" "${BUNDLE}" "root@${HOST}:/workspace/user_data/sync/ascendc-sync.bundle"
rsync -az -e "$RSH" "${APPLY}" "root@${HOST}:/workspace/user_data/sync/ascendc-sync-apply.sh"
hidevlab_ssh 'bash /workspace/user_data/sync/ascendc-sync-apply.sh'

REMOTE_TIP="$(hidevlab_ssh "cd '${ROOT}' && git rev-parse HEAD" | grep -E '^[0-9a-f]{40}$' | tail -1 || true)"
if [ "${REMOTE_TIP}" != "${TIP}" ]; then
  echo "[sync] FATAL: tip mismatch local=${TIP} remote=${REMOTE_TIP:-empty}" >&2
  exit 1
fi
echo "SYNC_OK=${TIP_SHORT} host=${HOST} root=${ROOT}"
