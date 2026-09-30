#!/usr/bin/env bash
# C-DSA44-EXPAND-A Host — (k,ℓ)=(4,4)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host-44/vendor"
TINY="$REPO/thirdparty/tiny_sha3"
cd "$ROOT"
rm -rf build_objs
mkdir -p build_objs
for s in "$VENDOR/poly.c" "$VENDOR/ntt.c" "$VENDOR/reduce.c" "$VENDOR/rounding.c" \
         "$VENDOR/symmetric-shake.c" "$VENDOR/fips202_shim.c" "$TINY/sha3.c"; do
  base="$(basename "$s" .c)"
  gcc -std=c11 -O2 -Wall -Wextra -c -I"$VENDOR" -I"$TINY" -o "build_objs/${base}.o" "$s"
done
g++ -std=c++17 -O2 -Wall -Wextra -I"$REPO/library/shared" -I"$VENDOR" -I"$TINY" \
  -o test_expand_a_host_44 test_expand_a_host_44.cpp build_objs/*.o
./test_expand_a_host_44
echo "probe-f204-aiv-ntt-expand-a-44: ALL PASS"
