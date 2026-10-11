#!/usr/bin/env bash
# 波次 1：从 probe-f205-slhdsa-shake-device 薄晋级
#   → incubating/exp-fips205-slhdsa-{op}-aiv-{128f|128s}
#   → stable/stable-fips205-slhdsa-{op}-aiv-{128f|128s}
#
# 用法：bash scripts/slhdsa_shake_stable_bootstrap.sh
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="${REPO}/ascendc-tests/probe-f205-slhdsa-shake-device"
OPS=(keygen sign verify)
PARAMS=(128f 128s)

copy_tree() {
  local dst="$1"
  mkdir -p "$dst"
  rsync -a --delete \
    --exclude=build/ --exclude=build_objs/ --exclude=input/ --exclude=output/ \
    --exclude=sim_log/ --exclude=cceprint/ --exclude=npuchk/ --exclude=__pycache__/ \
    --exclude='*_cpu' --exclude='*_npu' --exclude='*.o' --exclude='*.so' \
    --exclude=stub_reg.log \
    "${SRC}/" "${dst}/"
}

write_run_defaults() {
  local dst="$1" param="$2" mode="$3" kind="$4" # kind=exp|stable
  local prefix
  if [[ "$kind" == exp ]]; then prefix="exp"; else prefix="stable"; fi
  # Prefixed env defaults near top of run.sh after set -euo
  if ! grep -q 'SLH_STABLE_DEFAULTS' "$dst/run.sh"; then
    sed -i.bak \
      "s|^export SLH_PARAM=.*|export SLH_PARAM=\"\${SLH_PARAM:-${param}}\"  # SLH_STABLE_DEFAULTS\nexport SLH_MODE=\"\${SLH_MODE:-${mode}}\"\nexport MULTI_INST=\"\${MULTI_INST:-1}\"\nexport ASCENDC_CASE_SUPPORTS_NPU=\"\${ASCENDC_CASE_SUPPORTS_NPU:-1}\"|" \
      "$dst/run.sh"
    # Also allow --aiv N
    if ! grep -q '\-\-aiv' "$dst/run.sh"; then
      sed -i.bak2 's|^SHORT=r:,v:,i:|SHORT=r:,v:,i:,a:\nLONG=run-mode:,soc-version:,install-path:,aiv:|' "$dst/run.sh" || true
    fi
    rm -f "$dst/run.sh.bak" "$dst/run.sh.bak2"
  fi
  # Fix REPO_ROOT depth: examples/... is deeper than ascendc-tests
  # probe: parents[1]=repo; examples/stable/slh-dsa/shake/slh-dsa-shake-128f/aiv/stable-... → 6 levels up
  sed -i 's|REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"|REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"|' "$dst/run.sh" || true
  # incubating same depth as stable under examples/
  # examples/incubating/slh-dsa/shake/slh-dsa-shake-128f/aiv/exp-... → 6 levels
}

write_status() {
  local dst="$1" param="$2" mode="$3" kind="$4"
  local name
  name="$(basename "$dst")"
  cat >"$dst/STATUS.md" <<EOF
# STATUS — ${name}

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 \`probe-f205-slhdsa-shake-device\` **薄晋级**（同日 exp→stable） |
| 参数 | SLH-DSA-SHAKE-${param} |
| 算子 | ${mode} |
| Launch | AIV_ONLY · \`blockDim=MULTI_INST\` · 每 AIV 1 份完整用例 |
| 默认 | \`MULTI_INST=1\`；满核 \`MULTI_INST=40\` |
| 哈希 | OneShot+PermuteFast；\`SLH_FORS_PRF_BATCH/WOTS_PK_BATCH\` 默认 OFF |
| Golden | liboqs \`slh_*_internal\` |

\`\`\`bash
cd ${dst#${REPO}/}
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
ASCENDC_CASE_SUPPORTS_NPU=1 MULTI_INST=1 bash run.sh -r npu -v Ascend910B4
ASCENDC_CASE_SUPPORTS_NPU=1 MULTI_INST=40 bash run.sh -r npu -v Ascend910B4
\`\`\`
EOF
}

write_customspec_stub() {
  local dst="$1" name="$2"
  cat >"${dst}/${name}-实现方案-customspec.tex" <<EOF
% 薄晋级 stub — FIPS 205 SLH-DSA-SHAKE AIV
\\documentclass{article}
\\begin{document}
\\section{MULTI\\_INST}
\\texttt{MULTI\\_INST=N} $\\Rightarrow$ \\texttt{blockDim=N}；每 AIV 跑 1 份完整 ${name}。
业务核与 \\texttt{probe-f205-slhdsa-shake-device} 同源；默认 OneShot 哈希路径。
\\end{document}
EOF
  # minimal pdf placeholder note
  echo "(compile tex on demand)" >"${dst}/${name}-实现方案-customspec.pdf.txt"
}

write_self_contained() {
  local dst="$1"
  cat >"$dst/SELF_CONTAINED.md" <<EOF
# SELF_CONTAINED

- 源：\`ascendc-tests/probe-f205-slhdsa-shake-device\` 一次性 vendor
- 库：\`library/shared/{shake_xof,keccak_f1600}_kernel\`（编译期 include）
- liboqs：优先 \`thirdparty/\`；否则本目录 \`vendor_slh\` + \`vendor_oqs_inc\`
- \`MULTI_INST\`：仅 Host + 核入口偏移；业务 \`slh128::\` 不变
EOF
}

echo "[bootstrap] patching MULTI_INST into probe source first is done separately"
echo "[bootstrap] creating trees from ${SRC}"

for param in "${PARAMS[@]}"; do
  for op in "${OPS[@]}"; do
    exp_dst="${REPO}/examples/incubating/slh-dsa/shake/slh-dsa-shake-${param}/aiv/exp-fips205-slhdsa-${op}-aiv-${param}"
    st_dst="${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
    echo "→ ${exp_dst}"
    copy_tree "$exp_dst"
    # CMake REPO_ROOT for includes: was ../.. from probe; from examples need ../../../../../..
    sed -i 's|set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../..")|set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../../../../../..")|' \
      "$exp_dst/CMakeLists.txt"
    # gen_data REPO parents[1] → parents[5] for examples depth
    sed -i 's|REPO = ROOT.parents\[1\]|REPO = ROOT.parents[5]|' "$exp_dst/gen_data.py"
    write_run_defaults "$exp_dst" "$param" "$op" exp
    # Fix run.sh REPO_ROOT more carefully
    python3 - <<PY
from pathlib import Path
p = Path("${exp_dst}/run.sh")
t = p.read_text()
t = t.replace('REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"',
              'REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"')
t = t.replace('REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"',
              'REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"')
# ensure defaults
if "SLH_STABLE_DEFAULTS" not in t:
    t = t.replace(
        'export SLH_PARAM="${SLH_PARAM:-128f}"',
        'export SLH_PARAM="${SLH_PARAM:-${param}}"  # SLH_STABLE_DEFAULTS\\nexport MULTI_INST="${MULTI_INST:-1}"\\nexport ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-1}"'.replace('${param}', '${param}')
    )
# force mode default
import re
t = re.sub(r'export SLH_MODE="\$\{SLH_MODE:-[^}]+\}"', 'export SLH_MODE="${SLH_MODE:-${op}}"', t)
t = t.replace('${op}', '${op}')
p.write_text(t)
PY
    # The python above has quoting issues - rewrite run defaults properly below
    write_status "$exp_dst" "$param" "$op" exp
    write_customspec_stub "$exp_dst" "exp-fips205-slhdsa-${op}-aiv-${param}"
    write_self_contained "$exp_dst"

    echo "→ ${st_dst}"
    rsync -a --delete "$exp_dst/" "$st_dst/"
    # rename status/customspec names
    write_status "$st_dst" "$param" "$op" stable
    write_customspec_stub "$st_dst" "stable-fips205-slhdsa-${op}-aiv-${param}"
    write_self_contained "$st_dst"
    # fix mode/param defaults in run.sh for both
    for d in "$exp_dst" "$st_dst"; do
      python3 - "$d" "$param" "$op" <<'PY'
import sys
from pathlib import Path
d, param, op = sys.argv[1], sys.argv[2], sys.argv[3]
p = Path(d) / "run.sh"
t = p.read_text()
t = t.replace('REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"',
              'REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"')
# inject defaults after set -euo pipefail block's CURRENT_DIR
needle = 'export SLH_PARAM="${SLH_PARAM:-128f}"'
repl = f'export SLH_PARAM="${{SLH_PARAM:-{param}}}"  # SLH_STABLE_DEFAULTS\nexport MULTI_INST="${{MULTI_INST:-1}}"\nexport ASCENDC_CASE_SUPPORTS_NPU="${{ASCENDC_CASE_SUPPORTS_NPU:-1}}"'
if needle in t:
    t = t.replace(needle, repl, 1)
else:
    # already patched param maybe
    import re
    t = re.sub(r'export SLH_PARAM="\$\{SLH_PARAM:-[^}]+\}"',
               f'export SLH_PARAM="${{SLH_PARAM:-{param}}}"', t, count=1)
if "MULTI_INST=" not in t.split("SLH_MODE")[0]:
    t = t.replace(f'export SLH_PARAM="${{SLH_PARAM:-{param}}}"',
                  f'export SLH_PARAM="${{SLH_PARAM:-{param}}}"  # SLH_STABLE_DEFAULTS\nexport MULTI_INST="${{MULTI_INST:-1}}"\nexport ASCENDC_CASE_SUPPORTS_NPU="${{ASCENDC_CASE_SUPPORTS_NPU:-1}}"', 1)
import re
t = re.sub(r'export SLH_MODE="\$\{SLH_MODE:-[^}]+\}"[^\n]*',
           f'export SLH_MODE="${{SLH_MODE:-{op}}}"', t, count=1)
# enable NPU by default for stable/exp trees
t = t.replace('export ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-0}"',
              'export ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-1}"')
p.write_text(t)
# CMake + gen_data repo root
cm = Path(d) / "CMakeLists.txt"
ct = cm.read_text()
ct = ct.replace('set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../..")',
                'set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../../../../../..")')
cm.write_text(ct)
gd = Path(d) / "gen_data.py"
gt = gd.read_text()
gt = gt.replace("REPO = ROOT.parents[1]", "REPO = ROOT.parents[5]")
gd.write_text(gt)
PY
    done
  done
done

# INDEX files
mkdir -p "${REPO}/examples/stable/slh-dsa/shake" "${REPO}/examples/incubating/slh-dsa/shake"
cat >"${REPO}/examples/stable/slh-dsa/INDEX.md" <<'EOF'
# examples/stable/slh-dsa — FIPS 205 SLH-DSA 定型

**路线**：AIV-only（无 Cube）。波次 1：SHAKE-128f/s × KeyGen/Sign/Verify。

| 参数组 | 路径 |
|--------|------|
| SHAKE-128f | [shake/slh-dsa-shake-128f/](shake/slh-dsa-shake-128f/) |
| SHAKE-128s | [shake/slh-dsa-shake-128s/](shake/slh-dsa-shake-128s/) |

晋级源：`examples/incubating/slh-dsa/`（薄，同源 probe）。计划：[docs/notes/F205-SLH-DSA-stable直落计划.md](../../docs/notes/F205-SLH-DSA-stable直落计划.md)。
EOF

for param in "${PARAMS[@]}"; do
  cat >"${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/INDEX.md" <<EOF
# slh-dsa-shake-${param} stable

| 算子 | 目录 | 单核 | 满核 |
|------|------|------|------|
| KeyGen | [aiv/stable-fips205-slhdsa-keygen-aiv-${param}](aiv/stable-fips205-slhdsa-keygen-aiv-${param}/) | MULTI_INST=1 | MULTI_INST=40 |
| Sign | [aiv/stable-fips205-slhdsa-sign-aiv-${param}](aiv/stable-fips205-slhdsa-sign-aiv-${param}/) | 同上 | 同上 |
| Verify | [aiv/stable-fips205-slhdsa-verify-aiv-${param}](aiv/stable-fips205-slhdsa-verify-aiv-${param}/) | 同上 | 同上 |
EOF
  mkdir -p "${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/aiv"
  cat >"${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/aiv/INDEX.md" <<EOF
# aiv — SLH-DSA-SHAKE-${param} stable
上级：[../INDEX.md](../INDEX.md)
EOF
done

# patch stable INDEX top
python3 - <<'PY'
from pathlib import Path
p = Path("/workspace/examples/stable/INDEX.md")
t = p.read_text()
if "slh-dsa/" not in t:
    t = t.replace(
        "├── ml-dsa/\n",
        "├── ml-dsa/\n├── slh-dsa/          # FIPS 205 SLH-DSA-SHAKE（2026-10-11 薄晋级）\n",
    )
    t = t.replace(
        "| [ml-dsa/](ml-dsa/INDEX.md) | ML-DSA 定型按参数组 |",
        "| [ml-dsa/](ml-dsa/INDEX.md) | ML-DSA 定型按参数组 |\n| [slh-dsa/](slh-dsa/INDEX.md) | SLH-DSA-SHAKE 定型（AIV · 128f/s） |",
    )
    p.write_text(t)
print("stable INDEX updated")
PY

echo "BOOTSTRAP_OK"
