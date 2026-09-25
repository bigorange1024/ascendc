#!/usr/bin/env bash
# ML-KEM-1024 满卡多实例吞吐：aiv N∈{1,2,40}（每 AIV 一实例）
#
# 契约：docs/notes/ML-KEM-满卡多实例吞吐模型.md
# 探针：ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen
#
# 禁读：单核 Σus×40；Host 循环 launch 40 次。
# cube 满卡（blockDim≤20）待同构探针；本脚本先锁 aiv-ntt。
#
#   bash scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
CASE="${CASE:-${ROOT}/ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen}"
OUT="${OUT:-/mnt/workspace/kem1024_fullchip_aiv_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
# 默认阶梯：1 → 2 → 40（可用 NS="1 2 8" 缩短）
NS="${NS:-1 2 40}"
BUDGET_CASE="${BUDGET_CASE:-1200}"
BUDGET_PROF="${BUDGET_PROF:-900}"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
echo -e "N\tstatus\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"

export LD_LIBRARY_PATH="/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}"
set +u
# shellcheck disable=SC1091
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null \
  || true
# shellcheck disable=SC1091
source "${ROOT}/scripts/env.sh" 2>/dev/null || true
set -u
export CANNLAB=1 NPU_SINGLE_CARD=1 ASCEND_DEVICE_ID ASCENDC_CASE_SUPPORTS_NPU=1

{
  echo "# KEM-1024 aiv-ntt 满卡多实例 · Σ Task Duration"
  echo "- stamp: $(basename "$OUT")"
  echo "- CASE=${CASE}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- NS=${NS}"
  echo "- 模型：blockDim=N · 每 AIV 1 实例 · 1 launch"
  echo "- η = T(1) / T(N)；ops/s ≈ N / (T(N)·1e-6)"
  echo "- **禁止** 用 T(1)/N 假装 T(N)"
  echo
} >"$SUMMARY"

extract_taskdur() {
  local lean_case="$1"
  python3 - "$lean_case" <<'PY'
import csv, glob, os, sys
case = sys.argv[1]
paths = sorted(glob.glob(os.path.join(case, "**", "op_summary_*.csv"), recursive=True))
if not paths:
    print("NA"); raise SystemExit(0)
total = 0.0
with open(paths[-1], newline="") as f:
    r = csv.DictReader(f)
    for row in r:
        for k in ("Task Duration(us)", "Task Duration(µs)", "Task Duration"):
            if k in row and row[k]:
                try: total += float(row[k])
                except ValueError: pass
                break
print(f"{total:.3f}" if total else "NA")
PY
}

T1=""
for N in $NS; do
  log="$OUT/N${N}.log"
  lean="$OUT/lean/N${N}"
  mkdir -p "$lean"
  echo "===== MULTI_INST=${N} =====" | tee -a "$SUMMARY"
  set +e
  (
    cd "$CASE" || exit 91
    export MULTI_INST="$N" ASCEND_DEVICE_ID CANNLAB=1
    timeout "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
  ) >"$log" 2>&1
  rc=$?
  set -e
  if [[ $rc -ne 0 ]]; then
    echo -e "${N}\tFAIL\tNA\tNA\tNA\t${log}" >>"$TSV"
    echo "- N=${N}: FAIL rc=${rc}" >>"$SUMMARY"
    continue
  fi
  set +e
  (
    cd "$CASE" || exit 91
    export MULTI_INST="$N" ASCEND_DEVICE_ID SKIP_BUILD=1
    if [[ -x "${ROOT}/scripts/msprof_run.sh" ]]; then
      timeout "$BUDGET_PROF" bash "${ROOT}/scripts/msprof_run.sh" \
        -o "$lean" -- bash -c "cd '$CASE' && SKIP_BUILD=1 MULTI_INST=$N bash run.sh -r npu -v $SOC"
    else
      echo "no msprof_run" >"$lean/SKIP.txt"
    fi
  ) >>"$log" 2>&1
  set -e
  td="$(extract_taskdur "$lean")"
  eta="NA"
  ops="NA"
  if [[ "$td" != "NA" && "$td" != "0.000" ]]; then
    if [[ -z "$T1" && "$N" = "1" ]]; then
      T1="$td"
    fi
    if [[ -n "$T1" ]]; then
      eta="$(python3 -c "print(f'{float('$T1')/float('$td'):.4f}')")"
    fi
    ops="$(python3 -c "print(f'{float('$N')/(float('$td')*1e-6):.1f}')")"
  fi
  echo -e "${N}\tPASS\t${td}\t${eta}\t${ops}\t${log}" >>"$TSV"
  echo "- N=${N}: PASS · ΣTD≈${td} µs · η≈${eta} · ops/s≈${ops}" >>"$SUMMARY"
done

echo "$OUT"
cat "$TSV"
