#!/usr/bin/env bash
# Sequential SIM Part A for incubating Ops12 512/768 (cpu + SIM_DIRECT sim).
set +e
cd /workspace
OUT=qa/artifacts/ops12-derive-512-768/sim
TSV=$OUT/results.tsv
LIVE=$OUT/live.txt
mkdir -p "$OUT"

# Seed known-good rows if starting fresh
if [[ ! -f "$TSV" ]]; then
  echo -e "param\troute\top\tcpu\tsim\ttick\tnote" > "$TSV"
  echo -e "768\taiv\tpke-keygen\tPASS\tPASS\t760496\tpre" >> "$TSV"
  echo -e "768\taiv\tpke-encrypt\tPASS\tPASS\t\tpre" >> "$TSV"
fi
: > "$LIVE"

already_done() {
  local p=$1 r=$2 o=$3
  awk -F'\t' -v p="$p" -v r="$r" -v o="$o" \
    'NR>1 && $1==p && $2==r && $3==o {found=1} END{exit !found}' "$TSV"
}

run_one() {
  local param=$1 route=$2 op=$3 k=$4
  local dir="examples/incubating/ml-kem/ml-kem-${param}/${route}-ntt/exp-fips203-mlkem-${op}-${route}-ntt-k${k}"
  local tag="${param}-${route}-${op}"

  if already_done "$param" "$route" "$op"; then
    echo "[SKIP] $tag already in TSV" | tee -a "$LIVE"
    return 0
  fi

  echo "[START] $tag $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"

  if [[ ! -d "$dir" ]]; then
    echo -e "${param}\t${route}\t${op}\tMISS\tMISS\t\tno dir" >> "$TSV"
    echo "[MISS] $tag no dir" | tee -a "$LIVE"
    return 0
  fi

  (cd "$dir" && bash run.sh -r cpu -v Ascend910B4) >"$OUT/${tag}-cpu.log" 2>&1
  local crc=$?
  local cpu=FAIL
  if grep -qE '\[SUCCESS\].*\(cpu\)' "$OUT/${tag}-cpu.log" && [[ $crc -eq 0 ]]; then
    cpu=PASS
  fi

  local sim=SKIP tick=
  if [[ "$cpu" == PASS ]]; then
    (cd "$dir" && SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4) >"$OUT/${tag}-sim.log" 2>&1
    local src=$?
    sim=FAIL
    if grep -qE '\[SUCCESS\].*\(sim\)' "$OUT/${tag}-sim.log" && [[ $src -eq 0 ]]; then
      sim=PASS
    fi
    tick=$(grep -oE 'Total tick: [0-9]+' "$OUT/${tag}-sim.log" | tail -1 | awk '{print $3}')
  fi

  echo -e "${param}\t${route}\t${op}\t${cpu}\t${sim}\t${tick}\t" >> "$TSV"
  echo "[DONE] $tag cpu=$cpu sim=$sim tick=${tick:--} $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
}

# 768 aiv remaining
for op in pke-decrypt kem-keygen kem-encaps kem-decaps; do
  run_one 768 aiv "$op" 3
done
# 768 cube all 6
for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
  run_one 768 cube "$op" 3
done
# 512 aiv all 6
for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
  run_one 512 aiv "$op" 2
done
# 512 cube all 6
for op in pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps; do
  run_one 512 cube "$op" 2
done

echo "DONE_ALL $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
python3 - <<'PY'
from pathlib import Path
tsv = Path("qa/artifacts/ops12-derive-512-768/sim/results.tsv").read_text().strip().splitlines()[1:]
rows = [r.split("\t") for r in tsv]
ok = sum(1 for r in rows if len(r) >= 5 and r[3] == "PASS" and r[4] == "PASS")
fail = sum(1 for r in rows if len(r) >= 5 and (r[3] == "FAIL" or r[4] == "FAIL"))
miss = sum(1 for r in rows if len(r) >= 5 and (r[3] == "MISS" or r[4] == "MISS"))
print(f"SUMMARY pass_both={ok} failish={fail} miss={miss} total_rows={len(rows)}")
PY
