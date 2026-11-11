#!/usr/bin/env bash
# sync_then_run_from_agent.sh — 开机一键：探测 → bundle sync → 立刻提交 NPU 作业
#
# 用户钉死（2026-09-25 / 2026-10-08）：
#   - CANNLab **无** GitHub 凭据 → **禁止** git pull / fetch
#   - **禁止**启动后几十分钟反复纠结连接；ssh_try≤2，不通立刻退出
#   - 通了就 sync_repo_via_bundle → 马上交测
#   - 默认：① ML-DSA-87 stable/incubating MULTI_INST → ② ML-KEM 满核（512+768+1024）
#   - **测完禁止**挂 `agent_link_keepalive`；任务内心跳仅在 remote_job 包内、结束后即杀
#   - 旧 probe-f204 / graph-tests / WireV2 A/B JOB 已删（v1.0 后主线清理）
#
# 用法（Cursor 侧，CANNLab 已 bootstrap）：
#   bash scripts/cannlab/sync_then_run_from_agent.sh              # 默认 dsa-then-kem
#   bash scripts/cannlab/sync_then_run_from_agent.sh dsa-mi       # 仅 DSA MULTI_INST
#   bash scripts/cannlab/sync_then_run_from_agent.sh dsa-shard    # 多核单用例分片 T_io
#   bash scripts/cannlab/sync_then_run_from_agent.sh remasure-910b3  # F203/F204 作废清单重测（须 910B3）
#   bash scripts/cannlab/sync_then_run_from_agent.sh dsa-cube-sv     # Cube Sign/Verify ExpandA 后 §5/§6 重测
#   bash scripts/cannlab/sync_then_run_from_agent.sh fullchip
#   bash scripts/cannlab/sync_then_run_from_agent.sh fullchip-ae-cube
#   SKIP_SYNC=1 POLL=0 bash ...
#
# 成功判据：SUBMITTED +（POLL=1）FINAL STATUS=DONE|FAIL；末尾打印 NO_KEEPALIVE
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib_ssh.sh
source "${SCRIPT_DIR}/lib_ssh.sh"

REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
ART="${ART:-/opt/cursor/artifacts}"
mkdir -p "${ART}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
LOG="${ART}/cannlab_sync_then_run_${STAMP}.log"
STATE_FILE="${STATE_FILE:-/tmp/cannlab_sync_then_run.state}"
POLL="${POLL:-1}"
POLL_MAX_SEC="${POLL_MAX_SEC:-10800}"
SKIP_SYNC="${SKIP_SYNC:-0}"
# 默认：先 DSA KeyGen，再 KEM 满核（用户 2026-09-25）
JOB="${1:-${JOB:-dsa-then-kem}}"

exec > >(tee -a "${LOG}") 2>&1

echo "[sync-then-run] stamp=${STAMP} job=${JOB} skip_sync=${SKIP_SYNC}"
echo "[sync-then-run] 铁律: 禁 pull · ssh≤2 · ①DSA MI→②KEM满核512+768+1024 · 测完禁 keepalive"

kill_keepalive_remote() {
  # 测完 / 失败收尾：杀掉空转心跳；禁止再启 agent_link_keepalive
  cannlab_ssh_try 'bash -s' <<'EOF' || true
set +e
pkill -f 'agent_link_keepalive' 2>/dev/null
# 勿杀 remote_job 任务内心跳（wrapper 已在 DONE 时 kill）；此处只清独立 keepalive
echo "NO_KEEPALIVE leftover_keepalive_pids=$(pgrep -af agent_link_keepalive || echo none)"
EOF
}

# --- 1) 连通：最多 2 次，不通立刻退出 ---
t0=$(date +%s)
cannlab_pick_host || true
if ! cannlab_ssh_try 'test -d /mnt/workspace/ascendc && echo CONNECTED'; then
  echo "[sync-then-run] VERDICT=DISCONNECTED elapsed=$(( $(date +%s) - t0 ))s"
  echo "[sync-then-run] 请用户：控制台开机 → WebIDE 跑 agent_bootstrap.sh → 再说一声"
  echo "[sync-then-run] 禁止在此空等重连；禁止挂 keepalive 干等。"
  exit 2
fi
echo "[sync-then-run] CONNECTED host=${SSH_HOST} probe_sec=$(( $(date +%s) - t0 ))"

# --- 2) tip 同步：bundle，永不 git pull ---
if [[ "${SKIP_SYNC}" != "1" ]]; then
  echo "[sync-then-run] sync_repo_via_bundle (替代 git pull)"
  bash "${SCRIPT_DIR}/sync_repo_via_bundle.sh"
else
  echo "[sync-then-run] SKIP_SYNC=1 — 跳过 bundle"
fi

# --- 3) 立刻提交远端作业（remote_job：仅任务内心跳） ---
JOB_NAME="str_${JOB}"
PAYLOAD="$(mktemp)"
case "${JOB}" in
  dsa-then-kem|pipeline|default)
    JOB_NAME="str_dsa_then_kem"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
# ① ML-DSA-87 stable/incubating MULTI_INST → ② ML-KEM 满核 512+768+1024 → 禁挂 keepalive
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc ASCEND_DEVICE_ID=0 CANNLAB=1
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64/common:${LD_LIBRARY_PATH:-}
set +u
source /home/developer/Ascend/ascend-toolkit/set_env.sh 2>/dev/null || true
set -u

echo "===== PHASE1 DSA MULTI_INST $(date -Iseconds) ====="
export FULLCHIP_N="${FULLCHIP_N:-40}"
export NS="${NS:-1 ${FULLCHIP_N}}"
chmod +x scripts/cannlab/dsa87_stable_incubating_multi_inst_npu.sh
bash scripts/cannlab/dsa87_stable_incubating_multi_inst_npu.sh
rc1=$?
echo "DSA87_MI_NPU_DONE rc=${rc1}"

echo "===== PHASE2 KEM fullchip × 512+768+1024 $(date -Iseconds) ====="
export OPS="${OPS:-keygen encaps decaps}"
export PARAMS="${PARAMS:-512 768 1024}"
export ROUTES_KEYGEN="${ROUTES_KEYGEN:-aiv cube}"
export ROUTES_AE="${ROUTES_AE:-aiv cube}"
export NS_AIV="${NS_AIV:-1 2 40}"
export NS_CUBE="${NS_CUBE:-1 2 20}"
chmod +x scripts/cannlab/kem_fullchip_all_params_taskdur.sh \
  scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh
bash scripts/cannlab/kem_fullchip_all_params_taskdur.sh
rc2=$?
echo "FULLCHIP_ALL_DONE rc=${rc2} OPS=${OPS}"

pkill -f 'agent_link_keepalive' 2>/dev/null || true
echo "NO_KEEPALIVE after_tests=$(date -Iseconds)"

if [[ ${rc1} -ne 0 || ${rc2} -ne 0 ]]; then
  exit 1
fi
exit 0
PL
    ;;
  dsa-mi|dsa_mi|dsa-stable|mldsa-mi)
    JOB_NAME="str_dsa_mi"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
# ML-DSA-87 incubating+stable · MULTI_INST=1 与满核(≤40) · 禁挂 keepalive
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc ASCEND_DEVICE_ID=0 CANNLAB=1
export FULLCHIP_N="${FULLCHIP_N:-40}"
export NS="${NS:-1 ${FULLCHIP_N}}"
chmod +x scripts/cannlab/dsa87_stable_incubating_multi_inst_npu.sh
bash scripts/cannlab/dsa87_stable_incubating_multi_inst_npu.sh
rc=$?
pkill -f 'agent_link_keepalive' 2>/dev/null || true
echo "DSA87_MI_NPU_DONE rc=${rc} NS=${NS}"
echo "NO_KEEPALIVE"
exit "${rc}"
PL
    ;;
  dsa-shard|mldsa-shard|shard-si)
    JOB_NAME="str_dsa_shard_si"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
# ML-DSA 多核单用例分片 · 44/65/87 × KG/Sign/Ver · 主口径 T_pipe
# 默认 SHARD_TREE=stable（aiv-ntt-shard）；incubating 对照：SHARD_TREE=incubating
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc ASCEND_DEVICE_ID=0 CANNLAB=1
export SOC_VERSION="${SOC_VERSION:-Ascend910B3}"
export SHARD_TREE="${SHARD_TREE:-stable}"
export PS_LIST="${PS_LIST:-44 65 87}"
export OPS="${OPS:-keygen sign verify}"
export NS_SHARD="${NS_SHARD:-16}"
export RUN_BASELINE="${RUN_BASELINE:-1}"
export PRIORITY="${PRIORITY:-keygen-first}"
echo "DSA_SHARD_SI payload SHARD_TREE=${SHARD_TREE} SOC=${SOC_VERSION}"
# 预检：stable 树须已 rsync；缺目录则立刻失败（避免跑完才发现 MISSING）
if [[ "${SHARD_TREE}" == "stable" ]]; then
  miss=0
  for ps in ${PS_LIST}; do
    for leaf in \
      "examples/stable/ml-dsa/ml-dsa-${ps}/aiv-ntt-shard/stable-fips204-mldsa-keygen-aiv-ntt-${ps}-row-shard" \
      "examples/stable/ml-dsa/ml-dsa-${ps}/aiv-ntt-shard/stable-fips204-mldsa-sign-aiv-ntt-${ps}-a-shard" \
      "examples/stable/ml-dsa/ml-dsa-${ps}/aiv-ntt-shard/stable-fips204-mldsa-verify-aiv-ntt-${ps}-a-shard"
    do
      if [[ ! -d "${ROOT}/${leaf}" ]]; then
        echo "[FAIL] missing stable shard dir: ${leaf}" >&2
        miss=1
      fi
    done
  done
  if [[ "${miss}" -ne 0 ]]; then
    echo "[FAIL] stable aiv-ntt-shard 树未同步；须在 Cursor 侧 rsync 后再跑" >&2
    exit 5
  fi
  echo "[ok] stable aiv-ntt-shard dirs present for PS_LIST=${PS_LIST}"
fi
chmod +x scripts/cannlab/mldsa_shard_single_inst_npu.sh \
  scripts/hidevlab/mldsa_shard_single_inst_npu.sh
bash scripts/cannlab/mldsa_shard_single_inst_npu.sh
rc=$?
pkill -f 'agent_link_keepalive' 2>/dev/null || true
echo "DSA_SHARD_SI_NPU_DONE rc=${rc} SHARD_TREE=${SHARD_TREE} PS_LIST=${PS_LIST} OPS=${OPS} NS_SHARD=${NS_SHARD}"
echo "NO_KEEPALIVE"
exit "${rc}"
PL
    ;;
  fullchip)
    JOB_NAME="str_kem_fullchip"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
# KEM 全家桶：KeyGen/Encaps/Decaps × aiv+cube × 512/768/1024
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc ASCEND_DEVICE_ID=0 CANNLAB=1
export OPS="${OPS:-keygen encaps decaps}"
export PARAMS="${PARAMS:-512 768 1024}"
export ROUTES_KEYGEN="${ROUTES_KEYGEN:-aiv cube}"
export ROUTES_AE="${ROUTES_AE:-aiv cube}"
export NS_AIV="${NS_AIV:-1 2 40}"
export NS_CUBE="${NS_CUBE:-1 2 20}"
chmod +x scripts/cannlab/kem_fullchip_all_params_taskdur.sh \
  scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh
bash scripts/cannlab/kem_fullchip_all_params_taskdur.sh
rc=$?
pkill -f 'agent_link_keepalive' 2>/dev/null || true
echo "FULLCHIP_ALL_DONE rc=${rc} OPS=${OPS} PARAMS=${PARAMS}"
echo "NO_KEEPALIVE"
exit "${rc}"
PL
    ;;
  fullchip-ae-cube|ae-cube)
    JOB_NAME="str_kem_ae_cube"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
# 仅 Encaps+Decaps · cube 满核（aiv 已测过时可省卡时）
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc ASCEND_DEVICE_ID=0 CANNLAB=1
export OPS="${OPS:-encaps decaps}"
export PARAMS="${PARAMS:-512 768 1024}"
export ROUTES_KEYGEN="${ROUTES_KEYGEN:-cube}"
export ROUTES_AE="${ROUTES_AE:-cube}"
export NS_AIV="${NS_AIV:-1 2 40}"
export NS_CUBE="${NS_CUBE:-1 2 20}"
chmod +x scripts/cannlab/kem_fullchip_all_params_taskdur.sh \
  scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh
bash scripts/cannlab/kem_fullchip_all_params_taskdur.sh
rc=$?
pkill -f 'agent_link_keepalive' 2>/dev/null || true
echo "FULLCHIP_AE_CUBE_DONE rc=${rc}"
echo "NO_KEEPALIVE"
exit "${rc}"
PL
    ;;
  remasure-910b3|remeasure|f203204-remeasure)
    JOB_NAME="str_remeasure_910b3"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
# 2026-11-01 作废清单 · Ascend910B3 全量重测（DSA shard / KEM Â / Cube KG lean）
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc
export SOC_VERSION=Ascend910B3 ASCEND_DEVICE_ID=0 CANNLAB=1
export STEPS="${STEPS:-A B C D E}"
export OUT_ROOT="${OUT_ROOT:-/mnt/workspace/remeasure_910b3_$(date -u +%Y%m%dT%H%M%SZ)}"
chmod +x scripts/hidevlab/remeasure_f203204_shard_910b3.sh \
  scripts/hidevlab/mldsa_shard_single_inst_npu.sh \
  scripts/hidevlab/mlkem_ashard_npu_tpipe_lean.sh \
  scripts/hidevlab/mlkem_ashard_npu_tio.sh \
  scripts/cannlab/mldsa_shard_single_inst_npu.sh \
  scripts/cannlab/kem_param_fullchip_multi_inst_taskdur.sh
bash scripts/hidevlab/remeasure_f203204_shard_910b3.sh
rc=$?
pkill -f 'agent_link_keepalive' 2>/dev/null || true
echo "REMEASURE_910B3_DONE rc=${rc} OUT_ROOT=${OUT_ROOT} STEPS=${STEPS}"
echo "NO_KEEPALIVE"
exit "${rc}"
PL
    ;;
  dsa-cube-sv|cube-sv|dsa-cube-sign-verify)
    JOB_NAME="str_dsa_cube_sv"
    cat >"${PAYLOAD}" <<'PL'
#!/usr/bin/env bash
# Cube Sign/Verify · device ExpandA 后 910B3 正确性+§5/§6 性能重测（不含 KeyGen/AIV）
set -uo pipefail
cd /mnt/workspace/ascendc
export ROOT=/mnt/workspace/ascendc
export SOC_VERSION=Ascend910B3 ASCEND_DEVICE_ID=0 CANNLAB=1
export PS_LIST="${PS_LIST:-44 65 87}"
export OPS="${OPS:-sign verify}"
export NS_CUBE="${NS_CUBE:-1 20}"
export FULLCHIP_N="${FULLCHIP_N:-20}"
export OUT_ROOT="${OUT_ROOT:-/mnt/workspace/mldsa_cube_sv_remeasure_$(date -u +%Y%m%dT%H%M%SZ)}"
chmod +x scripts/cannlab/mldsa_cube_sign_verify_remeasure_910b3.sh \
  scripts/hidevlab/mldsa_stable_cube_fullchip_taskdur.sh \
  scripts/cannlab/parse_tio_from_log.py
bash scripts/cannlab/mldsa_cube_sign_verify_remeasure_910b3.sh
rc=$?
pkill -f 'agent_link_keepalive' 2>/dev/null || true
echo "DSA_CUBE_SV_REMEASURE_DONE rc=${rc} OUT_ROOT=${OUT_ROOT}"
echo "NO_KEEPALIVE"
exit "${rc}"
PL
    ;;
  *)
    echo "[sync-then-run] unknown JOB=${JOB} (dsa-then-kem|dsa-mi|dsa-shard|remeasure-910b3|dsa-cube-sv|fullchip|fullchip-ae-cube)" >&2
    rm -f "${PAYLOAD}"
    exit 3
    ;;
esac

echo "[sync-then-run] submit remote_job name=${JOB_NAME} (禁独立 keepalive)"
STATE_FILE="${STATE_FILE}" bash "${SCRIPT_DIR}/remote_job.sh" submit --name "${JOB_NAME}" -- "${PAYLOAD}"
rm -f "${PAYLOAD}"

JOB_DIR="$(head -1 "${STATE_FILE}" 2>/dev/null || true)"
echo "[sync-then-run] SUBMITTED job_dir=${JOB_DIR} host=${SSH_HOST} log=${LOG}"
echo "[sync-then-run] tip=$(git -C "${REPO_ROOT}" rev-parse --short HEAD)"

if [[ "${POLL}" != "1" ]]; then
  echo "[sync-then-run] POLL=0 — 用: STATE_FILE=${STATE_FILE} bash scripts/cannlab/remote_job.sh poll"
  echo "[sync-then-run] 提醒：测完勿挂 agent_link_keepalive"
  exit 0
fi

# --- 4) 短连 poll；结束后杀 keepalive ---
echo "[sync-then-run] poll until DONE (max ${POLL_MAX_SEC}s)"
deadline=$(( $(date +%s) + POLL_MAX_SEC ))
while true; do
  now=$(date +%s)
  if (( now > deadline )); then
    echo "[sync-then-run] POLL_TIMEOUT ${POLL_MAX_SEC}s"
    STATE_FILE="${STATE_FILE}" bash "${SCRIPT_DIR}/remote_job.sh" status || true
    kill_keepalive_remote
    exit 4
  fi
  out="$(STATE_FILE="${STATE_FILE}" bash "${SCRIPT_DIR}/remote_job.sh" status 2>&1 || true)"
  echo "[poll $(date -u +%H:%M:%SZ)] ${out}" | tee -a "${ART}/cannlab_sync_then_run_poll_${STAMP}.log"
  if echo "${out}" | grep -qE 'STATUS=(DONE|FAIL|ERROR)'; then
    STATE_FILE="${STATE_FILE}" bash "${SCRIPT_DIR}/remote_job.sh" fetch || true
    kill_keepalive_remote
    echo "[sync-then-run] FINAL ${out}"
    echo "[sync-then-run] 测完：未挂 keepalive；空闲交给 watchdog/控制台关机"
    exit 0
  fi
  if echo "${out}" | grep -q 'VERDICT=DISCONNECTED'; then
    echo "[sync-then-run] lost SSH during poll — 禁止空等/挂 keepalive" >&2
    exit 2
  fi
  sleep 30
done
