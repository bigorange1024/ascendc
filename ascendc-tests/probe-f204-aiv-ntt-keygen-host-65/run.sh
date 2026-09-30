#!/usr/bin/env bash
# C-DSA65-KEYGEN Host（route=aiv-ntt）：ACVP ML-DSA-65 KeyGen + PACK-65 交叉
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"

VENDOR="$ROOT/vendor"
TINY="$REPO/thirdparty/tiny_sha3"
ACVP="$REPO/thirdparty/liboqs/tests/ACVP_Vectors/ML-DSA-keyGen-FIPS204/internalProjection.json"

if [[ ! -f "$TINY/sha3.c" ]]; then
  echo "NEED: thirdparty/tiny_sha3" >&2
  exit 2
fi
if [[ ! -f "$ACVP" ]]; then
  echo "NEED: ACVP ML-DSA-keyGen vectors under thirdparty/liboqs" >&2
  exit 2
fi

SRCS=(
  "$VENDOR/ntt.c"
  "$VENDOR/packing.c"
  "$VENDOR/poly.c"
  "$VENDOR/polyvec.c"
  "$VENDOR/reduce.c"
  "$VENDOR/rounding.c"
  "$VENDOR/symmetric-shake.c"
  "$VENDOR/fips202_shim.c"
  "$VENDOR/keypair_from_seed.c"
  "$TINY/sha3.c"
)

echo "== compile test_keygen_host_65 (ML-DSA-65 Host twin) =="
OBJS=()
mkdir -p "$ROOT/build_objs"
for s in "${SRCS[@]}"; do
  base="$(basename "$s" .c)"
  obj="$ROOT/build_objs/${base}.o"
  gcc -std=c11 -O2 -Wall -Wextra -I"$VENDOR" -I"$TINY" -c "$s" -o "$obj"
  OBJS+=("$obj")
done
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$VENDOR" -I"$TINY" -I"$REPO/library/shared" \
  -o "$ROOT/test_keygen_host_65" \
  "$ROOT/test_keygen_host_65.cpp" \
  "${OBJS[@]}"

echo "== run ACVP ML-DSA-65 KeyGen =="
"$ROOT/test_keygen_host_65" "$ACVP"

echo "probe-f204-aiv-ntt-keygen-host-65: ALL PASS"
