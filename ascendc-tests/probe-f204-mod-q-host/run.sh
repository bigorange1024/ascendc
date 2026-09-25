#!/usr/bin/env bash
# C-DSA-MOD-Q host 探针：无 CANN / 无 examples。
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"

echo "== golden_mod_q.py =="
python3 "$ROOT/golden_mod_q.py"

echo "== compile test_mod_q_host =="
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" \
  -o "$ROOT/test_mod_q_host" \
  "$ROOT/test_mod_q_host.cpp"

echo "== run test_mod_q_host =="
"$ROOT/test_mod_q_host"

echo "probe-f204-mod-q-host: ALL PASS"
