#!/usr/bin/env bash
# C-DSA44-EXPAND-MASK Host — γ₁=2¹⁷ · ℓ=4 · POLYZ=576
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host-44/vendor"
TINY="$REPO/thirdparty/tiny_sha3"
cd "$ROOT"
mkdir -p "$ROOT/build_objs"
for s in "$VENDOR/poly.c" "$VENDOR/ntt.c" "$VENDOR/reduce.c" "$VENDOR/rounding.c" \
         "$VENDOR/symmetric-shake.c" "$VENDOR/fips202_shim.c" "$TINY/sha3.c"; do
  base="$(basename "$s" .c)"
  gcc -std=c11 -O2 -Wall -Wextra -c -I"$VENDOR" -I"$TINY" -o "$ROOT/build_objs/${base}.o" "$s"
done
g++ -std=c++17 -O2 -Wall -Wextra -I"$REPO/library/shared" -I"$VENDOR" -I"$TINY" \
  -o "$ROOT/test_expand_mask_host_44" "$ROOT/test_expand_mask_host_44.cpp" "$ROOT/build_objs/"*.o
"$ROOT/test_expand_mask_host_44"
echo "probe-f204-aiv-ntt-expand-mask-44: ALL PASS"
