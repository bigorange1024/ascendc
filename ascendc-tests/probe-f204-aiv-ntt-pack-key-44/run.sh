#!/usr/bin/env bash
# C-DSA44-PACK-KEY Host（route=aiv-ntt · ML-DSA-44 · pk=1312 sk=2560）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"

echo "== golden_pack_key_44.py =="
python3 "$ROOT/golden_pack_key_44.py"

echo "== compile test_pack_key_host_44 =="
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" \
  -o "$ROOT/test_pack_key_host_44" \
  "$ROOT/test_pack_key_host_44.cpp"

echo "== run test_pack_key_host_44 =="
"$ROOT/test_pack_key_host_44"

echo "probe-f204-aiv-ntt-pack-key-44: ALL PASS"
