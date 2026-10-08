#!/usr/bin/env bash
# HiDevLab SSH 公共库 —— 复用 agent_connect（SOCKS 或 tailscale nc）。
# 与 scripts/cannlab/ 分开；hostname 默认 hidevlab-npu；远端根 /workspace/ascendc。
#
#   source scripts/hidevlab/lib_ssh.sh
#   hidevlab_ensure_connect
#   hidevlab_ssh 'hostname'
#
# shellcheck disable=SC2034
set +u

_HIDEVLAB_LIB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
HIDEVLAB_REMOTE_ROOT="${HIDEVLAB_REMOTE_ROOT:-/workspace/ascendc}"
TS_SOCK="${TS_SOCK:-/var/run/tailscale/tailscaled.sock}"

hidevlab_rsync_exclude_host_bins() {
  cat <<'EX'
--exclude=scripts/liboqs_kem_ref
--exclude=scripts/liboqs_kem_ref.o
--exclude=scripts/liboqs_pke_ref
--exclude=scripts/liboqs_pke_ref_mlkem1024
--exclude=scripts/liboqs_pke_ref_mlkem1024.x86_bak
--exclude=scripts/liboqs_pke_ref*.x86*
--exclude=scripts/liboqs_mldsa_ref
--exclude=scripts/liboqs_mldsa_ref.o
--exclude=slhdsa_shake_cpu
--exclude=slhdsa_shake_npu
--exclude=slhdsa_shake128_keygen_cpu
--exclude=slhdsa_shake128_keygen_npu
EX
}

hidevlab_rsync_exclude_artifacts() {
  cat <<'EX'
--exclude=.git/
--exclude=thirdparty/
--exclude=.cursor-artifacts/
--exclude=.cursor/
--exclude=packages/
--exclude=samples/
--exclude=samples-operator/
--exclude=backup/
--exclude=**/build/
--exclude=**/build_*/
--exclude=**/sim_log/
--exclude=**/cceprint/
--exclude=**/npuchk/
--exclude=**/OPPROF_*/
--exclude=**/input/
--exclude=**/output/
--exclude=**/__pycache__/
--exclude=*.o
--exclude=*.so
--exclude=*.bin
EX
}

hidevlab_proxy_cmd() {
  local socks="${HIDEVLAB_SOCKS:-127.0.0.1:1055}"
  local mode="${HIDEVLAB_PROXY_MODE:-}"
  if [ "$mode" = "tailscale-nc" ] || ! (echo >/dev/tcp/${socks%:*}/${socks##*:}) 2>/dev/null; then
    printf 'tailscale --socket=%s nc %%h %%p' "${TS_SOCK}"
  else
    printf 'nc -X 5 -x %s %%h %%p' "$socks"
  fi
}

hidevlab_load_ssh() {
  # shellcheck disable=SC1090
  eval "$(HIDEVLAB_HOST="${HIDEVLAB_HOST:-hidevlab-npu}" bash "${_HIDEVLAB_LIB_DIR}/agent_connect.sh" --export)"
  if [ "${#HIDEVLAB_SSH[@]}" -lt 3 ]; then
    echo "[hidevlab-ssh] FATAL: HIDEVLAB_SSH not set by --export" >&2
    return 3
  fi
}

hidevlab_ensure_connect() {
  local out
  out="$(HIDEVLAB_HOST="${HIDEVLAB_HOST:-hidevlab-npu}" bash "${_HIDEVLAB_LIB_DIR}/agent_connect.sh" --probe 2>/tmp/hidevlab_probe.err)" || {
    echo "[hidevlab-ssh] VERDICT=DISCONNECTED" >&2
    cat /tmp/hidevlab_probe.err >&2 || true
    return 5
  }
  echo "$out" | grep -q CONNECT_OK || {
    echo "[hidevlab-ssh] VERDICT=DISCONNECTED (no CONNECT_OK)" >&2
    echo "$out" >&2
    return 5
  }
  hidevlab_load_ssh
  echo "[hidevlab-ssh] CONNECT_OK host=${HIDEVLAB_HOST} proxy=${HIDEVLAB_PROXY_MODE:-?}"
}

hidevlab_ssh() {
  if [ "${#HIDEVLAB_SSH[@]}" -lt 3 ]; then
    hidevlab_load_ssh
  fi
  "${HIDEVLAB_SSH[@]}" "$@"
}

hidevlab_rsync_rsh() {
  if [ "${#HIDEVLAB_SSH[@]}" -lt 3 ]; then
    hidevlab_load_ssh
  fi
  local key="${HIDEVLAB_KEY_FILE:-$HOME/.ssh/hidevlab}"
  local port="${HIDEVLAB_SSH_PORT:-2222}"
  local proxy
  proxy="$(hidevlab_proxy_cmd)"
  # rsync -e 要的是可执行字符串
  printf 'ssh -o ProxyCommand="%s" -o StrictHostKeyChecking=accept-new -o IdentitiesOnly=yes -i %s -p %s' \
    "$proxy" "$key" "$port"
}
