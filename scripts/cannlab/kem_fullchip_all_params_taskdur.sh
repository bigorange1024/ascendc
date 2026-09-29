#!/usr/bin/env bash
# kem_fullchip_all_params_taskdur.sh — 全算子 × 全参数 满核同批
#
# 用户钉死：禁止再只测 1024 / 只测 KeyGen。
#   OPS="keygen encaps decaps" PARAMS="512 768 1024" \
#     bash scripts/cannlab/kem_fullchip_all_params_taskdur.sh
#
# Encaps/Decaps 目前仅 aiv 探针；cube 缺探针记 MISSING（整批 FAIL，不装绿）。
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
PARAMS="${PARAMS:-512 768 1024}"
OPS="${OPS:-keygen encaps decaps}"
# 默认：KeyGen 跑 aiv+cube；Encaps/Decaps 由子脚本默认 aiv
ROUTES_KEYGEN="${ROUTES_KEYGEN:-aiv cube}"
ROUTES_AE="${ROUTES_AE:-aiv cube}"
NS_AIV="${NS_AIV:-1 2 40}"
NS_CUBE="${NS_CUBE:-1 2 20}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
OUT_ROOT="${OUT:-/mnt/workspace/kem_fullchip_all_$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$OUT_ROOT"
SUMMARY="$OUT_ROOT/SUMMARY.md"
TSV="$OUT_ROOT/results_all.tsv"
echo -e "param\top\troute\tN\tstatus\ttask_dur_us\teta_vs_N1\tops_per_s\tlog" >"$TSV"
{
  echo "# KEM 满核全家桶 · OPS×PARAMS"
  echo "- stamp: $(basename "$OUT_ROOT")"
  echo "- OPS=${OPS}"
  echo "- PARAMS=${PARAMS}"
  echo "- ROUTES_KEYGEN=${ROUTES_KEYGEN} · ROUTES_AE=${ROUTES_AE}"
  echo "- NS_AIV=${NS_AIV} · NS_CUBE=${NS_CUBE}"
  echo "- **缺探针 / 子跑失败 → 整批 FAIL；禁止只交 1024 或只交 KeyGen**"
  echo
} >"$SUMMARY"

fail=0
for op in $OPS; do
  for param in $PARAMS; do
    echo "===== OP=${op} PARAM=${param} =====" | tee -a "$SUMMARY"
    sub_out="${OUT_ROOT}/kem${param}_${op}"
    mkdir -p "$sub_out"
    routes="$ROUTES_KEYGEN"
    if [[ "$op" != "keygen" ]]; then
      routes="$ROUTES_AE"
    fi
    set +e
    ROOT="$ROOT" OUT="$sub_out" PARAM="$param" OP="$op" ROUTES="$routes" \
      NS_AIV="$NS_AIV" NS_CUBE="$NS_CUBE" SKIP_CORRECTNESS="$SKIP_CORRECTNESS" \
      bash "${ROOT}/scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh"
    rc=$?
    set -e
    if [[ -f "${sub_out}/results.tsv" ]]; then
      # results.tsv header: op route N status ... — prepend param
      tail -n +2 "${sub_out}/results.tsv" | while IFS= read -r line; do
        echo -e "${param}\t${line}" >>"$TSV"
      done
    fi
    if [[ $rc -ne 0 ]]; then
      echo "- ${op}/${param}: FAIL rc=${rc}" >>"$SUMMARY"
      fail=1
    else
      echo "- ${op}/${param}: OK → ${sub_out}" >>"$SUMMARY"
    fi
  done
done

{
  echo
  echo "## 门禁"
  if [[ $fail -eq 0 ]]; then
    echo "- ALL_OPS_PARAMS_OK"
  else
    echo "- ALL_OPS_PARAMS_INCOMPLETE — 禁止把子集当成全家桶交付"
  fi
  echo
  echo "## results_all.tsv"
  echo '```'
  cat "$TSV"
  echo '```'
} >>"$SUMMARY"

echo "$OUT_ROOT"
cat "$TSV"
exit "$fail"
