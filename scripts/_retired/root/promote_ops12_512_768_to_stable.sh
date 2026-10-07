#!/usr/bin/env bash
# Promote incubating Ops12 ML-KEM-512/768 exp-* → examples/stable/.../stable-*
# Mirrors 1024 Ops12 #交付# copy (exclude build artifacts; rename exp→stable).
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO"

OPS=(pke-keygen pke-encrypt pke-decrypt kem-keygen kem-encaps kem-decaps)
EXCLUDES=(
  --exclude='build/' --exclude='build_*/' --exclude='out/' --exclude='out_*/'
  --exclude='input/' --exclude='output/' --exclude='sim_log/' --exclude='cceprint/'
  --exclude='npuchk/' --exclude='OPPROF_*/' --exclude='prof_*/' --exclude='dump/'
  --exclude='__pycache__/' --exclude='*.o' --exclude='ascendc_kernels_bbit'
  --exclude='stub_reg.log' --exclude='.cache/'
)

promote_one() {
  local param=$1 route=$2 k=$3 op=$4
  local src="examples/incubating/ml-kem/ml-kem-${param}/${route}-ntt/exp-fips203-mlkem-${op}-${route}-ntt-k${k}"
  local dst_parent="examples/stable/ml-kem/ml-kem-${param}/${route}-ntt"
  local dst_name="stable-fips203-mlkem-${op}-${route}-ntt-k${k}"
  local dst="${dst_parent}/${dst_name}"
  local exp_name="exp-fips203-mlkem-${op}-${route}-ntt-k${k}"

  if [[ ! -d "$src" ]]; then
    echo "[MISS] $src" >&2
    return 1
  fi
  mkdir -p "$dst_parent"
  rm -rf "$dst"
  rsync -a "${EXCLUDES[@]}" "${src}/" "${dst}/"

  # Rename customspec files
  if [[ -f "${dst}/${exp_name}-实现方案-customspec.tex" ]]; then
    mv "${dst}/${exp_name}-实现方案-customspec.tex" "${dst}/${dst_name}-实现方案-customspec.tex"
  fi
  if [[ -f "${dst}/${exp_name}-实现方案-customspec.pdf" ]]; then
    mv "${dst}/${exp_name}-实现方案-customspec.pdf" "${dst}/${dst_name}-实现方案-customspec.pdf"
  fi

  # Text replace exp_* name → stable_* in common text files (not binaries)
  local f
  while IFS= read -r -d '' f; do
    # skip large/binary-ish
    case "$f" in
      *.bin|*.o|*.so|*.a|*.pdf) continue ;;
    esac
    if grep -q "$exp_name\|incubating exp\|预研" "$f" 2>/dev/null; then
      sed -i \
        -e "s/${exp_name}/${dst_name}/g" \
        -e "s|incubating exp → REPO_ROOT|stable → REPO_ROOT|g" \
        "$f" || true
    fi
  done < <(find "$dst" -type f \( \
    -name '*.sh' -o -name '*.py' -o -name '*.md' -o -name '*.hpp' -o -name '*.h' \
    -o -name '*.cpp' -o -name '*.c' -o -name '*.tex' -o -name '*.cmake' \
    -o -name 'CMakeLists.txt' -o -name 'STATUS.md' -o -name 'LAYOUT.md' \
    -o -name 'RUN.md' \) -print0)

  # STATUS.md rewrite header for stable delivery
  local status="${dst}/STATUS.md"
  local registry_stem
  case "$op" in
    pke-keygen) registry_stem="pke-keygen" ;;
    pke-encrypt) registry_stem="pke-encrypt" ;;
    pke-decrypt) registry_stem="pke-decrypt" ;;
    kem-keygen) registry_stem="kem-keygen" ;;
    kem-encaps) registry_stem="kem-encaps" ;;
    kem-decaps) registry_stem="kem-decaps" ;;
  esac
  cat >"$status" <<EOF
# STATUS — ${dst_name}

| 项 | 内容 |
|----|------|
| **customspec** | [\`${dst_name}-实现方案-customspec.pdf\`](${dst_name}-实现方案-customspec.pdf) |
| **baseline-registry** | [\`docs/specs/fips203-mlkem${param}-${registry_stem}-baseline-registry.md\`](../../../../../../docs/specs/fips203-mlkem${param}-${registry_stem}-baseline-registry.md) |
| **路线** | ${route}-ntt · 自 incubating \`${exp_name}\` 复制晋级（2026-09-18 \`#交付#\`） |
| **自包含** | 本目录完整副本；禁 incubating/graph-tests/ascendc-tests/thirdparty 编译依赖；仅 \`library/shared\` + CANN/\`scripts/\` 壳 |
| **参数组** | ML-KEM-${param}（k=${k}） |

## 验证（待 SIM 矩阵回填）

\`\`\`bash
SIM_DIRECT=1 bash run.sh -r sim -v Ascend910B4
\`\`\`

| 模式 | 结果 |
|------|------|
| CPU / SIM | 待 \`qa/artifacts/stable-ops12-512-768-sim/\` |
| KEM roundtrip | 待 Part B |
| NPU | 本轮不做（用户延后） |
EOF

  echo "[OK] $dst"
}

for param_k in "512:2" "768:3"; do
  param="${param_k%%:*}"
  k="${param_k##*:}"
  for route in aiv cube; do
    for op in "${OPS[@]}"; do
      promote_one "$param" "$route" "$k" "$op"
    done
  done
done

echo "PROMOTE_DONE $(date -u +%Y-%m-%dT%H:%M:%SZ)"
find examples/stable/ml-kem/ml-kem-512 examples/stable/ml-kem/ml-kem-768 -maxdepth 3 -type d -name 'stable-fips203-*' | wc -l
