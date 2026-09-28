#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host/vendor"
TINY="$REPO/thirdparty/tiny_sha3"
cd "$ROOT"

mkdir -p "$ROOT/build_objs"
for s in "$ROOT/vendor_uniform.c" "$VENDOR/symmetric-shake.c" "$VENDOR/fips202_shim.c" "$TINY/sha3.c"; do
  base="$(basename "$s" .c)"
  gcc -std=c11 -O2 -Wall -Wextra -c -I"$VENDOR" -I"$TINY" -o "$ROOT/build_objs/${base}.o" "$s"
done

g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" -I"$VENDOR" -I"$TINY" \
  -o "$ROOT/test_expand_a_host" \
  "$ROOT/test_expand_a_host.cpp" \
  "$ROOT/build_objs/"*.o

"$ROOT/test_expand_a_host"
echo "probe-f204-aiv-ntt-expand-a: ALL PASS"
