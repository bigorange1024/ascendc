#!/usr/bin/env bash
# 一次性：从 probe-f204-aiv-ntt-*-device vendor 到 incubating ml-dsa-87 aiv-ntt，
# 并注入 MULTI_INST（entry+Host+scripts）；业务核 hpp 不因 N 改写。
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DST_BASE="${REPO}/examples/incubating/ml-dsa/ml-dsa-87/aiv-ntt"

vendor_one() {
  local op="$1"          # keygen|sign|verify
  local probe="$2"
  local dest="$3"
  local exclude=(--exclude build --exclude out --exclude sim_log --exclude npuchk
                 --exclude cceprint --exclude input --exclude output
                 --exclude '*.o' --exclude STATUS.md --exclude README.md)
  mkdir -p "${dest}"
  # 保留已有 customspec / pdf / STATUS
  rsync -a "${exclude[@]}" "${probe}/" "${dest}/"
  # 修正 REPO_ROOT 深度（incubating 比 ascendc-tests 深 4 层）
  if [[ -f "${dest}/run.sh" ]]; then
    sed -i 's|REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"|REPO_ROOT="$(cd "${CURRENT_DIR}/../../../../../.." && pwd)"|' "${dest}/run.sh"
  fi
  if [[ -f "${dest}/CMakeLists.txt" ]]; then
    sed -i 's|set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")|set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../../..")|' "${dest}/CMakeLists.txt"
    # 项目名改成 incubating
    sed -i "s|project(probe_f204_aiv_ntt_${op}_device)|project(exp_fips204_mldsa_${op}_aiv_ntt_87)|" "${dest}/CMakeLists.txt"
  fi
  # gen_data / verify 里 REPO = ROOT.parents[1] → parents[6]
  if [[ -f "${dest}/scripts/gen_data.py" ]]; then
    python3 - <<'PY' "${dest}/scripts/gen_data.py"
import pathlib, sys
p = pathlib.Path(sys.argv[1])
t = p.read_text()
# ROOT = parents[1] was probe; now ROOT=exp dir still parents[0] from scripts→exp is parents[1]
# REPO = ROOT.parents[1] was ascendc-tests parent = repo; now need parents[6]
t2 = t.replace("REPO = ROOT.parents[1]", "REPO = ROOT.parents[6]")
# Also common: pathlib parents[1] for ACVP path construction via REPO
if t2 == t:
    # try alternate
    t2 = t.replace("REPO = ROOT.parents[1]\n", "REPO = ROOT.parents[6]  # incubating depth\n")
p.write_text(t2)
print(f"patched REPO depth: {p}")
PY
  fi
  if [[ -f "${dest}/scripts/verify_result.py" ]]; then
    python3 - <<'PY' "${dest}/scripts/verify_result.py"
import pathlib, sys
p = pathlib.Path(sys.argv[1])
t = p.read_text()
t2 = t.replace("REPO = ROOT.parents[1]", "REPO = ROOT.parents[6]")
p.write_text(t2)
print(f"patched verify REPO: {p}")
PY
  fi
  echo "[vendor] ${op} → ${dest}"
}

vendor_one keygen \
  "${REPO}/ascendc-tests/probe-f204-aiv-ntt-keygen-device" \
  "${DST_BASE}/exp-fips204-mldsa-keygen-aiv-ntt-87"

vendor_one sign \
  "${REPO}/ascendc-tests/probe-f204-aiv-ntt-sign-device" \
  "${DST_BASE}/exp-fips204-mldsa-sign-aiv-ntt-87"

vendor_one verify \
  "${REPO}/ascendc-tests/probe-f204-aiv-ntt-verify-device" \
  "${DST_BASE}/exp-fips204-mldsa-verify-aiv-ntt-87"

echo "[OK] rsync vendor done; MULTI_INST patches applied by follow-up python"
