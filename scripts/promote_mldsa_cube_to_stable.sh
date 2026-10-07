#!/usr/bin/env bash
# Promote incubating ML-DSA cube-ntt exp-* → examples/stable/.../stable-*
# Usage: bash scripts/promote_mldsa_cube_to_stable.sh
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO"

OPS=(keygen sign verify)
PS_LIST=(44 65 87)
EXCLUDES=(
  --exclude='build/' --exclude='build_*/' --exclude='out/' --exclude='out_*/'
  --exclude='input/' --exclude='output/' --exclude='sim_log/' --exclude='cceprint/'
  --exclude='npuchk/' --exclude='OPPROF_*/' --exclude='prof_*/' --exclude='dump/'
  --exclude='__pycache__/' --exclude='*.o' --exclude='ascendc_kernels_bbit'
  --exclude='stub_reg.log' --exclude='.cache/' --exclude='lean/' --exclude='_prof_*/'
)

promote_one() {
  local ps=$1 op=$2
  local exp_name="exp-fips204-mldsa-${op}-cube-ntt-${ps}"
  local dst_name="stable-fips204-mldsa-${op}-cube-ntt-${ps}"
  local src="examples/incubating/ml-dsa/ml-dsa-${ps}/cube-ntt/${exp_name}"
  local dst_parent="examples/stable/ml-dsa/ml-dsa-${ps}/cube-ntt"
  local dst="${dst_parent}/${dst_name}"

  if [[ ! -d "$src" ]]; then
    echo "[MISS] $src" >&2
    return 1
  fi
  mkdir -p "$dst_parent"
  rm -rf "$dst"
  rsync -a "${EXCLUDES[@]}" "${src}/" "${dst}/"

  # Rename customspec / self-contained docs that carry exp prefix
  local f base
  for f in "${dst}/${exp_name}"*; do
    [[ -e "$f" ]] || continue
    base="$(basename "$f")"
    mv "$f" "${dst}/${base/${exp_name}/${dst_name}}"
  done

  while IFS= read -r -d '' f; do
    case "$f" in
      *.bin|*.o|*.so|*.a|*.pdf) continue ;;
    esac
    if grep -qF "$exp_name" "$f" 2>/dev/null; then
      sed -i "s/${exp_name}/${dst_name}/g" "$f" || true
    fi
  done < <(find "$dst" -type f \( \
    -name '*.sh' -o -name '*.py' -o -name '*.md' -o -name '*.hpp' -o -name '*.h' \
    -o -name '*.cpp' -o -name '*.c' -o -name '*.tex' -o -name '*.cmake' \
    -o -name 'CMakeLists.txt' -o -name 'STATUS.md' -o -name 'README.md' \
    -o -name 'SELF_CONTAINED.md' -o -name 'LAYOUT.md' \) -print0)

  # Soften incubating-only bans in run.sh header comments
  if [[ -f "${dst}/run.sh" ]]; then
    sed -i \
      -e 's/禁 stable/stable 交付树/' \
      -e 's/无 NPU 门禁/NPU 已开（incubating 同修）/' \
      "${dst}/run.sh" || true
  fi

  cat >"${dst}/STATUS.md" <<EOF
# STATUS — ${dst_name}

| 项 | 内容 |
|----|------|
| **路线** | cube-ntt · MIX · 自 incubating \`${exp_name}\` 复制晋级（2026-10-07） |
| **自包含** | 本目录完整副本；禁外链 incubating 编译；仅 \`library/shared\` + CANN/\`scripts/\` 壳 |
| **参数组** | ML-DSA-${ps} · ${op} |
| **写出** | PackSig / KeyGenPack / WriteOk：本地拼装 + 对齐 DataCopy（与 incubating NPU 满核同修） |
| **NPU** | incubating 已满核绿（§5.1）；本树 CPU+SIM 验收后即可维护；NPU 数字待在本树复采 |

## 验证

\`\`\`bash
MULTI_INST=1 bash run.sh -r cpu -v Ascend910B4
SIM_DIRECT=1 MULTI_INST=1 bash run.sh -r sim -v Ascend910B4
\`\`\`
EOF

  echo "[OK] $dst"
}

for ps in "${PS_LIST[@]}"; do
  for op in "${OPS[@]}"; do
    promote_one "$ps" "$op"
  done
done

echo "PROMOTE_MLDSA_CUBE_STABLE_DONE n=$(( ${#PS_LIST[@]} * ${#OPS[@]} ))"
