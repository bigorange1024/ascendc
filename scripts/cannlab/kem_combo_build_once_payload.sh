#!/usr/bin/env bash
# Encrypt + Encaps 上机三联：编一次 + 连跑 N 次 + 第1轮后嵌采 lean msprof
# 默认目标：EN16/EP07（1-launch）。可用 KEM_COMBO_VARIANT=2launch 回退 EN15/EP06。
# 主性能口径：Σ Task Duration = 完整算子端到端
set -u
JOB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPORT="${JOB_DIR}/REPORT.txt"
STREAM="${JOB_DIR}/STREAM"
: >"${REPORT}"
rm -rf "${STREAM}"
mkdir -p "${STREAM}"
echo RUNNING >"${JOB_DIR}/STATUS"

export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64/common:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64:${LD_LIBRARY_PATH:-}
for f in \
  /home/developer/Ascend/ascend-toolkit/set_env.sh \
  /usr/local/Ascend/ascend-toolkit/set_env.sh \
  /home/developer/Ascend/latest/bin/setenv.bash
do
  # shellcheck disable=SC1090
  [ -f "$f" ] && { set +u; source "$f"; set +u; break; }
done
export ASCEND_DEVICE_ID="${ASCEND_DEVICE_ID:-0}"
export CANNLAB=1
export NPU_SINGLE_CARD=1
export PATH="${ASCEND_TOOLKIT_HOME:-/home/developer/Ascend/ascend-toolkit/latest}/tools/profiler/bin:${PATH}"
export CMAKE_BUILD_JOBS="${CMAKE_BUILD_JOBS:-8}"

ROOT=/mnt/workspace/ascendc
VARIANT="${KEM_COMBO_VARIANT:-1launch}"
ENC=""
EPC=""
ENC_NAME=""
EPC_NAME=""
case "${VARIANT}" in
  1launch|1)
    for cand in \
      "$ROOT/graph-tests/enc_cann_ntt/EN16-encrypt-1launch" \
      "$ROOT/graph_tests/enc_cann_ntt/EN16-encrypt-1launch"
    do
      [ -d "$cand" ] && ENC="$cand" && break
    done
    for cand in \
      "$ROOT/graph-tests/enc_cann_ntt/EP07-encaps-1launch" \
      "$ROOT/graph_tests/enc_cann_ntt/EP07-encaps-1launch"
    do
      [ -d "$cand" ] && EPC="$cand" && break
    done
    ENC_NAME="Encrypt_cann_ntt_1launch"
    EPC_NAME="Encaps_cann_ntt_1launch"
    ;;
  2launch|2)
    for cand in \
      "$ROOT/graph-tests/enc_cann_ntt/EN15-encrypt-2launch" \
      "$ROOT/graph_tests/enc_cann_ntt/EN15-encrypt-2launch"
    do
      [ -d "$cand" ] && ENC="$cand" && break
    done
    for cand in \
      "$ROOT/graph-tests/enc_cann_ntt/EP06-encaps-2launch" \
      "$ROOT/graph_tests/enc_cann_ntt/EP06-encaps-2launch"
    do
      [ -d "$cand" ] && EPC="$cand" && break
    done
    ENC_NAME="Encrypt_cann_ntt_2launch"
    EPC_NAME="Encaps_cann_ntt_2launch"
    ;;
  *)
    echo "FATAL unknown KEM_COMBO_VARIANT=${VARIANT}" | tee -a "${REPORT}"
    echo FAIL >"${JOB_DIR}/STATUS"
    exit 2
    ;;
esac

ROUNDS="${ROUNDS:-30}"
TIMEOUT_SEC="${TIMEOUT_SEC:-120}"
SOC="${SOC:-Ascend910B3}"
HB=/mnt/workspace/.agent_heartbeat
hb() { date -Iseconds >"${HB}" 2>/dev/null || true; }

log() { echo "$*" | tee -a "${REPORT}"; }
stream_note() { echo "$*" | tee -a "${STREAM}/PROGRESS.txt" | tee -a "${REPORT}"; }

if [ -z "${ENC}" ] || [ -z "${EPC}" ]; then
  log "FATAL missing case dirs ENC='${ENC}' EPC='${EPC}' variant=${VARIANT}"
  echo FAIL >"${JOB_DIR}/STATUS"
  exit 2
fi

log "===== JOB_START $(date -Iseconds) rounds=${ROUNDS} timeout=${TIMEOUT_SEC}s mode=build_once_run_n variant=${VARIANT} ====="
log "ENC=${ENC}"
log "EPC=${EPC}"
log "git=$(cd "${ROOT}" && git rev-parse --short HEAD 2>/dev/null || echo unknown) host=$(hostname) device=${ASCEND_DEVICE_ID}"
log "GATE: build once; SKIP_BUILD run ×${ROUNDS}; hang focus; nested lean prof after build; e2e=Σ Task Duration"

assert_io_gate() {
  local dir="$1" name="$2"
  local main="${dir}/main.cpp"
  [ -f "${main}" ] || { log "WARN ${name}: main.cpp missing"; return 0; }
  if grep -E 'ReadFile\("./input/(e1|e2|mu|rho|sigma|t_hat)\.bin"' "${main}" >/dev/null 2>&1; then
    log "FATAL ${name}: main still ReadFile intermediate bins"
    return 2
  fi
  log "GATE ${name}: main has no intermediate ReadFile (e1/e2/mu/rho/sigma/t_hat)"
}

write_e2e() {
  local lean_case="$1"
  local out="${lean_case}/E2E.txt"
  python3 - "$lean_case" "$out" <<'PY'
import csv, glob, os, sys
case, out = sys.argv[1], sys.argv[2]
paths = sorted(glob.glob(os.path.join(case, "op_summary*.csv")))
if not paths:
    open(out, "w", encoding="utf-8").write("no op_summary\n")
    raise SystemExit(0)
path = paths[-1]
rows = list(csv.DictReader(open(path, newline="", encoding="utf-8", errors="replace")))
ks = []
for r in rows:
    name = (r.get("Op Name") or r.get("OP Type") or "").strip()
    if not name or "PROFILING" in name.upper() or "PLACE_HOLDER" in name.upper():
        continue
    def fget(*keys):
        for k in keys:
            if k in r and str(r[k]).strip():
                try:
                    return float(str(r[k]).replace(",", "").split()[0])
                except Exception:
                    pass
        return None
    dur = fget("Task Duration(us)", "Task Duration")
    wait = fget("Task Wait Time(us)", "Task Wait Time") or 0.0
    if dur is None:
        continue
    ks.append((name, dur, wait))
lines = [f"source={os.path.basename(path)}"]
if not ks:
    lines.append("no kernels")
else:
    sigma = sum(d for _, d, _ in ks)
    span = ks[0][1] + sum(d + w for _, d, w in ks[1:])
    for i, (n, d, w) in enumerate(ks):
        lines.append(f"k{i}={n} duration_us={d:.3f} wait_us={w:.3f}")
    lines.append(f"E2E_COMPUTE_US={sigma:.3f}  # Σ Task Duration 主指标=完整算子端到端")
    lines.append(f"E2E_SPAN_US={span:.3f}      # 含 launch 间 wait")
    lines.append(f"INTER_LAUNCH_WAIT_US={sum(w for _,_,w in ks):.3f}")
open(out, "w", encoding="utf-8").write("\n".join(lines) + "\n")
PY
  stream_note "[STREAM] $(basename "${lean_case}") $(grep E2E_COMPUTE_US "${out}" 2>/dev/null | tr -d '\n' || echo 'E2E missing')"
}

find_bin() {
  local dir="$1" b
  for b in "${dir}/ascendc_kernels_bbit" "${dir}/out/bin/ascendc_kernels_bbit"; do
    [ -x "$b" ] && { echo "$b"; return 0; }
  done
  return 1
}

lean_prof() {
  local name="$1" dir="$2"
  local work="${JOB_DIR}/_prof_${name}"
  local lean_case="${STREAM}/${name}"
  rm -rf "${work}"
  mkdir -p "${work}" "${lean_case}"
  stream_note "[STREAM] ${name} lean-prof begin $(date -Iseconds)"

  local bin
  if ! bin="$(find_bin "${dir}")"; then
    log "PROF ${name} missing binary after build"
    return 1
  fi

  if [ -f "${dir}/scripts/gen_data.py" ]; then
    (cd "${dir}" && rm -rf input output && mkdir -p input output && python3 scripts/gen_data.py) \
      >"${work}/gen.log" 2>&1 || true
  fi

  local prof_out="${work}/msprof_raw"
  rm -rf "${prof_out}"
  mkdir -p "${prof_out}"
  hb
  set +e
  (
    cd "${dir}"
    export LD_LIBRARY_PATH="$(pwd)/out/lib:$(pwd)/out/lib64:${ASCEND_TOOLKIT_HOME:-}/lib64:${LD_LIBRARY_PATH:-}"
    timeout 1200 msprof --application="./$(basename "${bin}")" --output="${prof_out}"
  ) >"${work}/msprof.log" 2>&1
  local rc=$?
  set -e
  if [ "${rc}" -ne 0 ]; then
    log "PROF ${name} msprof FAIL rc=${rc}"
    tail -30 "${work}/msprof.log" >>"${REPORT}" || true
    return "${rc}"
  fi
  log "PROF ${name} msprof PASS"

  local prof_dir
  prof_dir="$(find "${prof_out}" -maxdepth 2 -type d -name 'PROF_*' 2>/dev/null | head -1)"
  if [ -z "${prof_dir}" ]; then
    log "PROF ${name} no PROF_* dir"
    return 1
  fi
  set +e
  msprof --export=on --output="${prof_dir}" >"${work}/export.log" 2>&1
  set -e
  find "${prof_dir}" -type f \( -name 'op_summary*.csv' -o -name 'op_statistic*.csv' -o -name 'task_time*.csv' \) \
    -exec cp -f {} "${lean_case}/" \;
  write_e2e "${lean_case}"
  rm -rf "${prof_out}"
  stream_note "[STREAM] ${name} lean-prof READY files=$(ls "${lean_case}" | tr '\n' ' ')"
  return 0
}

run_case() {
  local name="$1" dir="$2"
  local hang=0 pass=0 fail=0
  assert_io_gate "${dir}" "${name}" || return 2
  stream_note "===== CASE ${name} start $(date -Iseconds) ====="

  # 1) 编一次（同时完成第 1 轮正确性）；env 对齐 run.sh：SKIP_BUILD / RUN_ROUNDS
  hb
  log "----- ${name} BUILD+run#1 -----"
  set +e
  (cd "${dir}" && timeout 900 env SKIP_BUILD=0 RUN_ROUNDS=1 ASCEND_DEVICE_ID=0 CANNLAB=1 \
      bash run.sh -r npu -v "${SOC}") \
    >"${JOB_DIR}/${name}_build.log" 2>&1
  local brc=$?
  set -e
  if [ "${brc}" -ne 0 ]; then
    stream_note "REPORT: ${name} BUILD_FAIL rc=${brc}"
    tail -50 "${JOB_DIR}/${name}_build.log" | tee -a "${REPORT}" || true
    echo "pass=0 hang=0 fail=1" >"${STREAM}/${name}_summary.txt"
    return "${brc}"
  fi
  pass=$((pass + 1))
  stream_note "REPORT: ${name} PASS round=1/${ROUNDS} (build+correctness+alive)"

  lean_prof "${name}" "${dir}" || log "WARN ${name} lean-prof soft-fail (hang campaign continues)"

  # 2) 其余轮次：SKIP_BUILD=1
  local i
  for i in $(seq 2 "${ROUNDS}"); do
    hb
    log "----- ${name} run ${i}/${ROUNDS} SKIP_BUILD=1 -----"
    local t0 t1 wall rc
    t0=$(date +%s)
    set +e
    (cd "${dir}" && timeout "${TIMEOUT_SEC}" env SKIP_BUILD=1 RUN_ROUNDS=1 ASCEND_DEVICE_ID=0 CANNLAB=1 \
        bash run.sh -r npu -v "${SOC}") \
      >"${JOB_DIR}/${name}_r${i}.log" 2>&1
    rc=$?
    set -e
    t1=$(date +%s)
    wall=$((t1 - t0))
    if [ "${rc}" -eq 124 ]; then
      hang=$((hang + 1))
      stream_note "REPORT: ${name} HANG timeout124 round=${i} wall=${wall}s"
      echo "pass=${pass} hang=${hang} fail=${fail}" >"${STREAM}/${name}_summary.txt"
      return 124
    elif [ "${rc}" -ne 0 ]; then
      fail=$((fail + 1))
      stream_note "REPORT: ${name} FAIL rc=${rc} round=${i} wall=${wall}s"
      tail -40 "${JOB_DIR}/${name}_r${i}.log" | tee -a "${REPORT}" || true
      echo "pass=${pass} hang=${hang} fail=${fail}" >"${STREAM}/${name}_summary.txt"
      return "${rc}"
    else
      pass=$((pass + 1))
      stream_note "REPORT: ${name} PASS round=${i}/${ROUNDS} wall=${wall}s (SKIP_BUILD correctness+alive)"
    fi
  done

  stream_note "===== CASE ${name} done pass=${pass} hang=${hang} fail=${fail} (build_once) ====="
  echo "${hang}" >"${STREAM}/${name}_hangs.txt"
  echo "pass=${pass} hang=${hang} fail=${fail}" >"${STREAM}/${name}_summary.txt"
  return 0
}

hb
run_case "${ENC_NAME}" "${ENC}"
ec1=$?
hb
run_case "${EPC_NAME}" "${EPC}"
ec2=$?

stream_note "===== SUMMARY ${ENC_NAME}_ec=${ec1} ${EPC_NAME}_ec=${ec2} variant=${VARIANT} $(date -Iseconds) ====="
{
  echo "Encrypt_name=${ENC_NAME}"
  echo "Encaps_name=${EPC_NAME}"
  echo "Encrypt_ec=${ec1}"
  echo "Encaps_ec=${ec2}"
  echo "mode=build_once_run_n"
  echo "variant=${VARIANT}"
} >"${STREAM}/FINAL.txt"
log "===== JOB_END $(date -Iseconds) ====="
if [ "${ec1}" -ne 0 ] || [ "${ec2}" -ne 0 ]; then
  echo FAIL >"${JOB_DIR}/STATUS"
  exit 1
fi
echo DONE >"${JOB_DIR}/STATUS"
exit 0
