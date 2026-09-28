#!/usr/bin/env bash
# C-DSA-ROUNDING Host（route=aiv-ntt）— whitelist: library/shared + this probe
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host/vendor"
cd "$ROOT"

echo "== golden_rounding.py =="
python3 "$ROOT/golden_rounding.py"

echo "== compile test_rounding_host (+ vendor rounding.c as C) =="
gcc -std=c11 -O2 -Wall -Wextra -c \
  -I"$VENDOR" \
  -o "$ROOT/rounding_vendor.o" \
  "$VENDOR/rounding.c"
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" \
  -I"$VENDOR" \
  -o "$ROOT/test_rounding_host" \
  "$ROOT/test_rounding_host.cpp" \
  "$ROOT/rounding_vendor.o"

echo "== run test_rounding_host =="
"$ROOT/test_rounding_host"

echo "probe-f204-aiv-ntt-rounding: ALL PASS"
