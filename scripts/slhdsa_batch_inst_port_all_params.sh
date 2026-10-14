#!/usr/bin/env bash
# Port incubating BATCH_INST from SHAKE-128f source trees to all SHAKE params × 3 ops.
# Also applies host+serial-kernel BATCH_INST to all SHA2 incubating trees (phase-0).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

SRC_BASE="examples/incubating/slh-dsa/shake/slh-dsa-shake-128f/aiv"
# Refresh 128f KG/VF from Sign (canonical kernel)
cp -a "$SRC_BASE/exp-fips205-slhdsa-sign-aiv-128f/aiv_slh_keygen.cpp" \
  "$SRC_BASE/exp-fips205-slhdsa-keygen-aiv-128f/aiv_slh_keygen.cpp"
cp -a "$SRC_BASE/exp-fips205-slhdsa-sign-aiv-128f/aiv_slh_keygen.cpp" \
  "$SRC_BASE/exp-fips205-slhdsa-verify-aiv-128f/aiv_slh_keygen.cpp"
cp -a "$SRC_BASE/exp-fips205-slhdsa-sign-aiv-128f/include/"*.hpp \
  "$SRC_BASE/exp-fips205-slhdsa-keygen-aiv-128f/include/"
cp -a "$SRC_BASE/exp-fips205-slhdsa-sign-aiv-128f/include/"*.hpp \
  "$SRC_BASE/exp-fips205-slhdsa-verify-aiv-128f/include/"

PARAMS=(128s 192f 192s 256f 256s)
MODES=(keygen sign verify)

port_shake_tree() {
  local p="$1" mode="$2"
  local src="$SRC_BASE/exp-fips205-slhdsa-${mode}-aiv-128f"
  local dst="examples/incubating/slh-dsa/shake/slh-dsa-shake-${p}/aiv/exp-fips205-slhdsa-${mode}-aiv-${p}"
  [[ -d "$dst" ]] || { echo "missing $dst"; exit 3; }
  cp -a "$src/aiv_slh_keygen.cpp" "$dst/"
  cp -a "$src/main.cpp" "$dst/"
  cp -a "$src/gen_data.py" "$dst/"
  cp -a "$src/verify_result.py" "$dst/"
  cp -a "$src/include/"*.hpp "$dst/include/"
  cp -a "$src/run.sh" "$dst/run.sh"
  # pin param + mode
  sed -i "s/export SLH_PARAM=\"128f\"/export SLH_PARAM=\"${p}\"/" "$dst/run.sh"
  sed -i "s/export SLH_MODE=\"sign\"/export SLH_MODE=\"${mode}\"/" "$dst/run.sh"
  sed -i "s/export SLH_MODE=\"keygen\"/export SLH_MODE=\"${mode}\"/" "$dst/run.sh"
  sed -i "s/export SLH_MODE=\"verify\"/export SLH_MODE=\"${mode}\"/" "$dst/run.sh"
  # comments
  case "$mode" in
    keygen) sed -i 's/跨签名批 FORS_PRF/跨槽批 KeyGen/; s/BATCH 端到端 Sign/BATCH 端到端 KeyGen/; s/BATCH 端到端 Verify/BATCH 端到端 KeyGen/' "$dst/run.sh" ;;
    verify) sed -i 's/跨签名批 FORS_PRF/跨槽批 Verify/; s/BATCH 端到端 Sign/BATCH 端到端 Verify/; s/BATCH 端到端 KeyGen/BATCH 端到端 Verify/' "$dst/run.sh" ;;
    sign) sed -i 's/BATCH 端到端 KeyGen/BATCH 端到端 Sign/; s/BATCH 端到端 Verify/BATCH 端到端 Sign/' "$dst/run.sh" ;;
  esac
  echo "OK shake ${p}/${mode}"
}

for p in "${PARAMS[@]}"; do
  for mode in "${MODES[@]}"; do
    port_shake_tree "$p" "$mode"
  done
done

# --- SHA2 phase-0: host from shake BATCH + serial kernel batch loop ---
python3 - <<'PY'
from pathlib import Path
import re

root = Path(".")
shake_sign = root / "examples/incubating/slh-dsa/shake/slh-dsa-shake-128f/aiv/exp-fips205-slhdsa-sign-aiv-128f"
sha2_sign = root / "examples/incubating/slh-dsa/sha2/slh-dsa-sha2-128f/aiv/exp-fips205-slhdsa-sign-aiv-128f"
params = ["128s", "128f", "192s", "192f", "256s", "256f"]
modes = ["keygen", "sign", "verify"]

# Read shake BATCH host templates + original sha2 gen_data for golden srcs
main_t = (shake_sign / "main.cpp").read_text()
ver_t = (shake_sign / "verify_result.py").read_text()
run_sha2_base = (sha2_sign / "run.sh").read_text()
gen_sha2_base = (sha2_sign / "gen_data.py").read_text()
ver_sha2_base = (sha2_sign / "verify_result.py").read_text()

def to_sha2_main(s: str) -> str:
    s = s.replace("SLH-DSA-SHAKE", "SLH-DSA-SHA2")
    s = s.replace("aiv_slh_keygen_do", "aiv_slh_sha2_do")
    s = s.replace("aiv_slh_keygen", "aiv_slh_sha2")
    return s

def patch_sha2_gen(s: str) -> str:
    """Add BATCH_INST to existing sha2 gen_data (keep sha2 golden sources)."""
    if "BATCH_INST" in s:
        return s
    s = s.replace(
        '"""生成 SLH-DSA-SHA2 六参数 KeyGen/WOTS/Sign/Verify 输入与 liboqs golden（MULTI_INST）。"""',
        '"""生成 SLH-DSA-SHA2 KeyGen/WOTS/Sign/Verify 输入与 liboqs golden（MULTI_INST×BATCH_INST）。"""',
    )
    s = s.replace(
        'MULTI_INST = int(os.environ.get("MULTI_INST", "1"))\n',
        'MULTI_INST = int(os.environ.get("MULTI_INST", "1"))\nBATCH_INST = int(os.environ.get("BATCH_INST", "1"))\n',
    )
    s = s.replace(
        '    if MULTI_INST < 1 or MULTI_INST > 64:\n'
        '        print(f"bad MULTI_INST={MULTI_INST}", file=sys.stderr)\n'
        '        return 2\n',
        '    if MULTI_INST < 1 or MULTI_INST > 64:\n'
        '        print(f"bad MULTI_INST={MULTI_INST}", file=sys.stderr)\n'
        '        return 2\n'
        '    if BATCH_INST < 1 or BATCH_INST > 8:\n'
        '        print(f"bad BATCH_INST={BATCH_INST}", file=sys.stderr)\n'
        '        return 2\n'
        '    n_slots = MULTI_INST * BATCH_INST\n',
    )
    s = s.replace('        for i in range(MULTI_INST):', '        for i in range(n_slots):')
    s = s.replace(
        '        f"[gen_data] SLH-DSA-SHA2-{PARAM} mode={MODE} MULTI_INST={MULTI_INST} "\n'
        '        f"n={n} sig={sig_len}"\n',
        '        f"[gen_data] SLH-DSA-SHA2-{PARAM} mode={MODE} MULTI_INST={MULTI_INST} "\n'
        '        f"BATCH_INST={BATCH_INST} slots={n_slots} n={n} sig={sig_len}"\n',
    )
    return s

def patch_sha2_ver(s: str) -> str:
    if "BATCH_INST" in s and "n_slots" in s:
        return s
    # Use shake BATCH verify_result adapted
    t = ver_t
    t = t.replace("AscendC SHAKE", "AscendC SHA2")
    t = t.replace("SHAKE ·", "SHA2 ·")
    return t

def patch_sha2_run(s: str, p: str, mode: str) -> str:
    if "BATCH_INST" not in s:
        s = s.replace(
            'export MULTI_INST="${MULTI_INST:-1}"   # blockDim=N；每 AIV 1 份完整用例\n',
            'export MULTI_INST="${MULTI_INST:-1}"   # blockDim=N（核数）\n'
            'export BATCH_INST="${BATCH_INST:-1}"   # 每核 K 份完整用例（阶段 0：串行槽）\n',
        )
        s = s.replace(
            'echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} SLH_PARAM=${SLH_PARAM} SLH_MODE=${SLH_MODE} MULTI_INST=${MULTI_INST}"',
            'echo "SOC=${SOC_VERSION} RUN_MODE=${RUN_MODE} SLH_PARAM=${SLH_PARAM} SLH_MODE=${SLH_MODE} MULTI_INST=${MULTI_INST} BATCH_INST=${BATCH_INST}"',
        )
        if 'cd "${CURRENT_DIR}"' not in s:
            s = s.replace(
                'case "${RUN_MODE}" in\ncpu)',
                'cd "${CURRENT_DIR}"\n\ncase "${RUN_MODE}" in\ncpu)',
            )
        s = s.replace(
            'echo "[SUCCESS] $(basename "${CURRENT_DIR}") (${RUN_MODE}, ${SLH_PARAM}, ${SLH_MODE}, MULTI_INST=${MULTI_INST})"',
            'echo "[SUCCESS] $(basename "${CURRENT_DIR}") (${RUN_MODE}, ${SLH_PARAM}, ${SLH_MODE}, MULTI_INST=${MULTI_INST}, BATCH_INST=${BATCH_INST})"',
        )
    s = re.sub(r'export SLH_PARAM="[^"]+"', f'export SLH_PARAM="{p}"', s, count=1)
    s = re.sub(r'export SLH_MODE="[^"]+"', f'export SLH_MODE="{mode}"', s, count=1)
    return s

def sha2_kernel_batch(old: str) -> str:
    """Rewrite MULTI_INST-only sha2 kernel to MULTI×BATCH serial slots."""
    if "batchK" in old:
        return old  # already ported
    old = old.replace(
        "MULTI_INST：blockDim=N；AIV[bid] 跑第 bid 份完整用例（bid≥nInst 则 return）。\n * 缓冲按实例步进：key@128 · aux@160 · sig@kMaxSig · meta@32。",
        "MULTI_INST=N → blockDim=N；BATCH_INST=K → 每 AIV 连续完成 K 份完整用例。\n * 总槽 T=N·K；SHA2 批路径阶段 0：串行槽循环（跨槽 Hash 批后续）。\n * 缓冲按槽步进：key@128 · aux@160 · sig@kMaxSig · meta@32。",
    )
    # Replace kernel signature and body wrapper
    # Extract mode blocks and wrap in batch loop — simpler: replace entry
    pat = r'extern "C" __global__ __aicore__ void aiv_slh_sha2\(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,\n                                                   GM_ADDR meta, uint32_t nInst\)\n\{\n    KERNEL_TASK_TYPE_DEFAULT\(KERNEL_TYPE_AIV_ONLY\);\n    if \(g_coreType == AscendC::AIC\) \{\n        return;\n    \}\n    const uint32_t bid = AscendC::GetBlockIdx\(\);\n    if \(bid >= nInst\) \{\n        return;\n    \}\n\n    __gm__ uint8_t \*gKey = reinterpret_cast<__gm__ uint8_t \*>\(keybuf\) \+ bid \* kKeyStride;\n    __gm__ uint8_t \*gSig =\n        reinterpret_cast<__gm__ uint8_t \*>\(sigbuf\) \+ bid \* slh_sha2::kMaxSig;\n    __gm__ uint8_t \*gAux = reinterpret_cast<__gm__ uint8_t \*>\(auxbuf\) \+ bid \* kAuxStride;\n    __gm__ uint32_t \*gMeta =\n        reinterpret_cast<__gm__ uint32_t \*>\(meta\) \+ bid \* kMetaStrideWords;\n'
    repl = '''extern "C" __global__ __aicore__ void aiv_slh_sha2(GM_ADDR keybuf, GM_ADDR sigbuf, GM_ADDR auxbuf,
                                                   GM_ADDR meta, uint32_t nCores, uint32_t batchK)
{
    KERNEL_TASK_TYPE_DEFAULT(KERNEL_TYPE_AIV_ONLY);
    if (g_coreType == AscendC::AIC) {
        return;
    }
    const uint32_t bid = AscendC::GetBlockIdx();
    if (bid >= nCores || batchK == 0U) {
        return;
    }
    if (batchK > 8U) {
        batchK = 8U;
    }

    const uint32_t slot0 = bid * batchK;
    __gm__ uint8_t *gKey0 = reinterpret_cast<__gm__ uint8_t *>(keybuf) + slot0 * kKeyStride;
    __gm__ uint8_t *gSig0 =
        reinterpret_cast<__gm__ uint8_t *>(sigbuf) + slot0 * slh_sha2::kMaxSig;
    __gm__ uint8_t *gAux0 = reinterpret_cast<__gm__ uint8_t *>(auxbuf) + slot0 * kAuxStride;
    __gm__ uint32_t *gMeta0 =
        reinterpret_cast<__gm__ uint32_t *>(meta) + slot0 * kMetaStrideWords;

    for (uint32_t j = 0; j < batchK; ++j) {
    __gm__ uint8_t *gKey = gKey0 + j * kKeyStride;
    __gm__ uint8_t *gSig = gSig0 + j * slh_sha2::kMaxSig;
    __gm__ uint8_t *gAux = gAux0 + j * kAuxStride;
    __gm__ uint32_t *gMeta = gMeta0 + j * kMetaStrideWords;
'''
    new, n = re.subn(pat, repl, old, count=1)
    if n != 1:
        raise SystemExit(f"sha2 kernel entry rewrite failed n={n}")
    # Close the for-loop before final }
    # Find the last mode block end and add closing brace for for-loop
    # The function ends with `}\n\n#ifndef` — insert `}` before function's closing
    idx = new.rfind("\n}\n\n#ifndef __CCE_KT_TEST__")
    if idx < 0:
        raise SystemExit("sha2 kernel close not found")
    new = new[:idx] + "\n    }\n}\n\n#ifndef __CCE_KT_TEST__" + new[idx + len("\n}\n\n#ifndef __CCE_KT_TEST__") :]
    # Fix do() wrapper
    new = new.replace(
        "extern \"C\" void aiv_slh_sha2_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,\n"
        "                                uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta, uint32_t nInst)\n"
        "{\n"
        "    aiv_slh_sha2<<<blockDim, l2ctrl, stream>>>(keybuf, sigbuf, auxbuf, meta, nInst);\n"
        "}",
        "extern \"C\" void aiv_slh_sha2_do(uint32_t blockDim, void *l2ctrl, void *stream, uint8_t *keybuf,\n"
        "                                uint8_t *sigbuf, uint8_t *auxbuf, uint8_t *meta, uint32_t nCores,\n"
        "                                uint32_t batchK)\n"
        "{\n"
        "    aiv_slh_sha2<<<blockDim, l2ctrl, stream>>>(keybuf, sigbuf, auxbuf, meta, nCores, batchK);\n"
        "}",
    )
    # Each mode used early return — with loop, change return to continue
    new = new.replace("        WriteMetaSlot32(gMeta, meta0, meta1, meta2, pkB);\n        return;\n    }",
                      "        WriteMetaSlot32(gMeta, meta0, meta1, meta2, pkB);\n        continue;\n    }")
    new = new.replace("        WriteMetaSlot32(gMeta, meta0, meta1, meta2, n);\n        return;\n    }",
                      "        WriteMetaSlot32(gMeta, meta0, meta1, meta2, n);\n        continue;\n    }")
    new = new.replace("        WriteMetaSlot32(gMeta, meta0, meta1, meta2, off);\n        return;\n    }",
                      "        WriteMetaSlot32(gMeta, meta0, meta1, meta2, off);\n        continue;\n    }")
    new = new.replace("        WriteMetaSlot32(gMeta, meta0, meta1, meta2, result);\n        return;\n    }",
                      "        WriteMetaSlot32(gMeta, meta0, meta1, meta2, result);\n        continue;\n    }")
    return new

# Build one sha2 kernel from pristine MULTI_INST template then copy
src_k = sha2_sign / "aiv_slh_sha2.cpp"
ker = sha2_kernel_batch(src_k.read_text())
gen_batch = patch_sha2_gen(gen_sha2_base)
ver_batch = patch_sha2_ver(ver_sha2_base)

for p in params:
    for mode in modes:
        dst = root / f"examples/incubating/slh-dsa/sha2/slh-dsa-sha2-{p}/aiv/exp-fips205-slhdsa-{mode}-aiv-{p}"
        if not dst.is_dir():
            raise SystemExit(f"missing {dst}")
        (dst / "main.cpp").write_text(to_sha2_main(main_t))
        if "slh_sha2.c" not in gen_batch:
            raise SystemExit("gen_data missing slh_sha2.c")
        (dst / "gen_data.py").write_text(gen_batch)
        (dst / "verify_result.py").write_text(ver_batch)
        (dst / "aiv_slh_sha2.cpp").write_text(ker)
        # Prefer each tree's own run.sh if present, else sha2_sign base
        run_src = (dst / "run.sh").read_text() if (dst / "run.sh").is_file() else run_sha2_base
        run = patch_sha2_run(run_src, p, mode)
        (dst / "run.sh").write_text(run)
        (dst / "run.sh").chmod(0o755)
        print(f"OK sha2 {p}/{mode}")
print("SHA2 port done")
PY

echo "PORT_ALL_OK"