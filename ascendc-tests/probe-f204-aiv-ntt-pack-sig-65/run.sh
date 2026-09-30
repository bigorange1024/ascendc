#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"; REPO="$(cd "$ROOT/../.." && pwd)"; cd "$ROOT"
g++ -std=c++17 -O2 -Wall -Wextra -I"$REPO/library/shared" -o test_pack_sig_host_65 test_pack_sig_host_65.cpp
./test_pack_sig_host_65
echo "probe-f204-aiv-ntt-pack-sig-65: ALL PASS"
