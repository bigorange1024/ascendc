#!/usr/bin/env bash
# kem_fullchip_all_params_taskdur.sh — 512 + 768 + 1024 满核同批（强制）
#
# 用户钉死：禁止再只测 1024。三项必须同一次开机交齐。
#
#   PARAMS="512 768 1024" bash scripts/cannlab/kem_fullchip_all_params_taskdur.sh
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
PARAMS="${PARAMS:-512 768 1024}"
ROUTES="${ROUTES:-aiv cube}"
NS_AIV="${NS_AIV:-1 2 40}"
NS_CUBE="${NS_CUBE:-1 2 20}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
OUT_ROOT="${OUT:-/mnt/workspace/kem_fullchip_all_$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$OUT_ROOT"
SUMMARY="$OUT_ROOT/SUMMARY.md"
TSV="$OUT_ROOT/results_all.tsv"
echo -e "param\troute\tN\tstatus\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"
{
  echo "# KEM 满核全参数 · 512+768+1024"
  echo "- stamp: $(basename "$OUT_ROOT")"
  echo "- PARAMS=${PARAMS}"
  echo "- ROUTES=${ROUTES}"
  echo "- **缺探针 / 子跑失败 → 整批 FAIL；禁止只交 1024**"
  echo
} >"$SUMMARY"

fail=0
for param in $PARAMS; do
  echo "===== PARAM=${param} =====" | tee -a "$SUMMARY"
  sub_out="${OUT_ROOT}/kem${param}"
  mkdir -p "$sub_out"
  set +e
  ROOT="$ROOT" OUT="$sub_out" PARAM="$param" ROUTES="$ROUTES" \
    NS_AIV="$NS_AIV" NS_CUBE="$NS_CUBE" SKIP_CORRECTNESS="$SKIP_CORRECTNESS" \
    bash "${ROOT}/scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh"
  rc=$?
  set -e
  if [[ -f "${sub_out}/results.tsv" ]]; then
    tail -n +2 "${sub_out}/results.tsv" | while IFS= read -r line; do
      echo -e "${param}\t${line}" >>"$TSV"
    done
  fi
  if [[ $rc -ne 0 ]]; then
    echo "- ${param}: FAIL rc=${rc}" >>"$SUMMARY"
    fail=1
  else
    echo "- ${param}: OK → ${sub_out}" >>"$SUMMARY"
  fi
done

{
  echo
  echo "## 门禁"
  if [[ $fail -eq 0 ]]; then
    echo "- ALL_PARAMS_OK"
  else
    echo "- ALL_PARAMS_INCOMPLETE — 禁止把仅 1024 当成全家桶交付"
  fi
} >>"$SUMMARY"

echo "$OUT_ROOT"
cat "$TSV"
exit "$fail"
