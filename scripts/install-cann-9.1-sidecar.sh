#!/usr/bin/env bash
# Side-by-side CANN 9.1.0 install for Ascend 950 batch probes.
# Does NOT replace the default ~/Ascend/cann -> cann-9.0.0 symlink.
# Install root: ~/Ascend91  →  cann-9.1.0 + set_env.sh
#
# Usage:
#   bash scripts/install-cann-9.1-sidecar.sh
#   source ~/Ascend91/cann/set_env.sh   # only in this shell
set -euo pipefail

CANN_VERSION="9.1.0"
ARCH="$(uname -m)"
case "${ARCH}" in
  x86_64|aarch64) ;;
  *) echo "unsupported arch: ${ARCH}"; exit 1 ;;
esac

OBS_BASE="https://ascend-repo.obs.cn-east-2.myhuaweicloud.com/CANN/CANN%209.1.0"
# Fallback mirror (artifactory) if OBS 404s on 950-ops
ART_BASE="https://ascend.devcloud.huaweicloud.com/artifactory/cann-run/software/9.1.0/${ARCH}"

PKG_DIR="${HOME}/ascendc/packages/cann-9.1.0"
INSTALL_ROOT="${ASCEND91_ROOT:-${HOME}/Ascend91}"
TOOLKIT_RUN="Ascend-cann-toolkit_${CANN_VERSION}_linux-${ARCH}.run"
OPS_RUN="Ascend-cann-950-ops_${CANN_VERSION}_linux-${ARCH}.run"
# 910b-ops optional fallback if 950-ops unavailable (camodel/compile may still need 950)
OPS_FALLBACK="Ascend-cann-910b-ops_${CANN_VERSION}_linux-${ARCH}.run"

WGET_HDR=(--header="Referer: https://www.hiascend.com/")

mkdir -p "${PKG_DIR}" "${INSTALL_ROOT}"
cd "${PKG_DIR}"

download_if_missing() {
  local name="$1"
  shift
  if [[ -f "${name}" && -s "${name}" ]]; then
    echo "[skip] ${name} ($(du -h "${name}" | awk '{print $1}'))"
    return 0
  fi
  local url
  for url in "$@"; do
    echo "[download] ${url}"
    if wget -c --progress=dot:giga "${WGET_HDR[@]}" "${url}" -O "${name}.partial"; then
      mv -f "${name}.partial" "${name}"
      return 0
    fi
    echo "[warn] failed: ${url}"
    rm -f "${name}.partial"
  done
  echo "[error] could not download ${name}"
  return 1
}

echo "=== Python deps (user) ==="
export PATH="${HOME}/.local/bin:${PATH}"
python3 -m pip install --user -q \
  attrs cython 'numpy>=1.19.2' decorator sympy cffi pyyaml \
  pathlib2 psutil 'protobuf>=3.20' scipy requests absl-py || true

echo "=== Download CANN ${CANN_VERSION} (toolkit + 950-ops) → ${PKG_DIR} ==="
download_if_missing "${TOOLKIT_RUN}" \
  "${OBS_BASE}/${TOOLKIT_RUN}" \
  "${ART_BASE}/${TOOLKIT_RUN}"

if ! download_if_missing "${OPS_RUN}" \
  "${OBS_BASE}/${OPS_RUN}" \
  "${ART_BASE}/${OPS_RUN}"; then
  echo "[warn] 950-ops missing; trying 910b-ops as compile-time fallback"
  download_if_missing "${OPS_FALLBACK}" \
    "${OBS_BASE}/${OPS_FALLBACK}" \
    "${ART_BASE}/${OPS_FALLBACK}"
  OPS_RUN="${OPS_FALLBACK}"
fi

echo "=== Install Toolkit → ${INSTALL_ROOT} (quiet, ascendc feature) ==="
chmod +x "${TOOLKIT_RUN}"
./"${TOOLKIT_RUN}" --install --quiet --install-path="${INSTALL_ROOT}" --feature=ascendc \
  || ./"${TOOLKIT_RUN}" --install --quiet --install-path="${INSTALL_ROOT}"

echo "=== Install ops (${OPS_RUN}) → ${INSTALL_ROOT} ==="
chmod +x "${OPS_RUN}"
./"${OPS_RUN}" --install --quiet --install-path="${INSTALL_ROOT}"

SET_ENV=""
for candidate in \
  "${INSTALL_ROOT}/cann/set_env.sh" \
  "${INSTALL_ROOT}/cann-${CANN_VERSION}/set_env.sh" \
  "${INSTALL_ROOT}/ascend-toolkit/set_env.sh"; do
  if [[ -f "${candidate}" ]]; then
    SET_ENV="${candidate}"
    break
  fi
done

if [[ -z "${SET_ENV}" ]]; then
  echo "ERROR: set_env.sh not found under ${INSTALL_ROOT}"
  find "${INSTALL_ROOT}" -name set_env.sh 2>/dev/null | head
  exit 1
fi

# Resolve real cann-9.1.0 dir; do NOT rewrite ~/Ascend/cann
CANN91="$(dirname "$(readlink -f "${SET_ENV}")")"
MARKER_FILE="${INSTALL_ROOT}/USE_THIS_SET_ENV.txt"
cat > "${MARKER_FILE}" <<EOF
# Side-by-side CANN ${CANN_VERSION} for 950 batch probes.
# Default Cloud/WSL env remains ~/Ascend/cann -> cann-9.0.0.
# Activate ONLY in the shell that runs 950 probes:
source ${SET_ENV}
# Then:
#   echo \$ASCEND_HOME_PATH
#   cd ~/ascendc/ascend950-tests/probe-f203-mlkem-batch-950 && bash run.sh prepare
EOF

echo
echo "=== DONE ==="
echo "set_env: ${SET_ENV}"
echo "cann dir: ${CANN91}"
echo "default ~/Ascend/cann still → $(readlink -f "${HOME}/Ascend/cann" 2>/dev/null || echo unchanged)"
echo "activate: source ${SET_ENV}"
# smoke: symbol that blocked 9.0
# shellcheck disable=SC1090
source "${SET_ENV}"
LIB="${ASCEND_HOME_PATH:-${CANN91}}/lib64/libruntime.so"
if [[ -f "${LIB}" ]]; then
  # Prefer readelf --dyn-syms (more reliable than nm|grep under pipefail)
  if readelf --dyn-syms "${LIB}" 2>/dev/null | grep -F 'rtFunctionGetMetaInfoSize' >/dev/null; then
    echo "ABI smoke: rtFunctionGetMetaInfoSize PRESENT in ${LIB}"
  else
    echo "ABI smoke: rtFunctionGetMetaInfoSize NOT found in ${LIB} (may still work via other .so)"
    readelf --dyn-syms "${LIB}" 2>/dev/null | grep -F 'rtFunctionGetMetaInfo' || true
  fi
fi
which ccec 2>/dev/null && ccec --version | head -2 || true
