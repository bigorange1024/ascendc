#!/usr/bin/env bash
# C-DSA44-SIGN-INTERNAL Host — ACVP SigGen-44 tg8+tg20 · σ=2420
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host-44/vendor"
TINY="$REPO/thirdparty/tiny_sha3"
cd "$ROOT"
python3 "$ROOT/export_acvp_sign.py" "$ROOT/vectors_sign_internal_44.txt"
SRCS=(
  "$ROOT/vendor_signature_internal.c"
  "$VENDOR/ntt.c" "$VENDOR/packing.c" "$VENDOR/poly.c" "$VENDOR/polyvec.c"
  "$VENDOR/reduce.c" "$VENDOR/rounding.c" "$VENDOR/symmetric-shake.c" "$VENDOR/fips202_shim.c"
  "$TINY/sha3.c"
)
rm -rf "$ROOT/build_objs"
mkdir -p "$ROOT/build_objs"
OBJS=()
for s in "${SRCS[@]}"; do
  base="$(basename "$s" .c)"
  gcc -std=c11 -O2 -Wall -Wextra -I"$ROOT" -I"$VENDOR" -I"$TINY" -c "$s" -o "$ROOT/build_objs/${base}.o"
  OBJS+=("$ROOT/build_objs/${base}.o")
done
g++ -std=c++17 -O2 -Wall -Wextra -I"$REPO/library/shared" -I"$ROOT" -I"$VENDOR" -I"$TINY" \
  -o "$ROOT/test_sign_host_44" "$ROOT/test_sign_host_44.cpp" "${OBJS[@]}"
"$ROOT/test_sign_host_44" "$ROOT/vectors_sign_internal_44.txt"
echo "probe-f204-aiv-ntt-sign-host-44: ALL PASS"
