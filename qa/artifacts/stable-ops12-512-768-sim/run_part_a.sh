#!/usr/bin/env bash
# Stable Ops12 512/768 Part A: cpu + SIM_DIRECT sim for all 24 operators.
set -euo pipefail
cd /workspace
OUT="${OUT:-qa/artifacts/stable-ops12-512-768-sim}"
mkdir -p "$OUT"
TSV="$OUT/results.tsv"
LIVE="$OUT/live.txt"
echo -e "param\troute\top\tcpu\tsim\ttick\tnote" > "$TSV"
: > "$LIVE"

run_one() {
  local param=$1 route=$2 op=$3 k=$4
  local dir="examples/stable/ml-kem/ml-kem-${param}/${route}-ntt/stable-fips203-mlkem-${op}-${route}-ntt-k${k}"
  local tag="${param}-${route}-${op}"
  echo "[START] $tag $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
  if [[ ! -d "$dir" ]]; then
    echo -e "${param}\t${route}\t${op}\tMISS\tMISS\t\tno dir" >> "$TSV"
    echo "[MISS] $tag" | tee -a "$LIVE"
    return 0
  fi
  set +e
  (cd "$dir" && bash run.sh -r cpu -v Ascend910B4) >"$OUT/${tag}-cpu.log" 2>&1
  local crc=$?
  set -e
  local cpu=FAIL
  if [[ $crc -eq 0 ]] && grep -qE '\[SUCCESS\].*\(cpu\)' "$OUT/${tag}-cpu.log"; then
    cpu=PASS
  fi
  local sim=SKIP tick=
  if [[ "$cpu" == PASS ]]; then
    set +e
    (cd "$dir" && SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4) >"$OUT/${tag}-sim.log" 2>&1
    local src=$?
    set -e
    sim=FAIL
    if [[ $src -eq 0 ]] && grep -qE '\[SUCCESS\].*\(sim\)' "$OUT/${tag}-sim.log"; then
      sim=PASS
    fi
    tick=$(grep -oE 'Total tick: [0-9]+' "$OUT/${tag}-sim.log" | tail -1 | awk '{print $3}' || true)
  fi
  echo -e "${param}\t${route}\t${op}\t${cpu}\t${sim}\t${tick}\t" >> "$TSV"
  echo "[DONE] $tag cpu=$cpu sim=$sim tick=${tick:--} $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
}

for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
  run_one 768 aiv "$op" 3
done
for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
  run_one 768 cube "$op" 3
done
for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
  run_one 512 aiv "$op" 2
done
for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
  run_one 512 cube "$op" 2
done

echo "DONE_PART_A $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
python3 - <<'PY'
from pathlib import Path
rows=Path("qa/artifacts/stable-ops12-512-768-sim/results.tsv").read_text().strip().splitlines()[1:]
ok=sum(1 for r in rows if r.split("\t")[3]=="PASS" and r.split("\t")[4]=="PASS")
fail=len(rows)-ok
print(f"SUMMARY part_a_pass_both={ok} fail_or_partial={fail} total={len(rows)}")
PY
