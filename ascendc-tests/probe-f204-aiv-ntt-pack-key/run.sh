#!/usr/bin/env bash
# C-DSA-PACK-KEY Host（route=aiv-ntt）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"

echo "== golden_pack_key.py =="
python3 "$ROOT/golden_pack_key.py"

echo "== compile test_pack_key_host =="
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" \
  -o "$ROOT/test_pack_key_host" \
  "$ROOT/test_pack_key_host.cpp"

echo "== run test_pack_key_host =="
"$ROOT/test_pack_key_host"

echo "probe-f204-aiv-ntt-pack-key: ALL PASS"
