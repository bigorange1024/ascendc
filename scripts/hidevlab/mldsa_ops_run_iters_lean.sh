#!/usr/bin/env bash
# ML-DSA AIV · KeyGen/Sign/Verify · 每核 RUN_ITERS lean ΣTD 扫（44/65；87 无 RUN_ITERS）
#
#   PS_LIST="65" OPS="keygen sign verify" NS="8 40" RS="2 8 32" \
#     bash scripts/hidevlab/mldsa_ops_run_iters_lean.sh
#
set -uo pipefail
ROOT="${ROOT:-/workspace/ascendc}"
OUT="${OUT:-/workspace/user_data/mldsa_ops_run_iters_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
PS_LIST="${PS_LIST:-65}"
OPS="${OPS:-keygen sign verify}"
NS="${NS:-8 40}"
RS="${RS:-2 8 32}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-1800}"
SKIP_CORR="${SKIP_CORR:-0}"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
LOG="$OUT/run.log"
exec > >(tee -a "$LOG") 2>&1

echo "===== ML-DSA OPS RUN_ITERS lean start $(date -Is) ====="
echo "OUT=${OUT} PS_LIST=${PS_LIST} OPS=${OPS} NS=${NS} RS=${RS} SOC=${SOC}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source /usr/local/Ascend/cann/set_env.sh 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1 CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

if ! command -v msprof >/dev/null 2>&1; then
  echo "FATAL: msprof missing"; exit 3
fi

echo -e "ps\top\tN\tR\tstatus\ttask_dur_us\tmean_us\tops_per_s\tlog" >"$TSV"
{
  echo "# ML-DSA · 每核 RUN_ITERS lean ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- PS_LIST=${PS_LIST} OPS=${OPS} NS=${NS} RS=${RS}"
  echo "- 语义: blockDim=N；每 AIV 串行 R 次完整算子"
  echo "- 口径: ΣTD µs；mean=ΣTD/(N×R)；ops/s=(N×R)/(ΣTD×1e-6)；**禁 host wall**"
  echo
  echo "| 参数组 | 算子 | 并行 AIV 数（MULTI_INST） | 每核串行次数（RUN_ITERS） | 状态 | 真机任务耗时 ΣTD（µs） | 整片均摊 mean（µs） | 吞吐（ops/s） |"
  echo "|-------:|------|--------------------------:|--------------------------:|------|-----------------------:|-------------------:|--------------:|"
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
                    total += float(str(row[k]).replace(",", "").split()[0])
                except ValueError:
                    pass
                break
print(f"{total:.3f}" if total > 0 else "NA")
PY
}

find_bin() {
  local d="$1" b
  for b in \
    "${d}/out/bin/ascendc_kernels_bbit" \
    "${d}/ascendc_kernels_bbit" \
    "${d}/build/ascendc_kernels_bbit"
  do
    [[ -x "$b" ]] && { echo "$b"; return 0; }
  done
  return 1
}

case_dir() {
  local ps="$1" op="$2"
  echo "${ROOT}/examples/stable/ml-dsa/ml-dsa-${ps}/aiv-ntt/stable-fips204-mldsa-${op}-aiv-ntt-${ps}"
}

pass=0
fail=0

for ps in $PS_LIST; do
  for op in $OPS; do
    CASE="$(case_dir "$ps" "$op")"
    if [[ ! -d "$CASE" ]]; then
      echo "FAIL missing ${CASE}"
      fail=$((fail + 1))
      continue
    fi
    for n in $NS; do
      for r in $RS; do
        tag="${ps}_${op}_mi${n}_r${r}"
        log="$OUT/${tag}.log"
        lean="$OUT/lean/${tag}"
        work="$OUT/_prof_${tag}"
        st="FAIL"
        td="NA"
        mean="NA"
        ops="NA"
        mkdir -p "$lean"
        echo "===== ${tag} $(date -Is) ====="

        if [[ "$SKIP_CORR" != "1" ]]; then
          (
            cd "$CASE" || exit 91
            export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
            export MULTI_INST="$n" RUN_ITERS="$r"
            export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
            timeout --foreground -k 20 "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
          ) >"$log" 2>&1
          rc=$?
          if ! grep -qE '\[SUCCESS\]' "$log" || [[ $rc -ne 0 ]]; then
            echo "FAIL ${tag} correctness rc=${rc}"
            tail -40 "$log" || true
            echo -e "${ps}\t${op}\t${n}\t${r}\tFAIL\tNA\tNA\tNA\t${log}" >>"$TSV"
            echo "| ${ps} | ${op} | ${n} | ${r} | FAIL | NA | NA | NA |" >>"$SUMMARY"
            fail=$((fail + 1))
            continue
          fi
          st="PASS"
        else
          st="SKIP_CORR"
          : >"$log"
        fi

        bin="$(find_bin "$CASE")" || {
          echo "FAIL ${tag} no_bin"
          echo -e "${ps}\t${op}\t${n}\t${r}\tNO_BIN\tNA\tNA\tNA\t${log}" >>"$TSV"
          echo "| ${ps} | ${op} | ${n} | ${r} | NO_BIN | NA | NA | NA |" >>"$SUMMARY"
          fail=$((fail + 1))
          continue
        }

        rm -rf "$work"
        mkdir -p "$work"
        (
          cd "$CASE" || exit 91
          export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1
          export MULTI_INST="$n" RUN_ITERS="$r"
          export KEYGEN_MEM=gm SIGN_NTT=aiv VERIFY_NTT=aiv VERIFY_EXP=baseline VERIFY_TC=accept
          export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
          cp -f "$bin" ./ascendc_kernels_bbit
          chmod +x ./ascendc_kernels_bbit
          mkdir -p input output
          MULTI_INST="$n" RUN_ITERS="$r" VERIFY_TC=accept python3 scripts/gen_data.py >>"$log" 2>&1 || true
          prof_out="${work}/msprof_raw"
          mkdir -p "$prof_out"
          timeout --foreground -k 20 "$BUDGET_PROF" \
            msprof --application="./ascendc_kernels_bbit" --output="$prof_out" --export=on \
            >"${lean}/msprof.log" 2>&1
        )
        lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1 || true)"
        if [[ -n "${lean_case}" ]]; then
          cp -a "$lean_case" "$lean/" 2>/dev/null || true
          td="$(extract_taskdur "$lean")"
        else
          echo "${tag}: no PROF_*"
          tail -40 "${lean}/msprof.log" 2>/dev/null || true
        fi

        if [[ "$td" != "NA" ]]; then
          mean="$(python3 -c "print(f'{float(\"$td\")/(float(\"$n\")*float(\"$r\")):.3f}')" 2>/dev/null || echo NA)"
          ops="$(python3 -c "print(round((float(\"$n\")*float(\"$r\"))/(float(\"$td\")*1e-6)))" 2>/dev/null || echo NA)"
          [[ "$st" == "SKIP_CORR" ]] || st="PASS"
        elif [[ "$st" == "PASS" ]]; then
          st="PROF_FAIL"
        fi

        echo -e "${ps}\t${op}\t${n}\t${r}\t${st}\t${td}\t${mean}\t${ops}\t${log}" >>"$TSV"
        echo "| ${ps} | ${op} | ${n} | ${r} | ${st} | ${td} | ${mean} | ${ops} |" >>"$SUMMARY"
        echo "RESULT ${tag} ${st} ΣTD=${td} mean=${mean} ops/s=${ops}"
        if [[ "$st" == "PASS" || "$st" == "SKIP_CORR" ]]; then
          pass=$((pass + 1))
        else
          fail=$((fail + 1))
        fi
      done
    done
  done
done

{
  echo
  echo "## results.tsv"
  echo '```'
  cat "$TSV"
  echo '```'
  echo
  echo "MLDSA_OPS_RUN_ITERS_DONE pass=${pass} fail=${fail} $(date -Is)"
  echo "OUT=${OUT}"
} >>"$SUMMARY"

echo "MLDSA_OPS_RUN_ITERS_DONE pass=${pass} fail=${fail} OUT=${OUT} $(date -Is)"
exit "$fail"
