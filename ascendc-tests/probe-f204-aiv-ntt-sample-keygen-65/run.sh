#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"; REPO="$(cd "$ROOT/../.." && pwd)"; cd "$ROOT"
python3 "$ROOT/golden_sample_keygen_65.py"
python3 - <<'PY'
from golden_sample_keygen_65 import CRHBYTES,K,L,N,poly_uniform_eta4
rhoprime=bytes((i*17+3)&0xFF for i in range(CRHBYTES))
with open('vectors_expand_s_65.txt','w') as f:
    f.write('SEED '+rhoprime.hex()+'\n')
    for nonce in range(L+K):
        c=poly_uniform_eta4(rhoprime,nonce); assert len(c)==N
        f.write(str(nonce)+' '+' '.join(map(str,c))+'\n')
print('wrote vectors_expand_s_65.txt nonces 0..%d'%(L+K-1))
PY
TINY="$REPO/thirdparty/tiny_sha3"
g++ -std=c++17 -O2 -Wall -Wextra -I"$REPO/library/shared" -I"$TINY" \
  -o test_sample_keygen_host_65 test_sample_keygen_host_65.cpp "$TINY/sha3.c"
./test_sample_keygen_host_65 vectors_expand_s_65.txt
echo "probe-f204-aiv-ntt-sample-keygen-65: ALL PASS"
