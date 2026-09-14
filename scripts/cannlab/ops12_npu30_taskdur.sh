#!/usr/bin/env bash
# Ops12 ×12：编一次（复用 bin）+ RUN_ROUNDS=30 正确性 + 每算子 1× lean msprof
# 主性能口径：e2e_compute_us = Σ Task Duration（op_summary），非 host wall_sec
#
# 用法（NPU 上）：
#   bash /mnt/workspace/ops12_npu30_taskdur.sh
#   ONLY=KG16,EN16 RUN_ROUNDS=30 bash ...
set -u

ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/ops12_npu30_$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$OUT" "$OUT/lean"
ROUNDS="${RUN_ROUNDS:-30}"
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
# 30 轮正确性预算（含 verify）；单算子 lean msprof 预算
BUDGET_CASE="${BUDGET_CASE:-3600}"
BUDGET_PROF="${BUDGET_PROF:-1200}"
TIMEOUT_ROUND="${TIMEOUT_ROUND:-180}"

TSV="$OUT/results.tsv"
LIVE="$OUT/live.txt"
SUMMARY="$OUT/SUMMARY.md"
echo "$OUT" >/mnt/workspace/ops12_npu30_latest.path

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
export PATH="${ASCEND_TOOLKIT_HOME:-/home/developer/Ascend/ascend-toolkit/latest}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH}"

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

echo -e "id\talg\troute\tstatus\thang\tpass_rounds\trounds\thost_wall_s\ttask_dur_us\ttask_span_us\tn_kernels\tlog" >"$TSV"
{
  echo "# Ops12 NPU ×${ROUNDS} + Σ Task Duration"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- build: SKIP_BUILD=1（复用已有 bin = 编一次）；正确性 RUN_ROUNDS=${ROUNDS}"
  echo "- perf: 每算子 1× lean msprof；主指标 e2e_compute_us = Σ Task Duration"
  echo
} >"$SUMMARY"
: >"$LIVE"

find_bin() {
  local dir="$1" b
  for b in "${dir}/ascendc_kernels_bbit" "${dir}/out/bin/ascendc_kernels_bbit"; do
    if [[ -x "$b" ]]; then
      echo "$b"
      return 0
    fi
  done
  return 1
}

write_e2e() {
  local lean_case="$1"
  local out="${lean_case}/E2E.txt"
  python3 - "$lean_case" "$out" <<'PY'
import csv, glob, os, sys
case, out = sys.argv[1], sys.argv[2]
# 优先 op_summary（Task Duration 权威）；缺失再退 op_statistic
paths = sorted(glob.glob(os.path.join(case, "op_summary*.csv")), key=os.path.getmtime)
if not paths:
    paths = sorted(glob.glob(os.path.join(case, "op_statistic*.csv")), key=os.path.getmtime)
if not paths:
    open(out, "w", encoding="utf-8").write(
        "task_dur_us=NA\ttask_span_us=NA\tn_kernels=0\tsource=missing\n"
    )
    raise SystemExit(0)
path = paths[-1]
rows = list(csv.DictReader(open(path, newline="", encoding="utf-8", errors="replace")))

def norm(s):
    return " ".join(s.strip().lower().replace("µ", "u").replace("μ", "u").split())

def fget(r, *needles):
    for k, v in r.items():
        nk = norm(k)
        if any(n in nk for n in needles):
            try:
                return float(str(v).replace(",", "").split()[0])
            except Exception:
                return None
    return None

def name(r):
    for k, v in r.items():
        nk = norm(k)
        if nk in ("op name", "op type", "kernel name", "name") or "op name" in nk or "op type" in nk:
            return str(v).strip()
    return ""

ks = []
for r in rows:
    n = name(r)
    if not n or n.upper() == "N/A":
        continue
    low = n.lower()
    if "profiling" in low or "place_holder" in low:
        continue
    d = fget(r, "task duration", "duration(us)", "duration (us)", "total time", "avg time")
    w = fget(r, "task wait", "wait time") or 0.0
    if d is None:
        continue
    ks.append((n, d, w))
if not ks:
    open(out, "w", encoding="utf-8").write(
        f"task_dur_us=NA\ttask_span_us=NA\tn_kernels=0\tsource={path}\n"
    )
    raise SystemExit(0)
sigma = sum(d for _, d, _ in ks)
span = ks[0][1] + sum(d + w for _, d, w in ks[1:])
lines = [
    f"source={os.path.basename(path)}",
    f"E2E_COMPUTE_US={sigma:.3f}  # Σ Task Duration 主指标",
    f"E2E_SPAN_US={span:.3f}",
    f"n_kernels={len(ks)}",
    f"task_dur_us={sigma:.3f}",
    f"task_span_us={span:.3f}",
]
for i, (n, d, w) in enumerate(ks):
    lines.append(f"k{i}={n} duration_us={d:.3f} wait_us={w:.3f}")
open(out, "w", encoding="utf-8").write("\n".join(lines) + "\n")
# machine line for driver eval
open(os.path.join(case, "taskdur.env"), "w", encoding="utf-8").write(
    f"task_dur_us={sigma:.3f}\ntask_span_us={span:.3f}\nn_kernels={len(ks)}\n"
)
print(f"[taskdur] Σ={sigma:.3f} us kernels={len(ks)} src={path}")
PY
}

lean_msprof_once() {
  local id="$1" dir="$2"
  local lean_case="$OUT/lean/${id}"
  local work="$OUT/_prof_${id}"
  local bin
  rm -rf "$work" "$lean_case"
  mkdir -p "$work" "$lean_case"
  if ! bin="$(find_bin "$dir")"; then
    echo "[prof] ${id} missing binary" | tee -a "$LIVE"
    return 1
  fi
  # 保证 input 存在（不污染 30 轮 golden：用独立 gen 到 case dir，与 kem_combo 一致）
  if [[ -f "${dir}/scripts/gen_data.py" ]]; then
    (cd "$dir" && mkdir -p input output && python3 scripts/gen_data.py) \
      >"${work}/gen.log" 2>&1 || true
  fi
  local prof_out="${work}/msprof_raw"
  mkdir -p "$prof_out"
  set +e
  (
    cd "$dir"
    export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${ASCEND_TOOLKIT_HOME:-}/lib64:${LD_LIBRARY_PATH:-}"
    # 确保 cwd 下有可执行名（run.sh 也会 cp 到 ./${BIN}）
    if [[ ! -x "./ascendc_kernels_bbit" ]]; then
      cp -f "$bin" ./ascendc_kernels_bbit 2>/dev/null || true
      chmod +x ./ascendc_kernels_bbit 2>/dev/null || true
    fi
    timeout --foreground -k 20 "${BUDGET_PROF}" \
      msprof --application="./ascendc_kernels_bbit" --output="${prof_out}"
  ) >"${work}/msprof.log" 2>&1
  local rc=$?
  set -e
  if [[ "$rc" -ne 0 ]]; then
    echo "[prof] ${id} msprof rc=${rc}" | tee -a "$LIVE"
    tail -20 "${work}/msprof.log" >>"$SUMMARY" || true
    return "$rc"
  fi
  local prof_dir
  prof_dir="$(find "${prof_out}" -maxdepth 3 -type d -name 'PROF_*' 2>/dev/null | head -1)"
  if [[ -z "${prof_dir}" ]]; then
    echo "[prof] ${id} no PROF_*" | tee -a "$LIVE"
    return 1
  fi
  set +e
  timeout --foreground -k 10 300 msprof --export=on --output="${prof_dir}" >"${work}/export.log" 2>&1
  set -e
  find "${prof_dir}" -type f \( -name 'op_summary*.csv' -o -name 'op_statistic*.csv' -o -name 'task_time*.csv' \) \
    -exec cp -f {} "${lean_case}/" \;
  write_e2e "${lean_case}"
  # 丢掉大包，只留 lean CSV + E2E
  rm -rf "${prof_out}"
  echo "[prof] ${id} lean READY $(ls "${lean_case}" | tr '\n' ' ')" | tee -a "$LIVE"
  return 0
}

ONLY="${ONLY:-}"
pass_n=0
fail_n=0
hang_n=0

for row in "${ALL[@]}"; do
  IFS='|' read -r id alg route rel <<<"$row"
  [[ -n "$ONLY" && ",${ONLY}," != *",${id},"* ]] && continue
  dir="${ROOT}/${rel}"
  log="${OUT}/${id}.log"
  echo "===== ${id} begin $(date -Is) =====" | tee -a "$SUMMARY" "$LIVE"

  if ! find_bin "$dir" >/dev/null; then
    echo -e "${id}\t${alg}\t${route}\tMISS_BIN\t0\t0\t${ROUNDS}\t-\tNA\tNA\t0\t${log}" >>"$TSV"
    fail_n=$((fail_n + 1))
    echo "${id} MISS_BIN" | tee -a "$LIVE"
    continue
  fi

  # 抬门闸（DP07 等默认可能为 0）
  export ASCENDC_CASE_SUPPORTS_NPU=1

  t0=$(date +%s)
  set +e
  timeout --foreground -k 30 "${BUDGET_CASE}" \
    env ASCENDC_CASE_SUPPORTS_NPU=1 CANNLAB=1 NPU_SINGLE_CARD=1 ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
        RUN_ROUNDS="${ROUNDS}" SKIP_BUILD=1 \
    bash -lc "cd '${dir}' && bash run.sh -r npu -v '${SOC}'" \
    >"${log}" 2>&1
  rc=$?
  set -e
  t1=$(date +%s)
  wall=$((t1 - t0))

  hang=0
  status=FAIL
  pass_rounds=0
  if [[ $rc -eq 124 || $rc -eq 137 ]]; then
    status=HANG
    hang=1
    hang_n=$((hang_n + 1))
  else
    pass_rounds=$(grep -cE '\[round\].*PASS' "${log}" || true)
    if grep -q '\[SUCCESS\]' "${log}" && [[ $rc -eq 0 ]]; then
      status=PASS
      pass_n=$((pass_n + 1))
    else
      fail_n=$((fail_n + 1))
    fi
  fi

  task_us=NA
  span_us=NA
  nk=0
  if [[ "$hang" -eq 0 ]]; then
    lean_msprof_once "$id" "$dir" || true
    if [[ -f "$OUT/lean/${id}/taskdur.env" ]]; then
      # shellcheck disable=SC1090
      source "$OUT/lean/${id}/taskdur.env"
      task_us="${task_dur_us:-NA}"
      span_us="${task_span_us:-NA}"
      nk="${n_kernels:-0}"
    fi
  fi

  echo -e "${id}\t${alg}\t${route}\t${status}\t${hang}\t${pass_rounds}\t${ROUNDS}\t${wall}\t${task_us}\t${span_us}\t${nk}\t${log}" >>"$TSV"
  {
    echo "- **${id}** Alg.${alg} ${route}: **${status}** rounds=${pass_rounds}/${ROUNDS} hang=${hang} host_wall=${wall}s ΣTaskDuration=${task_us} us (span=${span_us}, kernels=${nk})"
    grep -E '\[SUCCESS\]|\[FAIL\]|\[round\].*PASS|\[build\] SKIP_BUILD|HARD PASS|max=0' "${log}" | tail -12 || true
    [[ -f "$OUT/lean/${id}/E2E.txt" ]] && cat "$OUT/lean/${id}/E2E.txt"
    echo
  } >>"$SUMMARY"
  echo "${id} ${status} rounds=${pass_rounds}/${ROUNDS} task_us=${task_us} wall=${wall}s $(date -Is)" | tee -a "$LIVE"
done

{
  echo
  echo "## Totals"
  echo "pass=${pass_n} fail=${fail_n} hang=${hang_n} rounds=${ROUNDS}"
  echo
  echo '```'
  cat "$TSV"
  echo '```'
} >>"$SUMMARY"
echo "OUT=$OUT pass=${pass_n} fail=${fail_n} hang=${hang_n}" | tee -a "$LIVE"
echo DONE >"$OUT/STATUS"
