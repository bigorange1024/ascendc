#!/usr/bin/env bash
# C-DSA44-ROUNDING Host（route=aiv-ntt）— γ₂=(q−1)/88；禁改 87 rounding 探针
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host-44/vendor"
cd "$ROOT"

echo "== golden_rounding_44.py =="
python3 "$ROOT/golden_rounding_44.py"

echo "== compile test_rounding_host_44 (+ vendor rounding.c MODE=2) =="
gcc -std=c11 -O2 -Wall -Wextra -c \
  -I"$VENDOR" \
  -o "$ROOT/rounding_vendor_44.o" \
  "$VENDOR/rounding.c"
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" \
  -I"$VENDOR" \
  -o "$ROOT/test_rounding_host_44" \
  "$ROOT/test_rounding_host_44.cpp" \
  "$ROOT/rounding_vendor_44.o"

echo "== run test_rounding_host_44 =="
"$ROOT/test_rounding_host_44"

echo "probe-f204-aiv-ntt-rounding-44: ALL PASS"
