#!/usr/bin/env bash
# 从 probe-f205-slhdsa-shake-device 薄晋级六参数
#   → incubating/exp-fips205-slhdsa-{op}-aiv-{128s|128f|192s|192f|256s|256f}
#   → stable/stable-fips205-slhdsa-{op}-aiv-...
#
# 用法：bash scripts/slhdsa_shake_stable_bootstrap.sh
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="${REPO}/ascendc-tests/probe-f205-slhdsa-shake-device"
OPS=(keygen sign verify)
PARAMS=(128s 128f 192s 192f 256s 256f)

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
  local vsrc=""
  if [[ -d "${SRC}/vendor_slh" && -d "${SRC}/vendor_oqs_inc" ]]; then
    vsrc="${SRC}"
  else
    vsrc="${REPO}/examples/stable/slh-dsa/sha2/slh-dsa-sha2-128f/aiv/stable-fips205-slhdsa-keygen-aiv-128f"
  fi
  if [[ -d "${vsrc}/vendor_slh" && -d "${vsrc}/vendor_oqs_inc" ]]; then
    rsync -a "${vsrc}/vendor_slh/" "${dst}/vendor_slh/"
    rsync -a "${vsrc}/vendor_oqs_inc/" "${dst}/vendor_oqs_inc/"
  fi
}

write_status() {
  local dst="$1" param="$2" mode="$3"
  local name; name="$(basename "$dst")"
  cat >"$dst/STATUS.md" <<EOF
# STATUS — ${name}

| 项 | 值 |
|----|-----|
| 晋级 | 2026-10-11 · 自 \`probe-f205-slhdsa-shake-device\` 薄晋级 |
| 参数 | SLH-DSA-SHAKE-${param} |
| 算子 | ${mode} |
| Launch | AIV_ONLY · \`blockDim=MULTI_INST\` |
| Golden | liboqs \`slh_*_internal\`（shake） |
EOF
}

write_customspec() {
  local dst="$1" name="$2"
  cat >"${dst}/${name}-实现方案-customspec.tex" <<EOF
% 薄晋级 stub — FIPS 205 SLH-DSA-SHAKE AIV
\\documentclass{article}
\\begin{document}
\\texttt{MULTI\\_INST=N} \$\\Rightarrow\$ \\texttt{blockDim=N}；meta@32 WriteMetaSlot32。
\\end{document}
EOF
  printf '%%PDF-1.4 stub\n' >"${dst}/${name}-实现方案-customspec.pdf"
}

write_self_contained() {
  local dst="$1"
  cat >"$dst/SELF_CONTAINED.md" <<EOF
# SELF_CONTAINED

- 源：\`ascendc-tests/probe-f205-slhdsa-shake-device\`
- 库：\`library/shared/{shake_xof_kernel,keccak_f1600_kernel}\`
- liboqs：\`thirdparty/\` 或 \`vendor_slh\` + \`vendor_oqs_inc\`
EOF
}

patch_tree() {
  local d="$1" param="$2" op="$3"
  python3 - "$d" "$param" "$op" <<'PY'
import re, sys
from pathlib import Path
d, param, op = sys.argv[1], sys.argv[2], sys.argv[3]
p = Path(d) / "run.sh"
t = p.read_text()
t = t.replace('REPO_ROOT="$(cd "${CURRENT_DIR}/../.." && pwd)"',
              'REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../../.." && pwd)"')
t = re.sub(r'export SLH_PARAM="\$\{SLH_PARAM:-[^}]+\}"',
           f'export SLH_PARAM="{param}"  # pinned by directory', t, count=1)
t = re.sub(r'export SLH_MODE="\$\{SLH_MODE:-[^}]+\}"',
           f'export SLH_MODE="{op}"  # pinned by directory', t, count=1)
if "MULTI_INST=" not in t:
    t = t.replace(f'export SLH_MODE="{op}"  # pinned by directory',
                  f'export SLH_MODE="{op}"  # pinned by directory\nexport MULTI_INST="${{MULTI_INST:-1}}"')
t = t.replace('export ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-0}"',
              'export ASCENDC_CASE_SUPPORTS_NPU="${ASCENDC_CASE_SUPPORTS_NPU:-1}"')
old = 'echo "[SUCCESS] probe-f205-slhdsa-shake-device (${RUN_MODE}, ${SLH_PARAM}, ${SLH_MODE})"'
new = 'echo "[SUCCESS] $(basename "${CURRENT_DIR}") (${RUN_MODE}, ${SLH_PARAM}, ${SLH_MODE}, MULTI_INST=${MULTI_INST})"'
t = t.replace(old, new)
p.write_text(t)
cm = Path(d) / "CMakeLists.txt"
cm.write_text(cm.read_text().replace(
    'set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../..")',
    'set(REPO_ROOT "${CMAKE_SOURCE_DIR}/../../../../../../..")'))
gd = Path(d) / "gen_data.py"
gd.write_text(gd.read_text().replace("REPO = ROOT.parents[1]", "REPO = ROOT.parents[6]"))
rd = Path(d) / "README.md"
rd.write_text(f"# {Path(d).name}\n\nFIPS 205 SLH-DSA-SHAKE-{param} · {op} · AIV MULTI_INST。\n")
PY
}

echo "[bootstrap] SRC=${SRC}"
for param in "${PARAMS[@]}"; do
  for op in "${OPS[@]}"; do
    exp_dst="${REPO}/examples/incubating/slh-dsa/shake/slh-dsa-shake-${param}/aiv/exp-fips205-slhdsa-${op}-aiv-${param}"
    st_dst="${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/aiv/stable-fips205-slhdsa-${op}-aiv-${param}"
    echo "→ ${exp_dst}"
    copy_tree "$exp_dst"
    write_status "$exp_dst" "$param" "$op"
    write_customspec "$exp_dst" "exp-fips205-slhdsa-${op}-aiv-${param}"
    write_self_contained "$exp_dst"
    patch_tree "$exp_dst" "$param" "$op"

    echo "→ ${st_dst}"
    mkdir -p "$(dirname "$st_dst")"
    rsync -a --delete "$exp_dst/" "$st_dst/"
    find "$st_dst" -name 'exp-fips205-*' -delete
    write_status "$st_dst" "$param" "$op"
    write_customspec "$st_dst" "stable-fips205-slhdsa-${op}-aiv-${param}"
    write_self_contained "$st_dst"
    patch_tree "$st_dst" "$param" "$op"
  done
done

mkdir -p "${REPO}/examples/stable/slh-dsa/shake"
cat >"${REPO}/examples/stable/slh-dsa/INDEX.md" <<'EOF'
# examples/stable/slh-dsa — FIPS 205 SLH-DSA 定型

**路线**：AIV-only。SHAKE / SHA2 × {128s,128f,192s,192f,256s,256f} × KeyGen/Sign/Verify。

| 族 | 参数组 | 路径 |
|----|--------|------|
| SHAKE | 128s/f · 192s/f · 256s/f | [shake/](shake/) |
| SHA2 | 128s/f · 192s/f · 256s/f | [sha2/](sha2/) |

晋级源：`examples/incubating/slh-dsa/`。计划：[docs/notes/F205-SLH-DSA-stable直落计划.md](../../docs/notes/F205-SLH-DSA-stable直落计划.md)。
EOF

for param in "${PARAMS[@]}"; do
  cat >"${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/INDEX.md" <<EOF
# slh-dsa-shake-${param} stable

| 算子 | 目录 |
|------|------|
| KeyGen | [aiv/stable-fips205-slhdsa-keygen-aiv-${param}](aiv/stable-fips205-slhdsa-keygen-aiv-${param}/) |
| Sign | [aiv/stable-fips205-slhdsa-sign-aiv-${param}](aiv/stable-fips205-slhdsa-sign-aiv-${param}/) |
| Verify | [aiv/stable-fips205-slhdsa-verify-aiv-${param}](aiv/stable-fips205-slhdsa-verify-aiv-${param}/) |
EOF
  mkdir -p "${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/aiv"
  echo "# aiv — SLH-DSA-SHAKE-${param} stable" > \
    "${REPO}/examples/stable/slh-dsa/shake/slh-dsa-shake-${param}/aiv/INDEX.md"
done

echo "BOOTSTRAP_OK shake"
