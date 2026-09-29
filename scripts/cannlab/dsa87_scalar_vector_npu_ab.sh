#!/usr/bin/env bash
# ML-DSA-87 · NPU 标量 vs 向量复测（ACVP + lean Σ Task Duration）
#
# 覆盖：
#   KeyGen GM（仅 Gather 向量路径；设备侧已无标量 NTT 开关）
#   Sign SIGN_NTT=aiv  （Wire V2 / Gather NTT+INTT）
#   Sign SIGN_NTT=scalar（S3 标量 NTT 对照）
#
#   bash scripts/cannlab/dsa87_scalar_vector_npu_ab.sh
#   SKIP_CORRECTNESS=1 bash …   # 仅补采 msprof
#
# 禁止：host wall 冒充；只交向量装成「标量+向量都测了」
set -u
ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/dsa87_scalar_vector_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_CASE="${BUDGET_CASE:-1800}"
BUDGET_PROF="${BUDGET_PROF:-900}"
SKIP_CORRECTNESS="${SKIP_CORRECTNESS:-0}"
KEYGEN_CASE="${KEYGEN_CASE:-${ROOT}/ascendc-tests/probe-f204-aiv-ntt-keygen-device}"
SIGN_CASE="${SIGN_CASE:-${ROOT}/ascendc-tests/probe-f204-aiv-ntt-sign-device}"
mkdir -p "$OUT/lean"
TSV="$OUT/results.tsv"
SUMMARY="$OUT/SUMMARY.md"
echo -e "probe\tpath\tstatus\ttask_dur_us\tlog" >"$TSV"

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
export PATH="${ASCEND_TOOLKIT_HOME:-}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:/home/developer/Ascend/cann-9.0.0/tools/profiler/bin:/home/developer/Ascend/ascend-toolkit/latest/tools/profiler/bin:${PATH}"

{
  echo "# DSA-87 · NPU 标量 vs 向量复测"
  echo "- stamp: $(basename "$OUT")"
  echo "- KEYGEN=${KEYGEN_CASE}"
  echo "- SIGN=${SIGN_CASE}"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- 矩阵：keygen_gm(vector-only) + sign_aiv + sign_scalar"
  echo "- 口径：Σ Task Duration（µs）；禁 host wall"
  echo "- msprof=$(command -v msprof || echo MISSING)"
  echo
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

# tag path_label case_dir env_exports...
run_one() {
  local tag="$1" path_label="$2" case="$3"
  shift 3
  # remaining: KEY=VAL pairs for the case env
  local -a extra_env=("$@")
  local log="$OUT/${tag}.log"
  local lean="$OUT/lean/${tag}"
  local st="FAIL" td="NA" rc=1
  mkdir -p "$lean"
  echo "===== ${tag} path=${path_label} $(date -Iseconds) =====" | tee -a "$SUMMARY"

  if [[ "${SKIP_CORRECTNESS}" != "1" ]]; then
    (
      cd "$case" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1
      for kv in "${extra_env[@]}"; do
        # shellcheck disable=SC2163
        export "$kv"
      done
      timeout --foreground -k 20 "$BUDGET_CASE" bash run.sh -r npu -v "$SOC"
    ) >"$log" 2>&1
    rc=$?
    if grep -qE '\[SUCCESS\]' "$log" && [[ $rc -eq 0 ]]; then
      st="PASS"
    else
      st="FAIL"
      echo "${tag} correctness FAIL rc=${rc}" | tee -a "$SUMMARY"
      echo -e "${tag}\t${path_label}\t${st}\t${td}\t${log}" >>"$TSV"
      return 1
    fi
  else
    st="SKIP_CORR"
    : >"$log"
  fi

  local work="$OUT/_prof_${tag}" bin
  rm -rf "$work"
  mkdir -p "$work"
  if bin="$(find_bin "$case")"; then
    (
      cd "$case" || exit 91
      export ASCEND_DEVICE_ID CANNLAB=1
      for kv in "${extra_env[@]}"; do
        # shellcheck disable=SC2163
        export "$kv"
      done
      export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${LD_LIBRARY_PATH:-}"
      # 保证 lean 用的是刚编好的 bin（SIGN_NTT 切换会重编）
      cp -f "$bin" ./ascendc_kernels_bbit
      chmod +x ./ascendc_kernels_bbit
      if [[ -f scripts/gen_data.py ]]; then
        mkdir -p input output
        python3 scripts/gen_data.py >/dev/null 2>&1 || true
      fi
      local prof_out="${work}/msprof_raw"
      mkdir -p "$prof_out"
      timeout --foreground -k 20 "$BUDGET_PROF" \
        msprof --application="./ascendc_kernels_bbit" --output="$prof_out" --export=on \
        >"${lean}/msprof.log" 2>&1
    )
    local lean_case
    lean_case="$(find "$work" -type d -name 'PROF_*' 2>/dev/null | sort | tail -1)"
    if [[ -n "${lean_case}" ]]; then
      cp -a "$lean_case" "$lean/" 2>/dev/null || true
      td="$(extract_taskdur "$lean")"
    fi
  else
    echo "${tag}: no_bin for lean" | tee -a "$SUMMARY"
  fi

  echo -e "${tag}\t${path_label}\t${st}\t${td}\t${log}" >>"$TSV"
  echo "| ${tag} | ${path_label} | ${st} | ${td} µs |" >>"$SUMMARY"
  [[ "$st" == "PASS" || "$st" == "SKIP_CORR" ]]
}

fail=0
# KeyGen：设备侧仅 Gather 向量（无 SIGN_NTT=scalar 对等开关）
run_one keygen_gm vector "$KEYGEN_CASE" KEYGEN_MEM=gm || fail=1
# Sign：向量 Wire V2
run_one sign_aiv vector "$SIGN_CASE" SIGN_NTT=aiv || fail=1
# Sign：标量 S3 对照（必须单独重编）
run_one sign_scalar scalar "$SIGN_CASE" SIGN_NTT=scalar || fail=1

{
  echo
  echo "## results.tsv"
  echo '```'
  cat "$TSV"
  echo '```'
  echo
  # 若两侧都有数字，算一下加速比
  python3 - "$TSV" >>"$SUMMARY" <<'PY' || true
import sys
rows={}
for line in open(sys.argv[1]):
    if line.startswith("probe") or not line.strip(): continue
    p,path,st,td,_=line.rstrip("\n").split("\t",4)
    rows[p]=(path,st,td)
sa=rows.get("sign_aiv"); ss=rows.get("sign_scalar")
print()
print("## Sign scalar vs vector")
if sa and ss and sa[1]=="PASS" and ss[1]=="PASS" and sa[2]!="NA" and ss[2]!="NA":
    try:
        a=float(sa[2]); s=float(ss[2])
        print(f"- sign_scalar={s:.3f} µs · sign_aiv={a:.3f} µs · speedup(scalar/aiv)={s/a:.3f}×")
    except ValueError:
        print("- unable to parse task durations")
else:
    print("- incomplete (need both PASS with numeric TD)")
print()
print(f"OUT note: KeyGen has no device scalar NTT switch (Gather-only).")
PY
  echo
  echo "OUT=${OUT}"
  echo "DSA_SCALAR_VECTOR_NPU_DONE fail=${fail} $(date -Iseconds)"
} >>"$SUMMARY"

echo "DSA_SCALAR_VECTOR_NPU_DONE fail=${fail} OUT=${OUT}"
exit "${fail}"
