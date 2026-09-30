#!/usr/bin/env bash
# C-DSA44-VERIFY-INTERNAL Host（route=aiv-ntt）：ACVP Verify_internal only（无 Alg.3）
# 参数：ML-DSA-44 · (4,4) · γ₁=2¹⁷ · γ₂=/88 · pk=1312 · σ=2420 · ĉ=32
# vendor twin：keygen-host-44/vendor（MODE=2）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host-44/vendor"
TINY="$REPO/thirdparty/tiny_sha3"
cd "$ROOT"

if [[ ! -f "$TINY/sha3.c" ]]; then
  echo "NEED: thirdparty/tiny_sha3" >&2
  exit 2
fi
if [[ ! -d "$VENDOR" ]]; then
  echo "NEED: keygen-host-44/vendor" >&2
  exit 2
fi

echo "== export ACVP Verify_internal vectors (ML-DSA-44 · tg8) =="
python3 "$ROOT/export_acvp_verify.py" "$ROOT/vectors_verify_internal_44.txt"

SRCS=(
  "$ROOT/vendor_verify_internal.c"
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
rm -rf "$ROOT/build_objs"
mkdir -p "$ROOT/build_objs"
OBJS=()
for s in "${SRCS[@]}"; do
  base="$(basename "$s" .c)"
  obj="$ROOT/build_objs/${base}.o"
  gcc -std=c11 -O2 -Wall -Wextra -I"$ROOT" -I"$VENDOR" -I"$TINY" -c "$s" -o "$obj"
  OBJS+=("$obj")
done

g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" -I"$ROOT" -I"$VENDOR" -I"$TINY" \
  -o "$ROOT/test_verify_host_44" \
  "$ROOT/test_verify_host_44.cpp" \
  "${OBJS[@]}"

echo "== run =="
"$ROOT/test_verify_host_44" "$ROOT/vectors_verify_internal_44.txt"
echo "probe-f204-aiv-ntt-verify-host-44: ALL PASS"
