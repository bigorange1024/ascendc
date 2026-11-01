#!/usr/bin/env bash
# stable Ops12 512/768 ×24（examples/stable）：每算子编 1 次 + 正确性最多 10 轮（SKIP_BUILD）+ 1× lean msprof
# 主性能口径：T_io（非 profiler；input 已在 NPU → 标准输出 Host 可读；与 F205 对齐）
# 次指标：e2e_compute_us = Σ Task Duration（op_summary；设备分解）
# 本轮：正确性×10（采 T_io）+ lean msprof；KEM roundtrip 另开
#
# 用法（NPU 上）：
#   bash /mnt/workspace/ascendc/scripts/cannlab/stable_ops12_512_768_npu_taskdur.sh
#   ONLY=enc-cube,enc-aiv RUN_ROUNDS=10 bash ...
set -u

ROOT="${ROOT:-/mnt/workspace/ascendc}"
OUT="${OUT:-/mnt/workspace/stable_ops12_512_768_npu_$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$OUT" "$OUT/lean"
ROUNDS="${RUN_ROUNDS:-10}"
if [[ "${ROUNDS}" -gt 10 ]]; then
  echo "[warn] RUN_ROUNDS=${ROUNDS} >10 → clamp 10（卡时紧）" >&2
  ROUNDS=10
fi
SOC="${SOC_VERSION:-Ascend910B3}"
ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
BUDGET_BUILD="${BUDGET_BUILD:-900}"
BUDGET_CASE="${BUDGET_CASE:-2400}"
BUDGET_PROF="${BUDGET_PROF:-900}"
TIMEOUT_ROUND="${TIMEOUT_ROUND:-180}"

TSV="$OUT/results.tsv"
LIVE="$OUT/live.txt"
SUMMARY="$OUT/SUMMARY.md"
echo "$OUT" >/mnt/workspace/stable_ops12_512_768_npu_latest.path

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
set +e  # 单算子 FAIL 不终止整矩阵（env.sh 可能打开 -e）
export PATH="${ASCEND_TOOLKIT_HOME:-/home/developer/Ascend/ascend-toolkit/latest}/tools/profiler/bin:${ASCEND_HOME_PATH:-}/tools/profiler/bin:${PATH}"

bash "${ROOT}/scripts/ensure_host_arch_liboqs_refs.sh" || {
  echo "[stable_ops12_512_768] FATAL: liboqs ref arch ensure failed" >&2
  exit 2
}

# id|alg|route|relpath
ALL=(
  "512-kg-cube|13|cube|examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-pke-keygen-cube-ntt-k2"
  "512-enc-cube|14|cube|examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-pke-encrypt-cube-ntt-k2"
  "512-dec-cube|15|cube|examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-pke-decrypt-cube-ntt-k2"
  "512-kk-cube|16|cube|examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k2"
  "512-ep-cube|17|cube|examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k2"
  "512-dp-cube|18|cube|examples/stable/ml-kem/ml-kem-512/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k2"
  "512-kg-aiv|13|aiv|examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-pke-keygen-aiv-ntt-k2"
  "512-enc-aiv|14|aiv|examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-pke-encrypt-aiv-ntt-k2"
  "512-dec-aiv|15|aiv|examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-pke-decrypt-aiv-ntt-k2"
  "512-kk-aiv|16|aiv|examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k2"
  "512-ep-aiv|17|aiv|examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k2"
  "512-dp-aiv|18|aiv|examples/stable/ml-kem/ml-kem-512/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k2"
  "768-kg-cube|13|cube|examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-keygen-cube-ntt-k3"
  "768-enc-cube|14|cube|examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-encrypt-cube-ntt-k3"
  "768-dec-cube|15|cube|examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-decrypt-cube-ntt-k3"
  "768-kk-cube|16|cube|examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-keygen-cube-ntt-k3"
  "768-ep-cube|17|cube|examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-encaps-cube-ntt-k3"
  "768-dp-cube|18|cube|examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-kem-decaps-cube-ntt-k3"
  "768-kg-aiv|13|aiv|examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-pke-keygen-aiv-ntt-k3"
  "768-enc-aiv|14|aiv|examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-pke-encrypt-aiv-ntt-k3"
  "768-dec-aiv|15|aiv|examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-pke-decrypt-aiv-ntt-k3"
  "768-kk-aiv|16|aiv|examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-keygen-aiv-ntt-k3"
  "768-ep-aiv|17|aiv|examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-encaps-aiv-ntt-k3"
  "768-dp-aiv|18|aiv|examples/stable/ml-kem/ml-kem-768/aiv-ntt/stable-fips203-mlkem-kem-decaps-aiv-ntt-k3"
)

echo -e "id\talg\troute\tstatus\thang\tpass_rounds\trounds\thost_wall_s\ttio_us\tlaunches\ttask_dur_us\ttask_span_us\tn_kernels\tlog" >"$TSV"
{
  echo "# stable Ops12 512/768 NPU ×${ROUNDS} · 主口径 T_io + 次指标 ΣTD"
  echo "- stamp: $(basename "$OUT")"
  echo "- SOC=${SOC} ASCEND_DEVICE_ID=${ASCEND_DEVICE_ID}"
  echo "- policy: **build once** then SKIP_BUILD; correctness RUN_ROUNDS≤10；**no roundtrip this driver**"
  echo "- perf: **主=T_io**（正确性日志最后一条 \`[T_io]\`，非 profiler）；次=lean msprof Σ Task Duration"
  echo "- git: $(cd "${ROOT}" && git rev-parse --short HEAD 2>/dev/null || echo unknown) $(cd "${ROOT}" && git branch --show-current 2>/dev/null || true)"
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
    f"E2E_COMPUTE_US={sigma:.3f}  # Σ Task Duration（次指标；主口径=T_io）",
    f"E2E_SPAN_US={span:.3f}",
    f"n_kernels={len(ks)}",
    f"task_dur_us={sigma:.3f}",
    f"task_span_us={span:.3f}",
]
for i, (n, d, w) in enumerate(ks):
    lines.append(f"k{i}={n} duration_us={d:.3f} wait_us={w:.3f}")
open(out, "w", encoding="utf-8").write("\n".join(lines) + "\n")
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
    if [[ ! -x "./ascendc_kernels_bbit" ]]; then
      cp -f "$bin" ./ascendc_kernels_bbit 2>/dev/null || true
      chmod +x ./ascendc_kernels_bbit 2>/dev/null || true
    fi
    timeout --foreground -k 20 "${BUDGET_PROF}" \
      msprof --application="./ascendc_kernels_bbit" --output="${prof_out}"
  ) >"${work}/msprof.log" 2>&1
  local rc=$?
  set +e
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
  set +e
  find "${prof_dir}" -type f \( -name 'op_summary*.csv' -o -name 'op_statistic*.csv' -o -name 'task_time*.csv' \) \
    -exec cp -f {} "${lean_case}/" \;
  write_e2e "${lean_case}"
  rm -rf "${prof_out}"
  echo "[prof] ${id} lean READY $(ls "${lean_case}" | tr '\n' ' ')" | tee -a "$LIVE"
  return 0
}

build_once() {
  local id="$1" dir="$2" log="$3"
  echo "[build] ${id} SKIP_BUILD=0 RUN_ROUNDS=1" | tee -a "$LIVE"
  set +e
  timeout --foreground -k 30 "${BUDGET_BUILD}" \
    env ASCENDC_CASE_SUPPORTS_NPU=1 CANNLAB=1 NPU_SINGLE_CARD=1 ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
        RUN_ROUNDS=1 SKIP_BUILD=0 CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}" \
    bash -lc "cd '${dir}' && bash run.sh -r npu -v '${SOC}'" \
    >"${log}.build" 2>&1
  local rc=$?
  set +e
  cat "${log}.build" >>"${log}"
  if [[ $rc -eq 124 || $rc -eq 137 ]]; then
    echo "[build] ${id} HANG/TIMEOUT rc=${rc}" | tee -a "$LIVE"
    return 124
  fi
  if [[ $rc -ne 0 ]] || ! grep -q '\[SUCCESS\]' "${log}.build"; then
    echo "[build] ${id} FAIL rc=${rc}" | tee -a "$LIVE"
    return 1
  fi
  if ! find_bin "$dir" >/dev/null; then
    echo "[build] ${id} SUCCESS but missing binary" | tee -a "$LIVE"
    return 1
  fi
  echo "[build] ${id} OK" | tee -a "$LIVE"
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
  : >"${log}"
  echo "===== ${id} begin $(date -Is) =====" | tee -a "$SUMMARY" "$LIVE"

  if [[ ! -d "$dir" ]]; then
    echo -e "${id}\t${alg}\t${route}\tMISS_DIR\t0\t0\t${ROUNDS}\t-\tNA\tNA\t0\t${log}" >>"$TSV"
    fail_n=$((fail_n + 1))
    echo "${id} MISS_DIR ${dir}" | tee -a "$LIVE"
    continue
  fi

  export ASCENDC_CASE_SUPPORTS_NPU=1
  t0=$(date +%s)
  hang=0
  status=FAIL
  pass_rounds=0

  # 1) 编一次（含第 1 轮正确性）
  set +e
  build_once "$id" "$dir" "$log"
  brc=$?
  # 单算子失败不终止整矩阵（仅 hang 才 break）
  if [[ $brc -eq 124 ]]; then
    hang=1
    status=HANG
    hang_n=$((hang_n + 1))
  elif [[ $brc -ne 0 ]]; then
    fail_n=$((fail_n + 1))
    status=FAIL
  else
    pass_rounds=1
    # 2) 其余轮：SKIP_BUILD=1，一次 RUN_ROUNDS=ROUNDS-1
    rest=$((ROUNDS - 1))
    if [[ "$rest" -gt 0 ]]; then
      echo "[run] ${id} SKIP_BUILD=1 RUN_ROUNDS=${rest}" | tee -a "$LIVE"
      set +e
      timeout --foreground -k 30 "${BUDGET_CASE}" \
        env ASCENDC_CASE_SUPPORTS_NPU=1 CANNLAB=1 NPU_SINGLE_CARD=1 ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID}" \
            RUN_ROUNDS="${rest}" SKIP_BUILD=1 \
        bash -lc "cd '${dir}' && bash run.sh -r npu -v '${SOC}'" \
        >"${log}.run" 2>&1
      rrc=$?
      set +e
      cat "${log}.run" >>"${log}"
      if [[ $rrc -eq 124 || $rrc -eq 137 ]]; then
        hang=1
        status=HANG
        hang_n=$((hang_n + 1))
      elif [[ $rrc -eq 0 ]] && grep -q '\[SUCCESS\]' "${log}.run"; then
        extra=$(grep -cE '\[round\].*PASS' "${log}.run" || true)
        pass_rounds=$((pass_rounds + extra))
        status=PASS
        pass_n=$((pass_n + 1))
      else
        extra=$(grep -cE '\[round\].*PASS' "${log}.run" || true)
        pass_rounds=$((pass_rounds + extra))
        fail_n=$((fail_n + 1))
        status=FAIL
      fi
    else
      status=PASS
      pass_n=$((pass_n + 1))
    fi
  fi

  t1=$(date +%s)
  wall=$((t1 - t0))

  tio_us=NA
  launches=NA
  task_us=NA
  span_us=NA
  nk=0
  if [[ -f "${log}" ]]; then
    read -r tio_us launches _ninst tpipe < <(python3 "${ROOT}/scripts/cannlab/parse_tio_from_log.py" "${log}") || true
  fi
  if [[ "$hang" -eq 0 && "$status" == "PASS" ]]; then
    lean_msprof_once "$id" "$dir" || true
    if [[ -f "$OUT/lean/${id}/taskdur.env" ]]; then
      # shellcheck disable=SC1090
      source "$OUT/lean/${id}/taskdur.env"
      task_us="${task_dur_us:-NA}"
      span_us="${task_span_us:-NA}"
      nk="${n_kernels:-0}"
    fi
  fi

  echo -e "${id}\t${alg}\t${route}\t${status}\t${hang}\t${pass_rounds}\t${ROUNDS}\t${wall}\t${tio_us}\t${launches}\t${task_us}\t${span_us}\t${nk}\t${log}" >>"$TSV"
  {
    echo "- **${id}** Alg.${alg} ${route}: **${status}** rounds=${pass_rounds}/${ROUNDS} hang=${hang} **T_io=${tio_us} us** launches=${launches} ΣTD=${task_us} us (span=${span_us}, kernels=${nk}) host_wall=${wall}s"
    grep -E '\[T_io\]|\[SUCCESS\]|\[FAIL\]|\[round\].*PASS|\[build\] SKIP_BUILD|HARD PASS|max=0|PASS c' "${log}" | tail -20 || true
    [[ -f "$OUT/lean/${id}/E2E.txt" ]] && cat "$OUT/lean/${id}/E2E.txt"
    echo
  } >>"$SUMMARY"
  echo "${id} ${status} rounds=${pass_rounds}/${ROUNDS} T_io=${tio_us} ΣTD=${task_us} wall=${wall}s $(date -Is)" | tee -a "$LIVE"

  # 卡死则停后续，避免空烧卡时
  if [[ "$hang" -eq 1 ]]; then
    echo "[STOP] hang on ${id}; abort remaining cases" | tee -a "$LIVE" "$SUMMARY"
    break
  fi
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

echo "DONE pass=${pass_n} fail=${fail_n} hang=${hang_n} OUT=${OUT}" | tee -a "$LIVE"
echo "$OUT"
