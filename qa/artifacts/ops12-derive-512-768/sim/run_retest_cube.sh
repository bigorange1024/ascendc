#!/usr/bin/env bash
# Retest cube ops after fixes. Sequential cpu then SIM_DIRECT.
set +e
cd /workspace
OUT=qa/artifacts/ops12-derive-512-768/sim
LIVE=$OUT/retest_live.txt
TSV=$OUT/results.tsv
: > "$LIVE"

upsert() {
  local param=$1 route=$2 op=$3 cpu=$4 sim=$5 tick=$6 note=$7
  python3 - <<PY
from pathlib import Path
p=Path("$TSV")
lines=p.read_text().splitlines()
hdr=lines[0]
rows=[]
found=False
for line in lines[1:]:
    cols=line.split("\t")
    if cols[0]=="$param" and cols[1]=="$route" and cols[2]=="$op":
        rows.append("\t".join(["$param","$route","$op","$cpu","$sim","$tick","$note"]))
        found=True
    else:
        rows.append(line)
if not found:
    rows.append("\t".join(["$param","$route","$op","$cpu","$sim","$tick","$note"]))
p.write_text(hdr+"\n"+"\n".join(rows)+"\n")
PY
}

run_one() {
  local param=$1 route=$2 op=$3 k=$4
  local dir="examples/incubating/ml-kem/ml-kem-${param}/${route}-ntt/exp-fips203-mlkem-${op}-${route}-ntt-k${k}"
  local tag="retest-${param}-${route}-${op}"
  echo "[START] $tag $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
  (cd "$dir" && bash run.sh -r cpu -v Ascend910B4) >"$OUT/${tag}-cpu.log" 2>&1
  local crc=$?
  local cpu=FAIL
  grep -qE '\[SUCCESS\].*\(cpu\)' "$OUT/${tag}-cpu.log" && [[ $crc -eq 0 ]] && cpu=PASS
  local sim=SKIP tick=
  if [[ "$cpu" == PASS ]]; then
    (cd "$dir" && SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4) >"$OUT/${tag}-sim.log" 2>&1
    local src=$?
    sim=FAIL
    grep -qE '\[SUCCESS\].*\(sim\)' "$OUT/${tag}-sim.log" && [[ $src -eq 0 ]] && sim=PASS
    tick=$(grep -oE 'Total tick: [0-9]+' "$OUT/${tag}-sim.log" | tail -1 | awk '{print $3}')
  fi
  upsert "$param" "$route" "$op" "$cpu" "$sim" "${tick}" "retest"
  echo "[DONE] $tag cpu=$cpu sim=$sim tick=${tick:--}" | tee -a "$LIVE"
}

# Priority: 768 cube keygens first (known crash path), then others
run_one 768 cube pke-keygen 3
run_one 768 cube kem-keygen 3
run_one 768 cube pke-encrypt 3
run_one 768 cube pke-decrypt 3
run_one 768 cube kem-encaps 3
run_one 768 cube kem-decaps 3
run_one 512 cube pke-keygen 2
run_one 512 cube kem-keygen 2
run_one 512 cube pke-decrypt 2
run_one 512 cube kem-decaps 2
# encrypt already partially working but FAIL verify — retry
run_one 512 cube pke-encrypt 2

echo "RETEST_DONE $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
bash qa/artifacts/ops12-derive-512-768/sim/refresh_matrix.sh
