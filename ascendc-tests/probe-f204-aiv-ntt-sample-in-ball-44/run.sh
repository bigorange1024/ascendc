#!/usr/bin/env bash
# C-DSA44-SAMPLE-IN-BALL Host — τ=39 · ĉ=32
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"
python3 golden_sample_in_ball_44.py
python3 - <<'PY'
from golden_sample_in_ball_44 import CTILDE, sample_in_ball
with open('vectors_sib_44.txt','w') as f:
  for t in range(20):
    seed=bytes((t*17+j)&0xFF for j in range(CTILDE))
    c=sample_in_ball(seed)
    f.write('SEED '+seed.hex()+'\n')
    f.write(' '+' '.join(map(str,c))+'\n')
print('wrote vectors_sib_44.txt')
PY
TINY="$REPO/thirdparty/tiny_sha3"
mkdir -p "$ROOT/build_objs"
gcc -std=c11 -O2 -Wall -Wextra -c -I"$TINY" -o "$ROOT/build_objs/sha3.o" "$TINY/sha3.c"
g++ -std=c++17 -O2 -Wall -Wextra -I"$REPO/library/shared" -I"$TINY" \
  -o test_sample_in_ball_host_44 test_sample_in_ball_host_44.cpp "$ROOT/build_objs/sha3.o"
./test_sample_in_ball_host_44 vectors_sib_44.txt
echo "probe-f204-aiv-ntt-sample-in-ball-44: ALL PASS"
