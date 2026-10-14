#!/usr/bin/env bash
# Local CPU matrix: HASH × PARAM × MODE × (N:K)
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${OUT:-/opt/cursor/artifacts/slhdsa_batch_allparams_cpu_$(date -u +%Y%m%dT%H%M%SZ)}"
HASHES="${HASHES:-shake sha2}"
PARAMS="${PARAMS:-128s 128f 192s 192f 256s 256f}"
MODES="${MODES:-keygen sign verify}"
PAIRS="${PAIRS:-1:1 1:8}"
SOC="${SOC:-Ascend910B4}"
mkdir -p "$OUT"
TSV="$OUT/results.tsv"
echo -e "hash\tparam\tmode\tN\tK\tstatus\tlog" >"$TSV"
fail=0
pass=0
for hash in $HASHES; do
  for p in $PARAMS; do
    for mode in $MODES; do
      cdir="$ROOT/examples/incubating/slh-dsa/${hash}/slh-dsa-${hash}-${p}/aiv/exp-fips205-slhdsa-${mode}-aiv-${p}"
      for pair in $PAIRS; do
        n="${pair%%:*}"; k="${pair##*:}"
        tag="cpu_${hash}_${p}_${mode}_N${n}_K${k}"
        log="$OUT/${tag}.log"
        echo "===== ${tag} $(date -Is) ====="
        if [[ ! -d "$cdir" ]]; then
          echo -e "${hash}\t${p}\t${mode}\t${n}\t${k}\tMISSING\t" >>"$TSV"
          fail=$((fail + 1)); continue
        fi
        ( cd "$cdir" && MULTI_INST="$n" BATCH_INST="$k" bash run.sh -r cpu -v "$SOC" ) >"$log" 2>&1
        rc=$?
        if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
          echo "PASS ${tag}"
          echo -e "${hash}\t${p}\t${mode}\t${n}\t${k}\tPASS\t${log}" >>"$TSV"
          pass=$((pass + 1))
        else
          echo "FAIL ${tag} rc=${rc}"
          tail -20 "$log" || true
          echo -e "${hash}\t${p}\t${mode}\t${n}\t${k}\tFAIL\t${log}" >>"$TSV"
          fail=$((fail + 1))
        fi
      done
    done
  done
done
echo "PASS=${pass} FAIL=${fail}" | tee "$OUT/SUMMARY.txt"
[[ "$fail" -eq 0 ]]
