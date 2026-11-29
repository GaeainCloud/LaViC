#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

if [[ "${BUILD_MODE}" != "native" ]]; then
  echo "TARGET_ARCH=${TARGET_ARCH} BUILD_MODE=${BUILD_MODE} is package-build mode." >&2
  echo "Local runtime extraction is supported only for native builds." >&2
  echo "Use ./scripts/dev/build-engine.sh to produce package artifacts in cross mode." >&2
  exit 1
fi

if ! validate_host_target_mode_combination; then
  exit 1
fi

target_arch="${TARGET_ARCH}"

GAEACTOR_BUILD_REPO_DIR="${GAEACTOR_BUILD_REPO_DIR:-${LAVIC_WORKSPACE_ROOT}/gaeactor-build}"
require_env GAEACTOR_WORK_DIR
require_env GAEACTOR_START_SCRIPT
require_env GAEACTOR_KILL_SCRIPT

dist_dir="${GAEACTOR_BUILD_REPO_DIR}/dist"
if [[ ! -d "${dist_dir}" ]]; then
  echo "Missing dist directory: ${dist_dir}" >&2
  exit 1
fi

latest_release_tar="$(ls -1 "${dist_dir}"/gaeactor_release_*_linux_${target_arch}.tar.gz 2>/dev/null | sort -V | tail -n 1 || true)"
if [[ -z "${latest_release_tar}" && "${target_arch}" == "amd64" ]]; then
  while IFS= read -r candidate; do
    if [[ "$(basename "${candidate}")" != *"_linux_"* ]]; then
      latest_release_tar="${candidate}"
    fi
  done < <(ls -1 "${dist_dir}"/gaeactor_release_*.tar.gz 2>/dev/null | sort -V)
fi
if [[ -z "${latest_release_tar}" ]]; then
  echo "No release tarball found in ${dist_dir}" >&2
  exit 1
fi

# Expected layout:
#   ${extract_root}/gaeactor_linux_<arch>/gaeactor_linux/run_group_cmd.sh
bundle_dir="$(dirname "${GAEACTOR_WORK_DIR}")"
extract_root="$(dirname "${bundle_dir}")"

require_path_within "${extract_root}" "${LAVIC_RUNTIME_ROOT}" "GAEACTOR extract root"
require_path_within "${bundle_dir}" "${LAVIC_RUNTIME_ROOT}" "GAEACTOR bundle directory"
ensure_no_active_non_static_gaeactor_processes "prepare engine runtime"

mkdir -p "${extract_root}"
rm -rf "${bundle_dir}"

tar -zxf "${latest_release_tar}" -C "${extract_root}"

if [[ ! -f "${GAEACTOR_START_SCRIPT}" || ! -f "${GAEACTOR_KILL_SCRIPT}" ]]; then
  echo "Extracted runtime does not match configured paths." >&2
  echo "Expected start script: ${GAEACTOR_START_SCRIPT}" >&2
  echo "Expected kill script: ${GAEACTOR_KILL_SCRIPT}" >&2
  echo "Tarball used: ${latest_release_tar}" >&2
  exit 1
fi

chmod +x "${GAEACTOR_START_SCRIPT}" "${GAEACTOR_KILL_SCRIPT}" || true
echo "Prepared engine runtime from ${latest_release_tar}"
