#!/usr/bin/env bash
# kem_fullchip_all_params_taskdur.sh — 512 + 768 + 1024 满核同批（强制）
#
# 2026-09-25 用户钉死：禁止再只测 1024。三项必须同一次开机交齐。
#
#   PARAMS="512 768 1024" bash scripts/cannlab/kem_fullchip_all_params_taskdur.sh
#
# 现状：
#   - 1024：probe-f203-{aiv,cube}-multi-inst-kem-keygen 已齐
#   - 512/768：多实例探针未齐 → 本脚本对缺项直接 FAIL 并打印补齐路径（勿静默跳过）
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
  echo "- **缺探针必须 FAIL，禁止只交 1024**"
  echo
} >"$SUMMARY"

probe_for() {
  local param="$1" route="$2"
  case "${param}:${route}" in
    1024:aiv) echo "${ROOT}/ascendc-tests/probe-f203-aiv-multi-inst-kem-keygen" ;;
    1024:cube) echo "${ROOT}/ascendc-tests/probe-f203-cube-multi-inst-kem-keygen" ;;
    512:aiv|768:aiv|512:cube|768:cube)
      # 预期路径（待建）：probe-f203-{aiv,cube}-multi-inst-kem-keygen-k{2,3}
      local k=4
      [[ "$param" == "512" ]] && k=2
      [[ "$param" == "768" ]] && k=3
      echo "${ROOT}/ascendc-tests/probe-f203-${route}-multi-inst-kem-keygen-k${k}"
      ;;
    *) echo "" ;;
  esac
}

fail=0
for param in $PARAMS; do
  echo "===== PARAM=${param} =====" | tee -a "$SUMMARY"
  if [[ "$param" == "1024" ]]; then
    sub_out="${OUT_ROOT}/kem${param}"
    mkdir -p "$sub_out"
    set +e
    ROOT="$ROOT" OUT="$sub_out" ROUTES="$ROUTES" NS_AIV="$NS_AIV" NS_CUBE="$NS_CUBE" \
      SKIP_CORRECTNESS="$SKIP_CORRECTNESS" \
      bash "${ROOT}/scripts/cannlab/kem1024_fullchip_multi_inst_taskdur.sh"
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
    continue
  fi

  # 512/768：探针未齐则硬失败（用户：不要再静默漏测）
  missing=0
  for route in $ROUTES; do
    pdir="$(probe_for "$param" "$route")"
    if [[ -z "$pdir" || ! -d "$pdir" ]]; then
      echo "- ${param}/${route}: MISSING probe ${pdir:-?} — 须先建多实例壳（注意 512 η1=3）" | tee -a "$SUMMARY"
      echo -e "${param}\t${route}\tNA\tMISSING_PROBE\tNA\tNA\tNA\t" >>"$TSV"
      missing=1
      fail=1
    fi
  done
  if [[ $missing -eq 0 ]]; then
    echo "- ${param}: probes present but driver 未接（补齐后接 kem1024 同构循环）" >>"$SUMMARY"
    fail=1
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
