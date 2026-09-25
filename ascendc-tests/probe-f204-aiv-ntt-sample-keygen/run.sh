#!/usr/bin/env bash
# C-DSA-SAMPLE-KEYGEN Host 探针（route=aiv-ntt · ML-DSA-87 ExpandS）。
# 无 CANN / 无 AscendC kernel / 无 examples。
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$ROOT/../.." && pwd)"
cd "$ROOT"

echo "== golden_sample_keygen.py =="
python3 "$ROOT/golden_sample_keygen.py"

echo "== export vectors (Python hashlib SHAKE256) =="
python3 - <<'PY'
from golden_sample_keygen import CRHBYTES, K, L, N, expand_s1, expand_s2, poly_uniform_eta2

rhoprime = bytes((i * 17 + 3) & 0xFF for i in range(CRHBYTES))
with open("vectors_expand_s.txt", "w", encoding="utf-8") as f:
    f.write("SEED " + rhoprime.hex() + "\n")
    for nonce in range(L + K):
        coeffs = poly_uniform_eta2(rhoprime, nonce)
        assert len(coeffs) == N
        f.write(str(nonce) + " " + " ".join(str(c) for c in coeffs) + "\n")
print("wrote vectors_expand_s.txt")
PY

TINY_SHA3="$REPO/thirdparty/tiny_sha3"
if [[ ! -f "$TINY_SHA3/sha3.c" ]]; then
  echo "NEED: thirdparty/tiny_sha3 (bash scripts/clone-thirdparty.sh)" >&2
  exit 2
fi

echo "== compile test_sample_keygen_host =="
g++ -std=c++17 -O2 -Wall -Wextra \
  -I"$REPO/library/shared" \
  -I"$TINY_SHA3" \
  -o "$ROOT/test_sample_keygen_host" \
  "$ROOT/test_sample_keygen_host.cpp" \
  "$TINY_SHA3/sha3.c"

echo "== run test_sample_keygen_host =="
"$ROOT/test_sample_keygen_host" "$ROOT/vectors_expand_s.txt"

echo "probe-f204-aiv-ntt-sample-keygen: ALL PASS (aiv-ntt route · Host ExpandS)"
