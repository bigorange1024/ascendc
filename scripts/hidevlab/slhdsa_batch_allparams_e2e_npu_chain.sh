#!/usr/bin/env bash
# SLH-DSA · 全部参数组 × KeyGen/Sign/Verify · N×K（表 B）NPU 整链
#
# 默认 TREE=stable；主口径经 slhdsa_batch_inst_lean_taskdur.sh = **T_io**（ΣTD 旁注）。
# HASH∈{shake,sha2} × PARAM∈{128s,128f,192s,192f,256s,256f} × MODE∈{keygen,sign,verify}
# 默认 CORR：1:1 1:8；LEAN：1:1 1:8（Sign 不做满核；KG/Ver 可选 FULLCHIP=1）
#
#   bash scripts/hidevlab/slhdsa_batch_allparams_e2e_npu_chain.sh
#
set -uo pipefail
if [[ -z "${ROOT:-}" ]]; then
  if [[ -d /mnt/workspace/ascendc ]]; then ROOT="/mnt/workspace/ascendc"
  elif [[ -d /workspace/ascendc ]]; then ROOT="/workspace/ascendc"
  else ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"; fi
fi
if [[ -d /mnt/workspace ]]; then
  OUT="${OUT:-/mnt/workspace/slhdsa_batch_allparams_$(date -u +%Y%m%dT%H%M%SZ)}"
else
  OUT="${OUT:-${ROOT}/user_data/slhdsa_batch_allparams_$(date -u +%Y%m%dT%H%M%SZ)}"
fi
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
TREE="${TREE:-stable}"   # stable | incubating
HASHES="${HASHES:-shake sha2}"
PARAMS="${PARAMS:-128s 128f 192s 192f 256s 256f}"
MODES="${MODES:-keygen sign verify}"
CORR_PAIRS="${CORR_PAIRS:-1:1 1:8}"
LEAN_PAIRS="${LEAN_PAIRS:-1:1 1:8}"
FULLCHIP_KV="${FULLCHIP_KV:-1}"   # keygen/verify 追加 40:1
BUDGET_BUILD="${BUDGET_BUILD:-1200}"
BUDGET_PROF="${BUDGET_PROF:-1500}"
LEAN_SH="${ROOT}/scripts/hidevlab/slhdsa_batch_inst_lean_taskdur.sh"

mkdir -p "$OUT"
LOG="$OUT/chain.log"
SUMMARY="$OUT/SUMMARY.md"
TSV="$OUT/results.tsv"
exec > >(tee -a "$LOG") 2>&1

echo "===== BATCH all-params e2e start $(date -Is) ====="
echo "OUT=${OUT}"

export PATH="/usr/local/python3.12.13/bin:/root/.local/bin:${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/usr/local/Ascend/cann-9.1.0/tools/profiler/bin:${PATH}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
# CANNLab: /home/developer/Ascend/ascend-toolkit；HiDevLab: /usr/local/Ascend/cann
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null   || source /usr/local/Ascend/ascend-toolkit/set_env.sh 2>/dev/null   || source /usr/local/Ascend/cann/set_env.sh 2>/dev/null   || true
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/home/developer/Ascend/ascend-toolkit/latest/tools/profiler/bin:${PATH:-}"
set -u
export ASCEND_DEVICE_ID CANNLAB=1 HIDEVLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
unset PYTHONPATH

{
  echo "# SLH N×K all-params e2e NPU · 主口径 T_io（lean 脚本）"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC}"
  echo "- HASHES=${HASHES}"
  echo "- PARAMS=${PARAMS}"
  echo "- MODES=${MODES}"
  echo "- CORR_PAIRS=${CORR_PAIRS} LEAN_PAIRS=${LEAN_PAIRS} FULLCHIP_KV=${FULLCHIP_KV}"
  echo "- lean: ${LEAN_SH}（T_io 主栏；ΣTD 旁注）"
  echo
} >"$SUMMARY"
echo -e "hash\tparam\tmode\tkind\tN\tK\tstatus\tnote" >"$TSV"

fail=0
pass=0

case_dir() {
  local hash="$1" p="$2" mode="$3"
  local prefix="stable"
  local kind="stable"
  if [[ "$TREE" == "incubating" ]]; then
    prefix="exp"
    kind="incubating"
  fi
  echo "${ROOT}/examples/${kind}/slh-dsa/${hash}/slh-dsa-${hash}-${p}/aiv/${prefix}-fips205-slhdsa-${mode}-aiv-${p}"
}

for hash in $HASHES; do
  for p in $PARAMS; do
    for mode in $MODES; do
      cdir="$(case_dir "$hash" "$p" "$mode")"
      echo "## ${hash}-${p}-${mode}" >>"$SUMMARY"
      if [[ ! -d "$cdir" ]]; then
        echo "| MISSING ${cdir} |" >>"$SUMMARY"
        echo -e "${hash}\t${p}\t${mode}\tmissing\t-\t-\tFAIL\tno_dir" >>"$TSV"
        fail=$((fail + 1))
        continue
      fi
      for pair in $CORR_PAIRS; do
        n="${pair%%:*}"; k="${pair##*:}"
        tag="corr_${hash}_${p}_${mode}_N${n}_K${k}"
        echo "===== ${tag} $(date -Is) ====="
        (
          cd "$cdir" || exit 91
          export MULTI_INST="$n" BATCH_INST="$k" SLH_PARAM="$p" SLH_MODE="$mode"
          export KERNEL_COMPUTE_BUDGET_SEC="$BUDGET_BUILD"
          timeout --foreground -k 20 "$BUDGET_BUILD" bash run.sh -r npu -v "$SOC"
        ) >"$OUT/${tag}.log" 2>&1
        rc=$?
        if grep -qE '\[SUCCESS\]' "$OUT/${tag}.log" && [[ $rc -eq 0 ]]; then
          echo "| ${tag} | PASS |" >>"$SUMMARY"
          echo -e "${hash}\t${p}\t${mode}\tcorr\t${n}\t${k}\tPASS\t" >>"$TSV"
          echo "RESULT ${tag} PASS"
          pass=$((pass + 1))
        else
          echo "| ${tag} | FAIL rc=${rc} |" >>"$SUMMARY"
          echo -e "${hash}\t${p}\t${mode}\tcorr\t${n}\t${k}\tFAIL\trc=${rc}" >>"$TSV"
          echo "RESULT ${tag} FAIL rc=${rc}"
          tail -25 "$OUT/${tag}.log" || true
          fail=$((fail + 1))
        fi
      done

      # lean
      pairs="$LEAN_PAIRS"
      if [[ "$FULLCHIP_KV" == "1" && ( "$mode" == "keygen" || "$mode" == "verify" ) ]]; then
        pairs="${pairs} 40:1"
      fi
      lean_out="$OUT/lean_${hash}_${p}_${mode}"
      mkdir -p "$lean_out"
      PAIRS="$pairs" OUT="$lean_out" SOC_VERSION="$SOC" \
        BUDGET_BUILD="$BUDGET_BUILD" BUDGET_PROF="$BUDGET_PROF" \
        CASE_DIR="$cdir" SLH_MODE="$mode" OP_NAME="${hash}_${p}_${mode}" \
        bash "$LEAN_SH"
      lean_rc=$?
      if [[ -f "$lean_out/SUMMARY.md" ]]; then
        {
          echo
          echo "### lean ${hash}-${p}-${mode}"
          cat "$lean_out/SUMMARY.md"
        } >>"$SUMMARY"
      fi
      if [[ $lean_rc -eq 0 ]]; then
        echo -e "${hash}\t${p}\t${mode}\tlean\t-\t-\tPASS\t" >>"$TSV"
        pass=$((pass + 1))
        echo "RESULT lean_${hash}_${p}_${mode} PASS"
      else
        echo -e "${hash}\t${p}\t${mode}\tlean\t-\t-\tFAIL\trc=${lean_rc}" >>"$TSV"
        fail=$((fail + 1))
        echo "RESULT lean_${hash}_${p}_${mode} FAIL rc=${lean_rc}"
      fi
    done
  done
done

{
  echo
  echo "## counts PASS=${pass} FAIL=${fail}"
  echo "- done $(date -Is)"
} >>"$SUMMARY"
echo "===== chain done PASS=${pass} FAIL=${fail} OUT=${OUT} ====="
[[ "$fail" -eq 0 ]]
