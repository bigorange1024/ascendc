#!/usr/bin/env bash
# FIPS205 SLH · 非 profiler 全矩阵：采 [T_io] + [T_pipe]
# 36 格（SHAKE/SHA2 × 6 参数 × KeyGen/Sign/Verify）
# × 三列（on / old_sync=SHARD+GRAPH_ORCH=0 / graph=SHARD+图）
# × ROUNDS（默认 3）
#
# T_pipe = 掐头去尾 T_io：首段编排 → 设备结果就绪 sync（含中途调度；不含构图/最终 D2H）
# 需先拉取含 [T_pipe] Host 的 tip，并在每用例目录能 bash run.sh -r npu。
set -uo pipefail

ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/user_data/f205_tpipe_full_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
ROUNDS="${ROUNDS:-3}"
N_ON="${N_ON:-1}"
N_SHARD="${N_SHARD:-35}"
BUDGET="${BUDGET:-7200}"
FAMILIES="${FAMILIES:-shake sha2}"
PARAMS="${PARAMS:-128f 128s 192f 192s 256f 256s}"
OPS="${OPS:-keygen sign verify}"
MODES="${MODES:-on old_sync graph}"

mkdir -p "$OUT/logs"
LOG="$OUT/matrix.log"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
exec > >(tee -a "$LOG") 2>&1

echo "===== SLH T_pipe full matrix start $(date -Is) ====="
echo "OUT=$OUT ROOT=$ROOT SOC=$SOC DEV=$ASCEND_DEVICE_ID N_SHARD=$N_SHARD ROUNDS=$ROUNDS"
echo "tip=$(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null || echo NA)"

export PATH="${HOME}/Ascend/cann-9.0.0/tools/profiler/bin:${PATH:-}"
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
# shellcheck disable=SC1091
source "${HOME}/Ascend/ascend-toolkit/set_env.sh" 2>/dev/null || source "${HOME}/Ascend/cann/set_env.sh" 2>/dev/null || true
set -u
export ASCEND_DEVICE_ID
unset PYTHONPATH

echo -e "round\tfamily\tparam\top\tmode\tcorr\tt_io_us\tt_pipe_us\tlaunches\tgraph_setup_us\tlog" >"$TSV"
{
  echo "# FIPS205 SLH · T_io + T_pipe full matrix"
  echo "- stamp: $(basename "$OUT") tip=$(cd "$ROOT" && git rev-parse --short HEAD 2>/dev/null)"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID} N_ON=${N_ON} N_SHARD=${N_SHARD} ROUNDS=${ROUNDS}"
  echo "- T_pipe: 首段编排→设备就绪（含中途调度；不含构图/最终 D2H）"
  echo
} >"$SUMMARY"

case_dir() {
  local fam="$1" param="$2" op="$3"
  if [[ "$fam" == "shake" ]]; then
    echo "${ROOT}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
  else
    echo "${ROOT}/examples/stable/slh-dsa/sha2/slh-dsa-sha2-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
  fi
}

bin_name() {
  local fam="$1"
  if [[ "$fam" == "shake" ]]; then echo "slhdsa_shake_npu"; else echo "slhdsa_sha2_npu"; fi
}

shard_env_for_op() {
  local op="$1"
  unset SLH_KEYGEN_LEAF_SHARD SLH_SIGN_AUTH_SHARD SLH_VERIFY_WOTS_SHARD || true
  case "$op" in
    keygen) export SLH_KEYGEN_LEAF_SHARD=1 ;;
    sign) export SLH_SIGN_AUTH_SHARD=1 ;;
    verify) export SLH_VERIFY_WOTS_SHARD=1 ;;
  esac
}

parse_metrics() {
  python3 - "$1" <<'PY'
import re, sys
text = open(sys.argv[1], encoding="utf-8", errors="replace").read()
tio = re.findall(r"\[T_io\]\s+us=(\d+)\s+launches=(\d+)", text)
tpipe = re.findall(r"\[T_pipe\]\s+us=(\d+)", text)
gset = re.findall(r"\[graph_setup\]\s+us=(-?\d+)", text)
tio_us, launches = (tio[-1] if tio else ("NA", "NA"))
tpipe_us = tpipe[-1] if tpipe else "NA"
gs = gset[-1] if gset else "NA"
print(f"{tio_us}\t{tpipe_us}\t{launches}\t{gs}")
PY
}

pass_n=0
fail_n=0
expect=0

for ((r=1; r<=ROUNDS; r++)); do
  for fam in $FAMILIES; do
    for param in $PARAMS; do
      for op in $OPS; do
        for mode in $MODES; do
          expect=$((expect + 1))
          dir="$(case_dir "$fam" "$param" "$op")"
          tag="r${r}_${fam}_${param}_${op}_${mode}"
          log="$OUT/logs/${tag}.log"
          corr=FAIL
          tio=NA
          tpipe=NA
          launches=NA
          gsetup=NA
          echo "===== ${tag} $(date -Is) ====="
          if [[ ! -d "$dir" ]]; then
            echo "MISSING $dir"
            echo -e "${r}\t${fam}\t${param}\t${op}\t${mode}\tFAIL\tNA\tNA\tNA\tNA\t${log}" >>"$TSV"
            fail_n=$((fail_n + 1))
            continue
          fi
          (
            cd "$dir" || exit 91
            export ASCEND_DEVICE_ID CANNLAB=1 ASCENDC_CASE_SUPPORTS_NPU=1
            export SLH_PARAM="$param" SLH_MODE="$op"
            export BATCH_INST=1
            export KERNEL_COMPUTE_BUDGET_SEC="$BUDGET"
            unset SLH_KEYGEN_LEAF_SHARD SLH_SIGN_AUTH_SHARD SLH_VERIFY_WOTS_SHARD
            unset SLH_GRAPH_ORCH SLH_ASYNC_ORCH
            unset PYTHONPATH
            case "$mode" in
              on)
                export MULTI_INST="$N_ON"
                ;;
              old_sync)
                export MULTI_INST="$N_SHARD"
                shard_env_for_op "$op"
                export SLH_GRAPH_ORCH=0
                export SLH_ASYNC_ORCH=0
                ;;
              graph)
                export MULTI_INST="$N_SHARD"
                shard_env_for_op "$op"
                export SLH_GRAPH_ORCH=1
                # 图路径沿用用例默认 async 附带；显式打开以稳定
                export SLH_ASYNC_ORCH=1
                ;;
              *)
                echo "bad mode $mode"; exit 92
                ;;
            esac
            timeout --foreground -k 20 "$BUDGET" bash run.sh -r npu -v "$SOC"
          ) >"$log" 2>&1
          if grep -qE '\[SUCCESS\]' "$log"; then
            corr=PASS
            IFS=$'\t' read -r tio tpipe launches gsetup < <(parse_metrics "$log")
            if [[ "$tio" == "NA" || "$tpipe" == "NA" ]]; then
              echo "METRIC_FAIL tio=$tio tpipe=$tpipe"
              corr=FAIL
              fail_n=$((fail_n + 1))
            else
              pass_n=$((pass_n + 1))
            fi
          else
            echo "CORR_FAIL"; tail -40 "$log" || true
            fail_n=$((fail_n + 1))
          fi
          echo -e "${r}\t${fam}\t${param}\t${op}\t${mode}\t${corr}\t${tio}\t${tpipe}\t${launches}\t${gsetup}\t${log}" >>"$TSV"
          echo "RESULT ${tag} corr=${corr} T_io=${tio} T_pipe=${tpipe} launches=${launches} graph_setup=${gsetup}"
        done
      done
    done
  done
done

{
  echo "## Counts"
  echo "- PASS metric rows: ${pass_n}"
  echo "- FAIL rows: ${fail_n}"
  echo "- expect: ${expect} (36×3×${ROUNDS} if full defaults)"
  echo "- RESULT_DIR: ${OUT}"
} >>"$SUMMARY"

echo "===== done pass=${pass_n} fail=${fail_n} expect=${expect} ====="
echo "TSV=$TSV"
echo "开服务器后请跑："
echo "  ROOT=/mnt/workspace/ascendc OUT=/mnt/workspace/user_data/f205_tpipe_full_\$(date -u +%Y%m%dT%H%M%SZ) \\"
echo "    bash scripts/cannlab/slhdsa_tpipe_full_matrix.sh"
[[ "$fail_n" -eq 0 ]]
