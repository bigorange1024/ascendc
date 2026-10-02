#!/usr/bin/env bash
# incubating_mldsa_liboqs_roundtrip.sh — incubating ML-DSA 三件套 ↔ liboqs
#
# 流程（每一 trial 独立抽随机，除非给了 DSA_SEED_HEX / DSA_MSG_HEX / DSA_RND_HEX——仅首轮定点）：
#   0. liboqs_mldsa_fixture.py --random --param $MLDSA_PARAM
#   1. AscendC KeyGen(seed)  → pk/sk 对拍
#   2. AscendC Sign(sk,msg,rnd) → sig 对拍
#   3. AscendC Verify accept(pk,sig,msg) → ok=0
#   4. AscendC Verify reject(pk,sig_bad,msg) → ok=1
#
# Usage：
#   bash scripts/incubating_mldsa_liboqs_roundtrip.sh
#   MLDSA_PARAM=44 CPU_TRIALS=1 SIM_TRIALS=0 bash scripts/incubating_mldsa_liboqs_roundtrip.sh
#   MLDSA_PARAM=65,87 同理；也可 MLDSA_PARAMS="44 65 87" 连跑
#
# 环境：SOC_VERSION / SKIP_CPU / SKIP_SIM / SKIP_NPU / CPU_TRIALS / SIM_TRIALS / NPU_TRIALS
#       MULTI_INST（默认 1；正确性对拍会把 fixture 复制 N 份）
#       KEYGEN_DIR / SIGN_DIR / VERIFY_DIR / MLDSA_RT_DIR
#       DSA_SEED_HEX / DSA_MSG_HEX / DSA_RND_HEX / LIBOQS_MLDSA_VS_SKIP_REJECT

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
FIXTURE_PY="${REPO_ROOT}/scripts/liboqs_mldsa_fixture.py"
VERIFY_PY="${REPO_ROOT}/scripts/liboqs_mldsa_vs_ascendc_verify.py"
SOC_VERSION="${SOC_VERSION:-Ascend910B4}"
MULTI_INST="${MULTI_INST:-1}"

# 支持单参或多参
if [[ -n "${MLDSA_PARAMS:-}" ]]; then
    PARAMS=(${MLDSA_PARAMS})
elif [[ -n "${MLDSA_PARAM:-}" ]]; then
    PARAMS=("${MLDSA_PARAM}")
else
    PARAMS=(87)
fi

CPU_TRIALS="${CPU_TRIALS:-1}"
SIM_TRIALS="${SIM_TRIALS:-0}"
NPU_TRIALS="${NPU_TRIALS:-0}"

if ! [[ "${CPU_TRIALS}" =~ ^[0-9]+$ && "${SIM_TRIALS}" =~ ^[0-9]+$ && "${NPU_TRIALS}" =~ ^[0-9]+$ ]]; then
    echo "[mldsa_liboqs_rt] ERROR: CPU_TRIALS/SIM_TRIALS/NPU_TRIALS 须为非负整数" >&2
    exit 1
fi
if ! [[ "${MULTI_INST}" =~ ^[0-9]+$ ]] || [[ "${MULTI_INST}" -lt 1 || "${MULTI_INST}" -gt 64 ]]; then
    echo "[mldsa_liboqs_rt] ERROR: MULTI_INST 须为 1..64" >&2
    exit 1
fi

_do_cpu=1; [[ "${SKIP_CPU:-0}" == "1" || "${CPU_TRIALS}" -eq 0 ]] && _do_cpu=0
_do_sim=1; [[ "${SKIP_SIM:-0}" == "1" || "${SIM_TRIALS}" -eq 0 ]] && _do_sim=0
_do_npu=1; [[ "${SKIP_NPU:-0}" == "1" || "${NPU_TRIALS}" -eq 0 ]] && _do_npu=0
if [[ "${_do_cpu}" -eq 0 && "${_do_sim}" -eq 0 && "${_do_npu}" -eq 0 ]]; then
    echo "[mldsa_liboqs_rt] ERROR: CPU/SIM/NPU 均跳过" >&2
    exit 1
fi

STAMP="$(date +%Y%m%d_%H%M%S)_$$"
FIXTURE_ROOT="${MLDSA_RT_DIR:-${REPO_ROOT}/output/incubating_mldsa_liboqs_rt/${STAMP}}"
mkdir -p "${FIXTURE_ROOT}"

_dirs_for_param() {
    local p="$1"
    KEYGEN_DIR="${KEYGEN_DIR_OVERRIDE:-${REPO_ROOT}/examples/incubating/ml-dsa/ml-dsa-${p}/aiv-ntt/exp-fips204-mldsa-keygen-aiv-ntt-${p}}"
    SIGN_DIR="${SIGN_DIR_OVERRIDE:-${REPO_ROOT}/examples/incubating/ml-dsa/ml-dsa-${p}/aiv-ntt/exp-fips204-mldsa-sign-aiv-ntt-${p}}"
    VERIFY_DIR="${VERIFY_DIR_OVERRIDE:-${REPO_ROOT}/examples/incubating/ml-dsa/ml-dsa-${p}/aiv-ntt/exp-fips204-mldsa-verify-aiv-ntt-${p}}"
}

_verify() {
    python3 "${VERIFY_PY}" --stage "$1" --fixture-dir "$2" --ascendc-out "$3" \
        --multi-inst "${MULTI_INST}"
}

_make_fixture() {
    local out_dir="$1"
    local param="$2"
    local use_pinned="$3"
    mkdir -p "${out_dir}"
    local _fx_args=(--param "${param}" --out-dir "${out_dir}")
    if [[ "${use_pinned}" == "1" ]] && [[ -n "${DSA_SEED_HEX:-}${DSA_MSG_HEX:-}${DSA_RND_HEX:-}" ]]; then
        [[ -n "${DSA_SEED_HEX:-}" ]] && _fx_args+=(--seed-hex "${DSA_SEED_HEX}")
        [[ -n "${DSA_MSG_HEX:-}" ]] && _fx_args+=(--msg-hex "${DSA_MSG_HEX}")
        [[ -n "${DSA_RND_HEX:-}" ]] && _fx_args+=(--rnd-hex "${DSA_RND_HEX}")
    else
        _fx_args+=(--random)
    fi
    MLDSA_PARAM="${param}" python3 "${FIXTURE_PY}" "${_fx_args[@]}"
}

_run_mode_once() {
    local mode="$1"
    local fixture_dir="$2"
    local trial_tag="$3"
    local param="$4"

    echo "[mldsa_liboqs_rt] === ${param} ${mode} ${trial_tag}: AscendC ← liboqs fixture=${fixture_dir} ==="

    mkdir -p "${KEYGEN_DIR}/input"
    cp -f "${fixture_dir}/seed.bin" "${KEYGEN_DIR}/input/seed.bin"
    echo "[mldsa_liboqs_rt] Phase 1 KeyGen DSA_KG_EXT_SEED=1"
    (
        cd "${KEYGEN_DIR}" && \
            MULTI_INST="${MULTI_INST}" RUN_ITERS=1 \
            DSA_KG_EXT_SEED=1 \
            DSA_KEYGEN_VERIFY=0 \
            bash run.sh -r "${mode}" -v "${SOC_VERSION}"
    )
    _verify keygen "${fixture_dir}" "${KEYGEN_DIR}/output"

    echo "[mldsa_liboqs_rt] Phase 2 Sign DSA_SIGN_EXT=1"
    (
        cd "${SIGN_DIR}" && \
            MULTI_INST="${MULTI_INST}" RUN_ITERS=1 \
            DSA_SIGN_EXT=1 \
            SK_SRC="${KEYGEN_DIR}/output/sk.bin" \
            MSG_FILE="${fixture_dir}/msg.bin" \
            RND_FILE="${fixture_dir}/rnd.bin" \
            DSA_SIGN_VERIFY=0 \
            KERNEL_COMPUTE_BUDGET_SEC="${SIGN_SIM_BUDGET_SEC:-${KERNEL_COMPUTE_BUDGET_SEC:-14400}}" \
            bash run.sh -r "${mode}" -v "${SOC_VERSION}"
    )
    _verify sign "${fixture_dir}" "${SIGN_DIR}/output"

    echo "[mldsa_liboqs_rt] Phase 3 Verify accept"
    (
        cd "${VERIFY_DIR}" && \
            MULTI_INST="${MULTI_INST}" RUN_ITERS=1 \
            DSA_VERIFY_EXT=1 \
            PK_SRC="${KEYGEN_DIR}/output/pk.bin" \
            SIG_SRC="${SIGN_DIR}/output/sig.bin" \
            MSG_FILE="${fixture_dir}/msg.bin" \
            EXPECT_OK=0 \
            DSA_VERIFY_VERIFY=0 \
            bash run.sh -r "${mode}" -v "${SOC_VERSION}"
    )
    _verify verify "${fixture_dir}" "${VERIFY_DIR}/output"

    if [[ "${LIBOQS_MLDSA_VS_SKIP_REJECT:-0}" != "1" ]]; then
        echo "[mldsa_liboqs_rt] Phase 4 Verify reject"
        (
            cd "${VERIFY_DIR}" && \
                MULTI_INST="${MULTI_INST}" RUN_ITERS=1 \
                DSA_VERIFY_EXT=1 \
                PK_SRC="${KEYGEN_DIR}/output/pk.bin" \
                SIG_SRC="${fixture_dir}/sig_bad.bin" \
                MSG_FILE="${fixture_dir}/msg.bin" \
                EXPECT_OK=1 \
                DSA_VERIFY_VERIFY=0 \
                bash run.sh -r "${mode}" -v "${SOC_VERSION}"
        )
        _verify reject "${fixture_dir}" "${VERIFY_DIR}/output"
    else
        echo "[mldsa_liboqs_rt] Phase 4 skipped (LIBOQS_MLDSA_VS_SKIP_REJECT=1)"
    fi

    echo "[mldsa_liboqs_rt] ${param} ${mode} ${trial_tag} PASS"
}

_run_trials() {
    local mode="$1"
    local n="$2"
    local param="$3"
    local i
    if [[ "${n}" -le 0 ]]; then
        echo "[mldsa_liboqs_rt] ${param} ${mode}: 0 trials (skip)"
        return 0
    fi
    for ((i = 1; i <= n; i++)); do
        local tag="${param}_${mode}_t${i}"
        local fx="${FIXTURE_ROOT}/${tag}"
        local pinned=0
        if [[ "${i}" -eq 1 && ( -n "${DSA_SEED_HEX:-}" || -n "${DSA_MSG_HEX:-}" || -n "${DSA_RND_HEX:-}" ) ]]; then
            if [[ "${mode}" == "cpu" ]]; then
                pinned=1
            elif [[ "${mode}" == "sim" && "${_do_cpu}" -eq 0 ]]; then
                pinned=1
            elif [[ "${mode}" == "npu" && "${_do_cpu}" -eq 0 && "${_do_sim}" -eq 0 ]]; then
                pinned=1
            fi
        fi
        _make_fixture "${fx}" "${param}" "${pinned}"
        if [[ "${mode}" == "sim" ]]; then
            SIM_DIRECT=1 _run_mode_once sim "${fx}" "${tag}" "${param}"
        else
            _run_mode_once "${mode}" "${fx}" "${tag}" "${param}"
        fi
    done
}

echo "[mldsa_liboqs_rt] REPO=${REPO_ROOT}"
echo "[mldsa_liboqs_rt] PARAMS=${PARAMS[*]}"
echo "[mldsa_liboqs_rt] fixture_root=${FIXTURE_ROOT}"
echo "[mldsa_liboqs_rt] MULTI_INST=${MULTI_INST} CPU_TRIALS=${CPU_TRIALS} SIM_TRIALS=${SIM_TRIALS} NPU_TRIALS=${NPU_TRIALS}"

for param in "${PARAMS[@]}"; do
    _dirs_for_param "${param}"
    for d in "${KEYGEN_DIR}" "${SIGN_DIR}" "${VERIFY_DIR}"; do
        if [[ ! -d "${d}" ]]; then
            echo "[mldsa_liboqs_rt] ERROR: missing ${d}" >&2
            exit 1
        fi
    done
    echo "[mldsa_liboqs_rt] ---- ML-DSA-${param} ----"
    echo "[mldsa_liboqs_rt] KEYGEN=${KEYGEN_DIR}"
    echo "[mldsa_liboqs_rt] SIGN=${SIGN_DIR}"
    echo "[mldsa_liboqs_rt] VERIFY=${VERIFY_DIR}"

    if [[ "${_do_cpu}" -eq 1 ]]; then
        _run_trials cpu "${CPU_TRIALS}" "${param}"
    else
        echo "[mldsa_liboqs_rt] SKIP_CPU"
    fi
    if [[ "${_do_sim}" -eq 1 ]]; then
        _run_trials sim "${SIM_TRIALS}" "${param}"
    else
        echo "[mldsa_liboqs_rt] SKIP_SIM"
    fi
    if [[ "${_do_npu}" -eq 1 ]]; then
        _run_trials npu "${NPU_TRIALS}" "${param}"
    else
        echo "[mldsa_liboqs_rt] SKIP_NPU"
    fi
done

echo "[SUCCESS] incubating ML-DSA ↔ liboqs root=${FIXTURE_ROOT} params=${PARAMS[*]}"
