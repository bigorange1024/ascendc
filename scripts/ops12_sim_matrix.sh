#!/usr/bin/env bash
# ops12_sim_matrix.sh — 6×2 算子 SIM 矩阵：编一次、连跑 N 次、采集 Total tick
#
# Usage:
#   bash scripts/ops12_sim_matrix.sh              # RUN_ROUNDS=2 默认
#   RUN_ROUNDS=3 bash scripts/ops12_sim_matrix.sh
#   ONLY=EN16,AE-E bash scripts/ops12_sim_matrix.sh
#
# Env:
#   RUN_ROUNDS   同二进制连跑轮数（默认 2）
#   SOC_VERSION  默认 Ascend910B4
#   OUT_TSV      结果表路径
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
source scripts/env.sh 2>/dev/null || true
if [ -f /home/ubuntu/Ascend/cann-9.0.0/set_env.sh ]; then
  # shellcheck disable=SC1091
  source /home/ubuntu/Ascend/cann-9.0.0/set_env.sh
elif [ -f /home/ubuntu/Ascend/ascend-toolkit/set_env.sh ]; then
  # shellcheck disable=SC1091
  source /home/ubuntu/Ascend/ascend-toolkit/set_env.sh
fi

RUN_ROUNDS="${RUN_ROUNDS:-2}"
SOC_VERSION="${SOC_VERSION:-Ascend910B4}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
OUT_DIR="${OUT_DIR:-$ROOT/qa/artifacts/ops12-sim-$STAMP}"
mkdir -p "$OUT_DIR"
OUT_TSV="${OUT_TSV:-$OUT_DIR/ticks.tsv}"
SUMMARY="${SUMMARY:-$OUT_DIR/SUMMARY.md}"

# id|alg|route|relpath
ALL=(
  "KG16|13|cann|graph-tests/kg_cann_ntt/KG16-pke-keygen-1launch"
  "KK07|16|cann|graph-tests/kg_cann_ntt/KK07-kem-keygen-1launch"
  "EN16|14|cann|graph-tests/enc_cann_ntt/EN16-encrypt-1launch"
  "EP07|17|cann|graph-tests/enc_cann_ntt/EP07-encaps-1launch"
  "DN16|15|cann|graph-tests/dec_cann_ntt/DN16-decrypt-1launch"
  "DP07|18|cann|graph-tests/dec_cann_ntt/DP07-decaps-1launch"
  "AK-G|13|aiv|graph-tests/aiv-kem-vector-sim/AK-G-pke-keygen"
  "AK-K|16|aiv|graph-tests/aiv-kem-vector-sim/AK-K-kem-keygen"
  "AE-E|14|aiv|graph-tests/aiv-kem-vector-sim/AE-E-encrypt"
  "AE-P|17|aiv|graph-tests/aiv-kem-vector-sim/AE-P-encaps"
  "AD-D|15|aiv|graph-tests/aiv-kem-vector-sim/AD-D-decrypt"
  "AD-P|18|aiv|graph-tests/aiv-kem-vector-sim/AD-P-decaps"
)

ONLY="${ONLY:-}"
echo -e "id\talg\troute\tstatus\ttick\trounds\twall_sec\tlog" > "$OUT_TSV"

run_one() {
  local id="$1" alg="$2" route="$3" rel="$4"
  local dir="$ROOT/$rel"
  local log="$OUT_DIR/${id}-sim.log"
  local t0 t1 wall tick status
  if [ ! -d "$dir" ]; then
    echo -e "${id}\t${alg}\t${route}\tMISSING\t-\t${RUN_ROUNDS}\t-\t-" >> "$OUT_TSV"
    return 1
  fi
  echo "===== SIM ${id} Alg.${alg} ${route} rounds=${RUN_ROUNDS} ====="
  t0=$(date +%s)
  set +e
  (
    cd "$dir"
    # 单次调用：内部 cmake 一次，再 RUN_ROUNDS 轮
    SIM_DIRECT=1 GEN_DATA_EACH_ROUND=0 SKIP_BUILD=0 RUN_ROUNDS="${RUN_ROUNDS}" \
      bash run.sh -r sim -v "${SOC_VERSION}"
  ) >"$log" 2>&1
  local rc=$?
  set -e
  t1=$(date +%s)
  wall=$((t1 - t0))
  tick="$(rg -o 'Total tick:\s*[0-9]+' "$log" | tail -1 | rg -o '[0-9]+' || true)"
  if [ -z "$tick" ]; then
    tick="$(rg -o 'Total tick =\s*[0-9]+' "$log" | tail -1 | rg -o '[0-9]+' || true)"
  fi
  if [ "$rc" -eq 0 ]; then status=PASS; else status=FAIL; fi
  echo -e "${id}\t${alg}\t${route}\t${status}\t${tick:--}\t${RUN_ROUNDS}\t${wall}\t${log}" >> "$OUT_TSV"
  echo "[${status}] ${id} tick=${tick:--} wall=${wall}s rc=${rc}"
  return "$rc"
}

fail=0
for row in "${ALL[@]}"; do
  IFS='|' read -r id alg route rel <<<"$row"
  if [ -n "$ONLY" ]; then
    case ",$ONLY," in
      *",$id,"*) ;;
      *) continue ;;
    esac
  fi
  if ! run_one "$id" "$alg" "$route" "$rel"; then
    fail=$((fail + 1))
  fi
done

{
  echo "# Ops12 SIM matrix"
  echo
  echo "- stamp: \`$STAMP\`"
  echo "- RUN_ROUNDS=${RUN_ROUNDS}（单次 \`run.sh\` 内编一次、连跑 N 次）"
  echo "- SOC=${SOC_VERSION} SIM_DIRECT=1"
  echo
  echo "| id | Alg | route | status | Total tick | rounds | wall_s |"
  echo "|----|-----|-------|--------|------------|--------|--------|"
  tail -n +2 "$OUT_TSV" | while IFS=$'\t' read -r id alg route status tick rounds wall log; do
    echo "| $id | $alg | $route | **$status** | ${tick} | ${rounds} | ${wall} |"
  done
  echo
  echo "TSV: \`$OUT_TSV\`"
  echo "fail_count=${fail}"
} > "$SUMMARY"

echo "SUMMARY -> $SUMMARY"
exit "$fail"
