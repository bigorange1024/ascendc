#!/usr/bin/env bash
# C-DSA87-SIGN-INTERNAL Host（route=aiv-ntt）：ACVP Sign_internal only（无 Alg.2）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host/vendor"
TINY="$REPO/thirdparty/tiny_sha3"
cd "$ROOT"

if [[ ! -f "$TINY/sha3.c" ]]; then
  echo "NEED: thirdparty/tiny_sha3" >&2
  exit 2
fi

echo "== export ACVP Sign_internal vectors =="
python3 "$ROOT/export_acvp_sign.py" "$ROOT/vectors_sign_internal.txt"

SRCS=(
  "$ROOT/vendor_signature_internal.c"
  "$VENDOR/ntt.c"
  "$VENDOR/packing.c"
  "$VENDOR/poly.c"
  "$VENDOR/polyvec.c"
  "$VENDOR/reduce.c"
  "$VENDOR/rounding.c"
  "$VENDOR/symmetric-shake.c"
  "$VENDOR/fips202_shim.c"
  "$TINY/sha3.c"
)

echo "== compile =="
mkdir -p "$ROOT/build_objs"
OBJS=()
for s in "${SRCS[@]}"; do
  base="$(basename "$s" .c)"
  obj="$ROOT/build_objs/${base}.o"
  gcc -std=c11 -O2 -Wall -Wextra -I"$ROOT" -I"$VENDOR" -I"$TINY" -c "$s" -o "$obj"
  OBJS+=("$obj")
done

g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" -I"$VENDOR" -I"$TINY" \
  -o "$ROOT/test_sign_host" \
  "$ROOT/test_sign_host.cpp" \
  "${OBJS[@]}"

echo "== run =="
"$ROOT/test_sign_host" "$ROOT/vectors_sign_internal.txt"
echo "probe-f204-aiv-ntt-sign-host: ALL PASS"
