#!/usr/bin/env bash
# HashF Bridge OneShot · 满核每核单用例(batch=1) + 满核每核batch(batch=35)
#
# 语义：blockDim=N；每 AIV 各跑完整 HashF 批（编译期常量用例）。
#   HASH=sha2|shake  BATCHES="1 35"  NS_AIV="1 40"
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
HASH="${HASH:-sha2}"
OUT="${OUT:-/workspace/user_data/slhdsa_${HASH}_hash_batch_fullchip_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B4}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-600}"
BUDGET_PROF="${BUDGET_PROF:-600}"
FULLCHIP_N="${FULLCHIP_N:-40}"
NS_AIV="${NS_AIV:-1 ${FULLCHIP_N}}"
PARAMS="${PARAMS:-128s 128f 192s 192f 256s 256f}"
BATCHES="${BATCHES:-1 35}"
case "$HASH" in
  shake)
    PROBE="${ROOT}/ascendc-tests/probe-f205-slhdsa-shake-hash-batch"
    BIN_NAME="slh_hash_batch_npu"
    ;;
  sha2)
    PROBE="${ROOT}/ascendc-tests/probe-f205-slhdsa-sha2-hash-batch"
    BIN_NAME="sha2_hash_batch_npu"
    ;;
  *) echo "FATAL: HASH=shake|sha2"; exit 2 ;;
esac
LOG="${OUT}/hash_batch_fullchip.log"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== SLH-${HASH} HashF Bridge fullchip start $(date -Is) ====="
echo "OUT=${OUT} PROBE=${PROBE}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /usr/local/Ascend/cann/set_env.sh 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH

if ! command -v msprof >/dev/null 2>&1; then
  echo "FATAL: msprof missing"; exit 3
fi

echo -e "hash\tparam\tbatch\tN\tstatus\ttask_dur_us\teta_vs_N1\tops_per_s\thashf_per_s\tlog" >"$TSV"
{
  echo "# SLH-${HASH} HashF Bridge · 满核每核单用例/Batch"
  echo "- stamp: $(basename "$OUT")"
  echo "- 语义：blockDim=N；每 AIV 完整 HashF batch（batch=1 单用例 / batch=35 Batch）"
  echo "- ops/s = N/(ΣTD×1e-6)（批作业数/s）；HashF/s = ops/s × batch"
  echo
  echo "| hash | param | batch | N | status | ΣTD (µs) | η | ops/s | HashF/s |"
  echo "|------|-------|------:|--:|--------|---------:|--:|------:|--------:|"
} >"$SUMMARY"

extract_taskdur() {
  local lean_case="$1"
  python3 - "$lean_case" <<'PY'
import csv, glob, os, sys
case = sys.argv[1]
paths = sorted(glob.glob(os.path.join(case, "**", "op_summary*.csv"), recursive=True))
if not paths:
    print("NA"); raise SystemExit(0)
total = 0.0
with open(paths[-1], newline="", encoding="utf-8", errors="replace") as f:
    r = csv.DictReader(f)
    for row in r:
        for k in ("Task Duration(us)", "Task Duration(µs)", "Task Duration"):
            if k in row and row[k]:
                try:
                    total += float(row[k]); break
                except ValueError:
                    pass
print(f"{total:.3f}" if total > 0 else "NA")
PY
}

declare -A T1=()
pass=0
fail=0
for param in $PARAMS; do
  for batch in $BATCHES; do
    for n in $NS_AIV; do
      tag="${HASH}_${param}_b${batch}_N${n}"
      mode="single"; [[ "$batch" != "1" ]] && mode="batch"
      log="$OUT/${tag}.log"
      lean="$OUT/lean/${tag}"
      mkdir -p "$lean"
      echo "===== ${tag} $(date -Is) ====="
      (
        cd "$PROBE" || exit 91
        export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
        export SLH_PROBE=bridge_oneshot
        export SLH_PARAM="$param" SLH_BATCH="$batch" MULTI_INST="$n"
        export KERNEL_COMPUTE_BUDGET_SEC="$BUDGET_BUILD"
        unset PYTHONPATH
        timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
      ) >"$log" 2>&1
      rc=$?
      st="FAIL"; td="NA"; eta="NA"; ops="NA"; hps="NA"
      if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
        work="$OUT/_prof_${tag}"
        rm -rf "$work"; mkdir -p "$work/msprof_raw"
        (
          cd "$PROBE" || exit 91
          export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
          export SLH_PROBE=bridge_oneshot SLH_PARAM="$param" SLH_BATCH="$batch" MULTI_INST="$n"
          unset PYTHONPATH
          python3 gen_data.py >>"$log" 2>&1
          timeout --foreground -k 20 "$BUDGET_PROF" \
            msprof --application="./${BIN_NAME}" --output="$work/msprof_raw" --export=on \
            >"${lean}/msprof.log" 2>&1
        )
        lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
        if [[ -n "$lean_case" ]]; then
          cp -a "$lean_case" "$lean/" 2>/dev/null || true
          td="$(extract_taskdur "$lean")"
        fi
      fi
      if [[ "$td" != "NA" ]]; then
        st="PASS"
        key="${param}_${batch}"
        if [[ "$n" == "1" ]]; then
          T1["$key"]="$td"
          eta="1.000"
          ops="$(python3 -c "print(f'{1e6/float(\"$td\"):.3f}')")"
        else
          t1="${T1[$key]:-}"
          if [[ -n "$t1" ]]; then
            eta="$(python3 -c "print(f'{float(\"$t1\")/float(\"$td\"):.4f}')")"
          fi
          ops="$(python3 -c "print(f'{float(\"$n\")/(float(\"$td\")*1e-6):.3f}')")"
        fi
        hps="$(python3 -c "print(f'{float(\"$ops\")*float(\"$batch\"):.3f}')")"
        pass=$((pass + 1))
      else
        fail=$((fail + 1))
        tail -30 "$log" || true
      fi
      echo -e "${HASH}\t${param}\t${batch}\t${n}\t${st}\t${td}\t${eta}\t${ops}\t${hps}\t${log}" >>"$TSV"
      echo "| ${HASH} | ${param} | ${batch} | ${n} | ${st} | ${td} | ${eta} | ${ops} | ${hps} |" >>"$SUMMARY"
      echo "RESULT ${tag} ${st} ΣTD=${td} η=${eta} ops/s=${ops} HashF/s=${hps}"
    done
  done
done

echo "HASH_BATCH_FULLCHIP_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$([[ $fail -eq 0 ]] && echo 0 || echo 1)"
