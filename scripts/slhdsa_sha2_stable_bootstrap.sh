#!/usr/bin/env bash
# 波次 2：从 probe-f205-slhdsa-sha2-device 薄晋级
#   → incubating/exp-fips205-slhdsa-{op}-aiv-{128f|128s}  under sha2/
#   → stable/stable-fips205-slhdsa-{op}-aiv-{128f|128s}
#
# 用法：bash scripts/slhdsa_sha2_stable_bootstrap.sh
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="${REPO}/ascendc-tests/probe-f205-slhdsa-sha2-device"
OPS=(keygen sign verify)
PARAMS=(128f 128s)

copy_tree() {
  local dst="$1"
  mkdir -p "$dst"
  rsync -a --delete \
    --exclude=build/ --exclude=build_objs/ --exclude=input/ --exclude=output/ \
    --exclude=sim_log/ --exclude=cceprint/ --exclude=npuchk/ --exclude=__pycache__/ \
    --exclude='*_cpu' --exclude='*_npu' --exclude='*.o' --exclude='*.so' \
    --exclude=stub_reg.log --exclude=scripts/ \
    --exclude='*-实现方案-customspec.*' \
    "${SRC}/" "${dst}/"
  # SELF_CONTAINED golden：优先探针内 vendor；否则从 SHAKE stable 借一份
  local vsrc=""
  if [[ -d "${SRC}/vendor_slh" && -d "${SRC}/vendor_oqs_inc" ]]; then
    vsrc="${SRC}"
  else
    vsrc="${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-128f/aiv/stable-fips205-slhdsa-keygen-aiv-128f"
  fi
  if [[ -d "${vsrc}/vendor_slh" && -d "${vsrc}/vendor_oqs_inc" ]]; then
    rsync -a "${vsrc}/vendor_slh/" "${dst}/vendor_slh/"
    rsync -a "${vsrc}/vendor_oqs_inc/" "${dst}/vendor_oqs_inc/"
  fi
}

write_status() {
  local dst="$1" param="$2" mode="$3" kind="$4"
  local name
  name="$(basename "$dst")"
  cat >"$dst/STATUS.md" <<EOF
# STATUS — ${name}

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 \`probe-f205-slhdsa-sha2-device\` **薄晋级**（同日 exp→stable） |
| 参数 | SLH-DSA-SHA2-${param} |
| 算子 | ${mode} |
| Launch | AIV_ONLY · \`blockDim=MULTI_INST\` · 每 AIV 1 份完整用例 |
| 默认 | \`MULTI_INST=1\`；满核 \`MULTI_INST=40\` |
| 哈希 | \`library/shared/sha2_kernel\`（ADRSc / state_seeded；默认标量 HashF） |
| Golden | liboqs \`slh_*_internal\`（sha2） |
| SIM | 门禁放宽为 **CPU+NPU**（Sign/Verify SIM 极重） |

\`\`\`bash
cd ${dst#${REPO}/}
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
MULTI_INST=2 bash run.sh -r cpu -v Ascend910B4
ASCENDC_CASE_SUPPORTS_NPU=1 MULTI_INST=1 bash run.sh -r npu -v Ascend910B4
ASCENDC_CASE_SUPPORTS_NPU=1 MULTI_INST=40 bash run.sh -r npu -v Ascend910B4
\`\`\`
EOF
}

write_customspec() {
  local dst="$1" name="$2"
  cat >"${dst}/${name}-实现方案-customspec.tex" <<EOF
% 薄晋级 stub — FIPS 205 SLH-DSA-SHA2 AIV
\\documentclass{article}
\\begin{document}
\\section{MULTI\\_INST}
\\texttt{MULTI\\_INST=N} \$\\Rightarrow\$ \\texttt{blockDim=N}；每 AIV 跑 1 份完整用例。
业务核与 \\texttt{probe-f205-slhdsa-sha2-device} 同源；meta@32 WriteMetaSlot32。
\\end{document}
EOF
  printf '%%PDF-1.4 stub — compile tex on demand\n' >"${dst}/${name}-实现方案-customspec.pdf"
}

write_self_contained() {
  local dst="$1"
  cat >"$dst/SELF_CONTAINED.md" <<EOF
# SELF_CONTAINED

- 源：\`ascendc-tests/probe-f205-slhdsa-sha2-device\` 一次性 vendor
- 库：\`library/shared/sha2_kernel\`（编译期 include）
- liboqs：优先 \`thirdparty/\`；否则本目录 \`vendor_slh\` + \`vendor_oqs_inc\`
- \`MULTI_INST\`：Host+入口偏移；meta@32 DataCopy 写出
EOF
}

patch_tree() {
  local d="$1" param="$2" op="$3"
  python3 - "$d" "$param" "$op" <<'PY'
import re, sys
from pathlib import Path
d, param, op = sys.argv[1], sys.argv[2], sys.argv[3]
# run.sh
p = Path(d) / "run.sh"
t = p.read_text()
t = t.replace('REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"',
              'REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../../.." && pwd)"')
t = re.sub(r'export SLH_PARAM="\$\{SLH_PARAM:-[^}]+\}"',
           f'export SLH_PARAM="{param}"  # pinned by directory', t, count=1)
t = re.sub(r'export SLH_MODE="\$\{SLH_MODE:-[^}]+\}"',
           f'export SLH_MODE="{op}"  # pinned by directory', t, count=1)
t = t.replace('export ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-0}"',
              'export ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-1}"')
if "MULTI_INST=" not in t:
    t = t.replace(f'export SLH_MODE="{op}"  # pinned by directory',
                  f'export SLH_MODE="{op}"  # pinned by directory\nexport MULTI_INST="${{MULTI_INST:-1}}"')
old_ok = 'echo "[SUCCESS] probe-f205-slhdsa-sha2-device (${RUN_MODE}, ${SLH_PARAM}, ${SLH_MODE})"'
new_ok = 'echo "[SUCCESS] $(basename "${CURRENT_DIR}") (${RUN_MODE}, ${SLH_PARAM}, ${SLH_MODE}, MULTI_INST=${MULTI_INST})"'
t = t.replace(old_ok, new_ok)
p.write_text(t)
# CMake
cm = Path(d) / "CMakeLists.txt"
ct = cm.read_text()
ct = ct.replace('set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../..")',
                'set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../../../../../../..")')
cm.write_text(ct)
# gen_data
gd = Path(d) / "gen_data.py"
gt = gd.read_text()
gt = gt.replace("REPO = ROOT.parents[1]", "REPO = ROOT.parents[6]")
gd.write_text(gt)
# README hint
rd = Path(d) / "README.md"
if rd.is_file():
    rt = rd.read_text()
    rd.write_text(
        f"# {Path(d).name}\n\n"
        f"FIPS 205 SLH-DSA-SHA2-{param} · {op} · AIV MULTI_INST。\n"
        f"源探针 `probe-f205-slhdsa-sha2-device`；见 STATUS.md。\n"
    )
PY
}

echo "[bootstrap] SRC=${SRC}"
for param in "${PARAMS[@]}"; do
  for op in "${OPS[@]}"; do
    exp_dst="${REPO}/examples/incubating/slh-dsa/sha2/slh-dsa-sha2-${param}/aiv/exp-fips205-slhdsa-${op}-aiv-${param}"
    st_dst="${REPO}/examples/stable/slh-dsa/sha2/slh-dsa-sha2-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
    echo "→ ${exp_dst}"
    copy_tree "$exp_dst"
    write_status "$exp_dst" "$param" "$op" exp
    write_customspec "$exp_dst" "exp-fips205-slhdsa-${op}-aiv-${param}"
    write_self_contained "$exp_dst"
    patch_tree "$exp_dst" "$param" "$op"

    echo "→ ${st_dst}"
    mkdir -p "$(dirname "$st_dst")"
    rsync -a --delete "$exp_dst/" "$st_dst/"
    write_status "$st_dst" "$param" "$op" stable
    write_customspec "$st_dst" "stable-fips205-slhdsa-${op}-aiv-${param}"
    write_self_contained "$st_dst"
    patch_tree "$st_dst" "$param" "$op"
  done
done

# INDEX
mkdir -p "${REPO}/examples/stable/slh-dsa/sha2" "${REPO}/examples/incubating/slh-dsa/sha2"
cat >"${REPO}/examples/stable/slh-dsa/INDEX.md" <<'EOF'
# examples/stable/slh-dsa — FIPS 205 SLH-DSA 定型

**路线**：AIV-only。波次 1：SHAKE-128f/s；波次 2：SHA2-128f/s。

| 族 | 参数组 | 路径 |
|----|--------|------|
| SHAKE | 128f | [shake/slh-dsa-shake-128f/](shake/slh-dsa-shake-128f/) |
| SHAKE | 128s | [shake/slh-dsa-shake-128s/](shake/slh-dsa-shake-128s/) |
| SHA2 | 128f | [sha2/slh-dsa-sha2-128f/](sha2/slh-dsa-sha2-128f/) |
| SHA2 | 128s | [sha2/slh-dsa-sha2-128s/](sha2/slh-dsa-sha2-128s/) |

晋级源：`examples/incubating/slh-dsa/`。计划：[docs/notes/F205-SLH-DSA-stable直落计划.md](../../docs/notes/F205-SLH-DSA-stable直落计划.md)。
EOF

for param in "${PARAMS[@]}"; do
  cat >"${REPO}/examples/stable/slh-dsa/sha2/slh-dsa-sha2-${param}/INDEX.md" <<EOF
# slh-dsa-sha2-${param} stable

| 算子 | 目录 | 单核 | 满核 |
|------|------|------|------|
| KeyGen | [aiv/stable-fips205-slhdsa-keygen-aiv-${param}](aiv/stable-fips205-slhdsa-keygen-aiv-${param}/) | MULTI_INST=1 | MULTI_INST=40 |
| Sign | [aiv/stable-fips205-slhdsa-sign-aiv-${param}](aiv/stable-fips205-slhdsa-sign-aiv-${param}/) | 同上 | 同上 |
| Verify | [aiv/stable-fips205-slhdsa-verify-aiv-${param}](aiv/stable-fips205-slhdsa-verify-aiv-${param}/) | 同上 | 同上 |
EOF
  mkdir -p "${REPO}/examples/stable/slh-dsa/sha2/slh-dsa-sha2-${param}/aiv"
  echo "# aiv — SLH-DSA-SHA2-${param} stable" > \
    "${REPO}/examples/stable/slh-dsa/sha2/slh-dsa-sha2-${param}/aiv/INDEX.md"
done

# incubating INDEX
cat >"${REPO}/examples/incubating/slh-dsa/INDEX.md" <<'EOF'
# examples/incubating/slh-dsa

薄晋级源（同日 exp→stable）。SHAKE 见 `shake/`；SHA2 见 `sha2/`。
EOF

echo "BOOTSTRAP_OK sha2"
