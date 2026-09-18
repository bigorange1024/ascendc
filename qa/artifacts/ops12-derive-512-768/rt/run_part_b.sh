#!/usr/bin/env bash
# Part B: incubating Ops12 KEM RT (cpu + SIM_DIRECT) for 512/768 × aiv/cube.
# Uses scripts/stable_kem_liboqs_roundtrip.sh with Ops12 dirs (not frozen).
set -euo pipefail
cd /workspace
OUT="${OUT:-qa/artifacts/ops12-derive-512-768/rt}"
mkdir -p "$OUT"
TSV="$OUT/results.tsv"
LIVE="$OUT/live.txt"
echo -e "param\troute\tmode\tstatus\tnote" > "$TSV"
: > "$LIVE"

run_rt() {
  local param=$1 route=$2 k=$3
  local base="examples/incubating/ml-kem/ml-kem-${param}/${route}-ntt"
  local kg="${base}/exp-fips203-mlkem-kem-keygen-${route}-ntt-k${k}"
  local ep="${base}/exp-fips203-mlkem-kem-encaps-${route}-ntt-k${k}"
  local dp="${base}/exp-fips203-mlkem-kem-decaps-${route}-ntt-k${k}"
  local tag="${param}-${route}"
  local log="$OUT/${tag}.log"
  echo "[START] $tag $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
  for d in "$kg" "$ep" "$dp"; do
    if [[ ! -d "$d" ]]; then
      echo -e "${param}\t${route}\tall\tMISS\tno dir $d" >> "$TSV"
      echo "[MISS] $tag $d" | tee -a "$LIVE"
      return 0
    fi
  done
  set +e
  MLKEM_PARAM="${param}" \
  KEYGEN_DIR="$(pwd)/${kg}" \
  ENCAPS_DIR="$(pwd)/${ep}" \
  DECAPS_DIR="$(pwd)/${dp}" \
  CPU_TRIALS=1 SIM_TRIALS=1 NPU_TRIALS=0 \
  STABLE_KEM_RT_DIR="$(pwd)/${OUT}/fx-${tag}" \
  bash scripts/stable_kem_liboqs_roundtrip.sh >"$log" 2>&1
  local rc=$?
  set -e
  if [[ $rc -eq 0 ]] && grep -q '\[SUCCESS\] stable KEM' "$log"; then
    echo -e "${param}\t${route}\tcpu+sim\tPASS\t" >> "$TSV"
    echo "[PASS] $tag" | tee -a "$LIVE"
  else
    echo -e "${param}\t${route}\tcpu+sim\tFAIL\trc=$rc" >> "$TSV"
    echo "[FAIL] $tag rc=$rc" | tee -a "$LIVE"
    rg -n 'ERROR|FAIL|BLOCKED|PASS|SUCCESS|stable_kem' "$log" | tail -40 | tee -a "$LIVE" || true
  fi
}

run_rt 768 aiv 3
run_rt 768 cube 3
run_rt 512 aiv 2
run_rt 512 cube 2

echo "DONE_RT $(date -u +%H:%M:%SZ)" | tee -a "$LIVE"
python3 - <<'PY'
from pathlib import Path
rows=Path("qa/artifacts/ops12-derive-512-768/rt/results.tsv").read_text().strip().splitlines()[1:]
ok=sum(1 for r in rows if "\tPASS\t" in r or r.endswith("\tPASS"))
fail=sum(1 for r in rows if "\tFAIL\t" in r or r.split("\t")[3]=="FAIL")
print(f"SUMMARY rt_pass={ok} rt_fail={fail} total={len(rows)}")
PY
