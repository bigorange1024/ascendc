#!/usr/bin/env bash
# C-DSA44-PACK-SIG Host — σ=2420 · γ₁=2¹⁷ · γ₂=/88
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"
g++ -std=c++17 -O2 -Wall -Wextra -I"$REPO/library/shared" \
  -o test_pack_sig_host_44 test_pack_sig_host_44.cpp
./test_pack_sig_host_44
echo "probe-f204-aiv-ntt-pack-sig-44: ALL PASS"
