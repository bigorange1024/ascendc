#!/usr/bin/env bash
# C-SLHDSA-SHAKE128{S,F}-HOST：FIPS 205 SLH-DSA-SHAKE-128s/f Host smoke（liboqs）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"

LIBOQS_INC="${LIBOQS_INC:-$REPO/thirdparty/liboqs/build/include}"
LIBOQS_LIB="${LIBOQS_LIB:-$REPO/thirdparty/liboqs/build/lib}"

if [[ ! -f "$LIBOQS_INC/oqs/oqs.h" ]]; then
  echo "NEED: liboqs headers at $LIBOQS_INC (bash scripts/build-liboqs.sh)" >&2
  exit 2
fi
if [[ ! -e "$LIBOQS_LIB/liboqs.so" && ! -e "$LIBOQS_LIB/liboqs.a" ]]; then
  echo "NEED: liboqs library at $LIBOQS_LIB" >&2
  exit 2
fi

mkdir -p "$ROOT/build_objs"
OUT="$ROOT/build_objs/test_slhdsa_shake128_host"

echo "== compile test_slhdsa_shake128_host =="
gcc -std=c11 -O2 -Wall -Wextra -D_POSIX_C_SOURCE=200809L \
  -I"$LIBOQS_INC" \
  "$ROOT/test_slhdsa_shake128_host.c" \
  -L"$LIBOQS_LIB" -loqs -lpthread -ldl -lm \
  -Wl,-rpath,"$LIBOQS_LIB" \
  -o "$OUT"

echo "== run Host smoke =="
set +e
"$OUT" | tee "$ROOT/last_run.log"
RC=${PIPESTATUS[0]}
set -e

if [[ $RC -eq 0 ]]; then
  echo "STATUS: PASS"
else
  echo "STATUS: FAIL rc=$RC" >&2
fi
exit "$RC"
