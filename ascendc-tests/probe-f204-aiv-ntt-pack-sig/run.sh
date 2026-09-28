#!/usr/bin/env bash
# C-DSA-PACK-SIG Host（route=aiv-ntt）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
VENDOR="$REPO/ascendc-tests/probe-f204-aiv-ntt-keygen-host/vendor"
cd "$ROOT"

echo "== compile vendor_sig_pack.c (C) =="
gcc -std=c11 -O2 -Wall -Wextra -c -I"$VENDOR" -o "$ROOT/vendor_sig_pack.o" "$ROOT/vendor_sig_pack.c"

echo "== compile+link test_pack_sig_host =="
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" \
  -I"$VENDOR" \
  -o "$ROOT/test_pack_sig_host" \
  "$ROOT/test_pack_sig_host.cpp" \
  "$ROOT/vendor_sig_pack.o"

echo "== run =="
"$ROOT/test_pack_sig_host"
echo "probe-f204-aiv-ntt-pack-sig: ALL PASS"
