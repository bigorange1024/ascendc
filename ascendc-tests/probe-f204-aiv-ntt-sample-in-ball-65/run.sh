#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"; REPO="$(cd "$ROOT/../.." && pwd)"; cd "$ROOT"
python3 golden_sample_in_ball_65.py
python3 - <<'PY'
from golden_sample_in_ball_65 import CTILDE, sample_in_ball, N
with open('vectors_sib_65.txt','w') as f:
  for t in range(20):
    seed=bytes((t*17+j)&0xFF for j in range(CTILDE))
    c=sample_in_ball(seed)
    f.write('SEED '+seed.hex()+'\n')
    f.write(' '+' '.join(map(str,c))+'\n')
print('wrote vectors_sib_65.txt')
PY
TINY="$REPO/thirdparty/tiny_sha3"
g++ -std=c++17 -O2 -Wall -Wextra -I"$REPO/library/shared" -I"$TINY" \
  -o test_sample_in_ball_host_65 test_sample_in_ball_host_65.cpp "$TINY/sha3.c"
./test_sample_in_ball_host_65 vectors_sib_65.txt
echo "probe-f204-aiv-ntt-sample-in-ball-65: ALL PASS"
