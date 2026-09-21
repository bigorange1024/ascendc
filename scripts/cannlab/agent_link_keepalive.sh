#!/usr/bin/env bash
# agent_link_keepalive.sh — 【默认禁止】本机周期 SSH touch 远端心跳
#
# 2026-09-21 用户钉死：为省 CANNLab 卡时，**Agent 禁止**启动本脚本（含 nohup/tmux）。
# 空闲应让 `agent_watchdog.sh`（IDLE_MIN）自行停机，或人工控制台关机——不要用心跳拖住实例。
#
# 仅人工排障（明确同意「暂时不让看门狗停机」）才可手动跑：
#   nohup bash scripts/cannlab/agent_link_keepalive.sh >/tmp/cannlab_keepalive.log 2>&1 &
#
# 正常长任务：用 remote_job.sh（任务进行中才 touch 心跳；任务结束即停），不要本脚本。
set -uo pipefail

if [[ "${CANNLAB_ALLOW_KEEPALIVE:-0}" != "1" ]]; then
  echo "[keepalive] REFUSED: Agent/default must not run keepalive (saves NPU idle burn)." >&2
  echo "  Override only if human set CANNLAB_ALLOW_KEEPALIVE=1 for deliberate debug." >&2
  echo "  Long jobs: bash scripts/cannlab/remote_job.sh submit|poll|fetch" >&2
  exit 2
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib_ssh.sh
source "${SCRIPT_DIR}/lib_ssh.sh"

INTERVAL="${KEEPALIVE_INTERVAL:-40}"
LOG="${KEEPALIVE_LOG:-/tmp/cannlab_keepalive.log}"

echo "[keepalive] start interval=${INTERVAL}s (CANNLAB_ALLOW_KEEPALIVE=1) $(date -Iseconds)" | tee -a "${LOG}"

fail=0
while true; do
  cannlab_ensure_tailscale
  if ! cannlab_pick_host; then
    fail=$((fail + 1))
    echo "[keepalive] no online host streak=${fail} $(date -Iseconds)" | tee -a "${LOG}"
    sleep "${INTERVAL}"
    continue
  fi
  if ! nc -z -w 3 127.0.0.1 1055 2>/dev/null; then
    echo "[keepalive] SOCKS 1055 down $(date -Iseconds)" | tee -a "${LOG}"
  fi
  if cannlab_ssh_try 'touch /mnt/workspace/.agent_heartbeat && echo OK $(date -Iseconds)'; then
    fail=0
  else
    fail=$((fail + 1))
    echo "[keepalive] ssh fail streak=${fail} last_host=${SSH_HOST:-none} $(date -Iseconds)" | tee -a "${LOG}"
  fi
  sleep "${INTERVAL}"
done
