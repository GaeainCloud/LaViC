#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

require_cmd docker
require_env BRANCH_NAME
require_env BUILD_NUMBER
if ! validate_host_target_mode_combination; then
  exit 1
fi

USE_LOCAL_SOURCES="${USE_LOCAL_SOURCES:-1}"

if [[ -n "${THIRD_DIR:-}" || -n "${THIRD_DIR_ARM64:-}" ]]; then
  echo "THIRD_DIR and THIRD_DIR_ARM64 are no longer supported." >&2
  echo "Use THIRD_TARBALL and THIRD_TARBALL_ARM64 instead." >&2
  exit 1
fi

if [[ ! -f "${GAEACTOR_BUILD_REPO_DIR}/scripts/build_packages.sh" ]]; then
  echo "gaeactor-build repo not found at ${GAEACTOR_BUILD_REPO_DIR}" >&2
  exit 1
fi

if ! ensure_gaeactor_build_base_image "${GAEACTOR_BUILD_BASE_IMAGE}"; then
  exit 1
fi

docker_volume_args=(
  -v "${WORKSPACE_ROOT}:${WORKSPACE_ROOT}"
)

# A linked Git worktree stores only a pointer in WORKSPACE_ROOT/.git; the
# referenced metadata lives under the main repository's common Git directory.
# Mount that directory read-only at the same absolute path so write_version.sh
# can resolve the monorepo commit from inside the build container.
git_common_dir="$(git -C "${WORKSPACE_ROOT}" rev-parse --path-format=absolute --git-common-dir 2>/dev/null || true)"
if [[ -n "${git_common_dir}" ]]; then
  case "${git_common_dir}" in
    "${WORKSPACE_ROOT}"|"${WORKSPACE_ROOT}"/*)
      ;;
    *)
      docker_volume_args+=(
        -v "${git_common_dir}:${git_common_dir}:ro"
      )
      ;;
  esac
fi

docker run --rm \
  -e BRANCH_NAME \
  -e BUILD_NUMBER \
  -e "TARGET_ARCH=${TARGET_ARCH}" \
  -e "BUILD_MODE=${BUILD_MODE}" \
  -e BUILD_PACKAGE_TARGETS \
  -e CLEAN_BUILD_DIR \
  -e LOW_MEMORY_MODE \
  -e "USE_LOCAL_SOURCES=${USE_LOCAL_SOURCES}" \
  -e "WORKSPACE_ROOT=${WORKSPACE_ROOT}" \
  -e THIRD_CACHE_ROOT \
  -e HTTP_PROXY \
  -e HTTPS_PROXY \
  -e NO_PROXY \
  -e http_proxy \
  -e https_proxy \
  -e no_proxy \
  -e VERSION_MAJOR \
  -e VERSION_MINOR \
  -e VERSION_REVISION \
  -e THIRD_TARBALL \
  -e THIRD_TARBALL_ARM64 \
  -e SKIP_THIRD_ARCH_AUDIT \
  -e EMPTY_TARBALL \
  -e EMPTY_TARBALL_ARM64 \
  -e QT_PATH \
  -e QT_PATH_ARM64 \
  -e CMAKE_TOOLCHAIN_FILE_ARM64 \
  -e BUILD_JOBS \
  "${docker_volume_args[@]}" \
  -w "${GAEACTOR_BUILD_REPO_DIR}" \
  "${GAEACTOR_BUILD_BASE_IMAGE}" \
  bash -lc 'bash scripts/build_packages.sh'

echo "Engine packages built for TARGET_ARCH=${TARGET_ARCH} BUILD_MODE=${BUILD_MODE}."
echo "Artifacts: ${GAEACTOR_BUILD_REPO_DIR}/dist"
if [[ "${TARGET_ARCH}" == "arm64" && "${BUILD_MODE}" == "cross" ]]; then
  echo "ARM build is package-only in local flow; deploy arm64 tarballs on ARM host for runtime verification."
fi
