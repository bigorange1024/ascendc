#!/usr/bin/env bash
# CANNLab 短连 SSH 公共库：SOCKS + ServerAlive + 有限短重试
# 被 remote_job.sh / agent_link_keepalive.sh / which_npu.sh / sync_then_run_from_agent.sh source。
#
# 重要：云主机每次启动都是新节点（IP / MagicDNS 会变：cannlab-npu、cannlab-npu-1…）。
# 默认 **自动挑 online 的 cannlab-npu***，不要写死主机名。仅 SSH_HOST_FORCE 可强制。
#
# 连通纪律（2026-09-12 用户钉死，见 docs/engineering/CANNLab接入与远程驱动.md §5.1）：
#   禁止傻等/空等、禁止长退避无限重连还不反馈；cannlab_ssh_try 默认最多 2 次短试，
#   ConnectTimeout 默认 8s；失败打印 VERDICT=DISCONNECTED 后立即返回。
# shellcheck disable=SC2034

SSH_KEY="${SSH_KEY:-$HOME/.ssh/cannlab}"
SSH_PORT="${SSH_PORT:-2222}"
SOCKS="${SOCKS:-127.0.0.1:1055}"
# Cursor 云代理常注入失效的 TS_SOCK（~/.tailscale-agent/...）；实际 daemon 在 /var/run。
# 见 cannlab_resolve_ts_sock：选第一个 `tailscale status` 能通的 socket。
TS_SOCK="${TS_SOCK:-${TS_SOCKET:-/var/run/tailscale/tailscaled.sock}}"
TS_HOSTNAME="${TS_HOSTNAME:-cursor-agent}"
# SSH_HOST 由 cannlab_pick_host 填充；调用前可不设

cannlab_resolve_ts_sock() {
  local c candidates=()
  [ -n "${TS_SOCK:-}" ] && candidates+=("${TS_SOCK}")
  [ -n "${TS_SOCKET:-}" ] && candidates+=("${TS_SOCKET}")
  candidates+=("/var/run/tailscale/tailscaled.sock")
  candidates+=("${HOME}/.tailscale-agent/run/tailscaled.sock")
  for c in "${candidates[@]}"; do
    [ -S "${c}" ] || continue
    if tailscale --socket="${c}" status >/dev/null 2>&1; then
      if [ "${c}" != "${TS_SOCK:-}" ]; then
        echo "[cannlab-ssh] TS_SOCK ${TS_SOCK:-unset} 不可用 → ${c}" >&2
      fi
      TS_SOCK="${c}"
      return 0
    fi
  done
  for c in "${candidates[@]}"; do
    if [ -S "${c}" ]; then
      TS_SOCK="${c}"
      return 0
    fi
  done
  TS_SOCK="${TS_SOCK:-/var/run/tailscale/tailscaled.sock}"
}

# rsync Cursor→CANNLab 时必须排除的本机 host 二进制（Cursor=x86，CANNLab=aarch64）
# 漏排除会覆盖远端正确产物 → Exec format error（已反复踩坑）
cannlab_rsync_exclude_host_bins() {
  # 打印多行 --exclude，供 rsync 参数展开：eval 或 mapfile
  cat <<'EX'
--exclude scripts/liboqs_kem_ref
--exclude scripts/liboqs_kem_ref.o
--exclude scripts/liboqs_pke_ref
--exclude scripts/liboqs_pke_ref_mlkem1024
--exclude scripts/liboqs_pke_ref_mlkem1024.x86_bak
--exclude scripts/liboqs_pke_ref*.x86*
--exclude scripts/liboqs_mldsa_ref
--exclude scripts/liboqs_mldsa_ref.o
EX
}

cannlab_ssh_base() {
  local -n _out="$1"
  : "${SSH_HOST:?SSH_HOST unset — call cannlab_pick_host first}"
  # CANNLAB_DIRECT=1：Tailscale 已通网时直连，跳过本机 SOCKS（1055 常未起）
  if [ "${CANNLAB_DIRECT:-0}" = "1" ]; then
    _out=(ssh
      -o ServerAliveInterval=15
      -o ServerAliveCountMax=4
      -o ConnectTimeout="${CANNLAB_SSH_CONNECT_TIMEOUT:-8}"
      -o StrictHostKeyChecking=accept-new
      -i "${SSH_KEY}"
      -p "${SSH_PORT}"
      "developer@${SSH_HOST}"
    )
  else
    _out=(ssh
      -o ServerAliveInterval=15
      -o ServerAliveCountMax=4
      -o ConnectTimeout="${CANNLAB_SSH_CONNECT_TIMEOUT:-8}"
      -o ProxyCommand="nc -X 5 -x ${SOCKS} %h %p"
      -o StrictHostKeyChecking=accept-new
      -i "${SSH_KEY}"
      -p "${SSH_PORT}"
      "developer@${SSH_HOST}"
    )
  fi
}

cannlab_scp_opts() {
  local -n _out="$1"
  if [ "${CANNLAB_DIRECT:-0}" = "1" ]; then
    _out=(-o StrictHostKeyChecking=accept-new
      -o ConnectTimeout="${CANNLAB_SSH_CONNECT_TIMEOUT:-8}"
      -i "${SSH_KEY}"
      -P "${SSH_PORT}"
    )
  else
    _out=(-o ProxyCommand="nc -X 5 -x ${SOCKS} %h %p"
      -o StrictHostKeyChecking=accept-new
      -o ConnectTimeout="${CANNLAB_SSH_CONNECT_TIMEOUT:-8}"
      -i "${SSH_KEY}"
      -P "${SSH_PORT}"
    )
  fi
}

cannlab_ensure_tailscale() {
  if ! command -v tailscale >/dev/null 2>&1; then
    return 0
  fi
  cannlab_resolve_ts_sock
  if ! tailscale --socket="${TS_SOCK}" status >/dev/null 2>&1; then
    if [ -n "${TAILSCALE_AUTHKEY:-}" ]; then
      echo "[cannlab-ssh] tailscale status fail → up --reset" >&2
      sudo tailscale --socket="${TS_SOCK}" up --reset \
        --authkey="${TAILSCALE_AUTHKEY}" --hostname="${TS_HOSTNAME}" >/dev/null 2>&1 || true
      sleep 2
      cannlab_resolve_ts_sock
    fi
    return 0
  fi
  if tailscale --socket="${TS_SOCK}" status 2>/dev/null | grep -E "^\S+\s+${TS_HOSTNAME}\b" | grep -q offline; then
    if [ -n "${TAILSCALE_AUTHKEY:-}" ]; then
      echo "[cannlab-ssh] self offline → up --reset" >&2
      sudo tailscale --socket="${TS_SOCK}" up --reset \
        --authkey="${TAILSCALE_AUTHKEY}" --hostname="${TS_HOSTNAME}" >/dev/null 2>&1 || true
      sleep 2
      cannlab_resolve_ts_sock
    fi
  fi
}

# 在 status 里找 online 的 cannlab-npu*（优先精确 cannlab-npu，再 -N）
cannlab_pick_host() {
  if [ -n "${SSH_HOST_FORCE:-}" ]; then
    SSH_HOST="${SSH_HOST_FORCE}"
    echo "[cannlab-ssh] SSH_HOST_FORCE=${SSH_HOST}" >&2
    return 0
  fi

  cannlab_ensure_tailscale
  local st line host ip best="" best_ip=""
  st="$(tailscale --socket="${TS_SOCK}" status 2>/dev/null || true)"

  # 第一遍：精确名 cannlab-npu 且 online
  while IFS= read -r line; do
    echo "${line}" | grep -qi offline && continue
    host="$(echo "${line}" | awk '{print $2}')"
    ip="$(echo "${line}" | awk '{print $1}')"
    if [ "${host}" = "cannlab-npu" ]; then
      SSH_HOST="${host}"
      echo "[cannlab-ssh] pick ${SSH_HOST} (${ip})" >&2
      return 0
    fi
  done <<< "${st}"

  # 第二遍：任意 cannlab-npu-* online（取第一个；多台时请 SSH_HOST_FORCE）
  while IFS= read -r line; do
    echo "${line}" | grep -qi offline && continue
    host="$(echo "${line}" | awk '{print $2}')"
    ip="$(echo "${line}" | awk '{print $1}')"
    case "${host}" in
      cannlab-npu-*)
        SSH_HOST="${host}"
        echo "[cannlab-ssh] pick ${SSH_HOST} (${ip})  # 精确名被旧 offline 节点占着" >&2
        return 0
        ;;
    esac
  done <<< "${st}"

  SSH_HOST="cannlab-npu"
  echo "[cannlab-ssh] WARN: no online cannlab-npu*; fallback ${SSH_HOST}（请确认已 bootstrap）" >&2
  return 1
}

# 连通探测：最多短试 2 次；失败立即返回并打印 VERDICT（2026-09-12：禁傻等/无限重连不反馈）
# 覆盖：CANNLAB_SSH_MAX_ATTEMPTS（默认 2）、CANNLAB_SSH_RETRY_SLEEP（默认 2）
cannlab_ssh_try() {
  local n=1
  local max="${CANNLAB_SSH_MAX_ATTEMPTS:-2}"
  local delay="${CANNLAB_SSH_RETRY_SLEEP:-2}"
  local sshc=()
  # 每次尝试前重 pick（节点可能刚上线或换名）
  cannlab_pick_host || true
  cannlab_ssh_base sshc
  while [ "$n" -le "${max}" ]; do
    cannlab_ensure_tailscale
    cannlab_pick_host || true
    cannlab_ssh_base sshc
    if "${sshc[@]}" "$@"; then
      return 0
    fi
    echo "[cannlab-ssh] fail attempt ${n}/${max} host=${SSH_HOST:-?}" >&2
    if [ "$n" -lt "${max}" ]; then
      sleep "${delay}"
    fi
    n=$((n + 1))
  done
  echo "[cannlab-ssh] VERDICT=DISCONNECTED host=${SSH_HOST:-?} — 禁止继续空等重连；请向用户反馈并等重 bootstrap" >&2
  return 1
}
