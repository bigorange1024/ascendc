#!/usr/bin/env bash
# dsa_cube_npu_matrix_dryrun.sh — 打印 ≥2026-10-08 cube vs aiv 真机矩阵清单（不 SSH、不上板）
#
# 用法：
#   bash scripts/cannlab/dsa_cube_npu_matrix_dryrun.sh
#   bash scripts/cannlab/dsa_cube_npu_matrix_dryrun.sh --check-paths
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CHECK_PATHS=0
[[ "${1:-}" == "--check-paths" ]] && CHECK_PATHS=1

note="${REPO_ROOT}/docs/notes/F204-ML-DSA-cube-NPU真机矩阵计划-2026-10-08.md"

echo "=== ML-DSA cube NPU matrix dry-run ==="
echo "note: ${note}"
echo "stamp: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
echo "NO_NPU_NO_SSH — 仅清单"
echo

print_row() {
  local op="$1" ps="$2" route="$3" probe="$4" vec="$5"
  local path="${REPO_ROOT}/ascendc-tests/${probe}"
  local st="missing"
  if [[ -d "${path}" ]]; then
    st="ok"
    if [[ "${CHECK_PATHS}" == "1" && ! -f "${path}/run.sh" ]]; then
      st="no-run.sh"
    fi
  fi
  printf '%-8s %-4s %-5s %-42s %-28s %s\n' "${op}" "${ps}" "${route}" "${probe}" "${vec}" "${st}"
}

printf '%-8s %-4s %-5s %-42s %-28s %s\n' "OP" "PS" "ROUTE" "PROBE" "VECTOR" "DIR"
printf '%s\n' "--------------------------------------------------------------------------------------------------------------"

# KeyGen
print_row KeyGen 44 cube probe-f204-cube-keygen-device-44 "keyGen first-tc"
print_row KeyGen 44 aiv  probe-f204-aiv-ntt-keygen-device-44 "keyGen first-tc"
print_row KeyGen 65 cube probe-f204-cube-keygen-device-65 "keyGen first-tc"
print_row KeyGen 65 aiv  probe-f204-aiv-ntt-keygen-device-65 "keyGen first-tc"
print_row KeyGen 87 cube probe-f204-cube-keygen-device-87 "keyGen first-tc"
print_row KeyGen 87 aiv  probe-f204-aiv-ntt-keygen-device "keyGen first-tc (default=87)"

# Sign
print_row Sign 44 cube probe-f204-cube-sign-device-44 "sigGen tg8/tc106"
print_row Sign 44 aiv  probe-f204-aiv-ntt-sign-device-44 "sigGen tg8/tc106"
print_row Sign 65 cube probe-f204-cube-sign-device-65 "sigGen tg10/tc136"
print_row Sign 65 aiv  probe-f204-aiv-ntt-sign-device-65 "sigGen tg10/tc136"
print_row Sign 87 cube probe-f204-cube-sign-device-87 "sigGen tg12/tc166"
print_row Sign 87 aiv  probe-f204-aiv-ntt-sign-device "sigGen tg12 (default=87)"

# Verify accept+reject
print_row Verify 44 cube probe-f204-cube-verify-device-44 "sigVer tg8/tc108+106"
print_row Verify 44 aiv  probe-f204-aiv-ntt-verify-device-44 "sigVer tg8/tc108+106"
print_row Verify 65 cube probe-f204-cube-verify-device-65 "sigVer tg10/tc139+136"
print_row Verify 65 aiv  probe-f204-aiv-ntt-verify-device-65 "sigVer tg10/tc139+136"
print_row Verify 87 cube probe-f204-cube-verify-device-87 "sigVer tg12/tc169+166"
print_row Verify 87 aiv  probe-f204-aiv-ntt-verify-device "sigVer tg12 (default=87)"

echo
echo "=== cube run.sh NPU gate (expect SUPPORTS_NPU=0 until unlocked) ==="
for p in \
  probe-f204-cube-keygen-device-44 \
  probe-f204-cube-sign-device-44 \
  probe-f204-cube-verify-device-44
do
  f="${REPO_ROOT}/ascendc-tests/${p}/run.sh"
  if [[ -f "${f}" ]]; then
    supports="$(rg -n "ASCENDC_CASE_SUPPORTS_NPU=" "${f}" | head -1 || true)"
    ban="$(rg -n '暂禁 -r npu|ERROR.*npu' "${f}" | head -1 || true)"
    echo "${p}: ${supports} | ${ban}"
  else
    echo "${p}: MISSING run.sh"
  fi
done

echo
echo "=== DONE dry-run · see ${note} ==="
echo "NO_KEEPALIVE"
