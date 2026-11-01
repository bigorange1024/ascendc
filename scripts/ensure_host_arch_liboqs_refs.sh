#!/usr/bin/env bash
# ensure_host_arch_liboqs_refs.sh — 本机 ELF 架构必须匹配 uname -m；错架构则删掉并重编。
#
# 根因（反复踩坑）：Cursor Cloud 是 x86_64，CANNLab 是 aarch64。scripts/liboqs_*_ref
# 在 .gitignore 里，但 rsync 整仓同步会把本机编好的错架构二进制盖到真机，导致
# OSError: [Errno 8] Exec format error。部分 from_agent 脚本漏了 --exclude。
#
# 用法：
#   bash scripts/ensure_host_arch_liboqs_refs.sh          # 检查 + 必要时重编
#   bash scripts/ensure_host_arch_liboqs_refs.sh --check  # 只检查，错则非 0
#   ENSURE_LIBOQS=0 bash ...                              # 跳过（排障）
#
# 被：cannlab 驱动 / sync_repo_via_bundle / liboqs_*_fixture.py 调用。
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
CHECK_ONLY=0
if [[ "${1:-}" == "--check" ]]; then
  CHECK_ONLY=1
fi
if [[ "${ENSURE_LIBOQS:-1}" == "0" ]]; then
  echo "[ensure-arch-refs] SKIP ENSURE_LIBOQS=0"
  exit 0
fi

HOST_MACH="$(uname -m)"
case "${HOST_MACH}" in
  x86_64|amd64) WANT_FILE='x86-64|Intel 80386|X86-64' ;;
  aarch64|arm64) WANT_FILE='ARM aarch64|aarch64' ;;
  *)
    echo "[ensure-arch-refs] WARN: unknown uname -m=${HOST_MACH}; skip arch gate" >&2
    exit 0
    ;;
esac

# path|build_script
REFS=(
  "scripts/liboqs_pke_ref_mlkem1024|scripts/build_liboqs_pke_ref_mlkem1024.sh"
  "scripts/liboqs_kem_ref|scripts/build_liboqs_kem_ref.sh"
  "scripts/liboqs_mldsa_ref|scripts/build_liboqs_mldsa_ref.sh"
)

arch_ok() {
  local bin="$1"
  [[ -e "${bin}" ]] || return 1
  # resolve symlink for file(1)/readelf
  local target="${bin}"
  if [[ -L "${bin}" ]]; then
    target="$(readlink -f "${bin}" 2>/dev/null || readlink "${bin}")"
  fi
  [[ -f "${target}" ]] || return 1
  local desc=""
  if command -v file >/dev/null 2>&1; then
    desc="$(file -b "${target}" 2>/dev/null || true)"
  fi
  # HiDevLab 等精简镜像常无 file(1)：退回 readelf Machine
  if [[ -z "${desc}" ]] || ! echo "${desc}" | grep -qiE 'ELF'; then
    local mach
    mach="$(readelf -h "${target}" 2>/dev/null | awk -F: '/Machine:/ {gsub(/^ +/,"",$2); print $2; exit}')"
    case "${HOST_MACH}" in
      aarch64|arm64)
        echo "${mach}" | grep -qiE 'AArch64|ARM' || return 1
        echo "${mach}" | grep -qiE 'X86-64|80386' && return 1
        return 0
        ;;
      x86_64|amd64)
        echo "${mach}" | grep -qiE 'X86-64|80386|Intel' || return 1
        echo "${mach}" | grep -qiE 'AArch64|ARM' && return 1
        return 0
        ;;
    esac
    return 1
  fi
  # must be ELF executable for this host
  echo "${desc}" | grep -qiE 'ELF' || return 1
  echo "${desc}" | grep -qiE "${WANT_FILE}" || return 1
  # refuse obvious foreign arches
  case "${HOST_MACH}" in
    aarch64|arm64)
      echo "${desc}" | grep -qiE 'x86-64|Intel 80386' && return 1
      ;;
    x86_64|amd64)
      echo "${desc}" | grep -qiE 'ARM aarch64|aarch64' && return 1
      ;;
  esac
  return 0
}

need_rebuild=0
for entry in "${REFS[@]}"; do
  IFS='|' read -r rel build <<<"${entry}"
  bin="${REPO_ROOT}/${rel}"
  if arch_ok "${bin}"; then
    okdesc=""
    if command -v file >/dev/null 2>&1; then
      okdesc="$(file -b "$(readlink -f "${bin}" 2>/dev/null || echo "${bin}")" | cut -c1-60)"
    else
      okdesc="$(readelf -h "${bin}" 2>/dev/null | awk -F: '/Machine:/ {gsub(/^ +/,"",$2); print $2; exit}')"
    fi
    echo "[ensure-arch-refs] OK ${rel} (${okdesc})"
  else
    echo "[ensure-arch-refs] BAD/MISSING ${rel} host=${HOST_MACH} → rebuild" >&2
    need_rebuild=1
    if [[ "${CHECK_ONLY}" -eq 1 ]]; then
      continue
    fi
    # drop wrong-arch artifact (and dangling symlink target)
    if [[ -L "${bin}" ]]; then
      tgt="$(readlink -f "${bin}" 2>/dev/null || true)"
      rm -f "${bin}"
      [[ -n "${tgt}" && -f "${tgt}" ]] && rm -f "${tgt}"
    else
      rm -f "${bin}"
    fi
    # also clear legacy symlink name next to pke
    if [[ "${rel}" == *pke_ref_mlkem1024 ]]; then
      rm -f "${REPO_ROOT}/scripts/liboqs_pke_ref"
    fi
    if [[ ! -f "${REPO_ROOT}/${build}" ]]; then
      echo "[ensure-arch-refs] FATAL: missing ${build}" >&2
      exit 2
    fi
    bash "${REPO_ROOT}/${build}"
    if ! arch_ok "${bin}"; then
      echo "[ensure-arch-refs] FATAL: still wrong arch after rebuild: ${rel}" >&2
      if command -v file >/dev/null 2>&1; then file "${bin}" >&2 || true; fi
      readelf -h "${bin}" >&2 || true
      exit 3
    fi
    echo "[ensure-arch-refs] REBUILT ${rel}"
  fi
done

if [[ "${CHECK_ONLY}" -eq 1 && "${need_rebuild}" -eq 1 ]]; then
  echo "[ensure-arch-refs] CHECK_FAIL host=${HOST_MACH}" >&2
  exit 4
fi
echo "[ensure-arch-refs] DONE host=${HOST_MACH}"
