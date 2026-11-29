#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

WITH_WEB=1
SKIP_ENGINE_BUILD=0
WITH_ENGINE_DEBUG=0
LOW_MEMORY_MODE=0

build_engine_if_needed() {
  if [[ "${SKIP_ENGINE_BUILD}" == "1" ]]; then
    return 0
  fi

  local build_targets="Release"
  if [[ "${WITH_ENGINE_DEBUG}" == "1" ]]; then
    build_targets="Release,Debug"
  fi

  echo "Engine build targets: ${build_targets}"
  BUILD_PACKAGE_TARGETS="${build_targets}" "${SCRIPT_DIR}/build-engine.sh"
  "${SCRIPT_DIR}/prepare-engine-runtime.sh"
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --without-web)
      WITH_WEB=0
      shift
      ;;
    --with-web)
      WITH_WEB=1
      shift
      ;;
    --skip-engine-build)
      SKIP_ENGINE_BUILD=1
      shift
      ;;
    --with-engine-debug)
      WITH_ENGINE_DEBUG=1
      shift
      ;;
    --low-memory)
      LOW_MEMORY_MODE=1
      shift
      ;;
    *)
      echo "Usage: $0 [--without-web] [--skip-engine-build] [--with-engine-debug] [--low-memory]" >&2
      exit 1
      ;;
  esac
done

if [[ "${BUILD_MODE}" != "native" ]]; then
  cat >&2 <<'EOF'
start-all.sh is for local native runtime flow only.
Current BUILD_MODE indicates package-build mode.

Use build-engine.sh for package artifacts only:
  ./scripts/dev/build-engine.sh

For local runtime startup on this machine, set:
  TARGET_ARCH=<host arch>
  BUILD_MODE=native
Then rerun start-all.sh.
EOF
  exit 1
fi

if ! validate_host_target_mode_combination; then
  exit 1
fi

if [[ "${LOW_MEMORY_MODE}" == "1" && "${SKIP_ENGINE_BUILD}" != "1" && -z "${BUILD_JOBS:-}" ]]; then
  export BUILD_JOBS=1
  echo "Low-memory mode enabled: defaulting BUILD_JOBS=1."
fi

preflight_args=()
if [[ "${WITH_WEB}" == "1" ]]; then
  preflight_args+=(--with-web)
fi
if [[ "${SKIP_ENGINE_BUILD}" == "1" ]]; then
  preflight_args+=(--skip-engine-build)
else
  preflight_args+=(--allow-missing-engine-runtime)
fi
"${SCRIPT_DIR}/preflight.sh" "${preflight_args[@]}"

if [[ "${LOW_MEMORY_MODE}" == "1" && "${SKIP_ENGINE_BUILD}" != "1" ]]; then
  echo "Low-memory mode: stopping infra before engine build to free RAM."
  "${SCRIPT_DIR}/down-infra.sh" >/dev/null 2>&1 || true
  build_engine_if_needed
  "${SCRIPT_DIR}/up-infra.sh"
else
  "${SCRIPT_DIR}/up-infra.sh"
  build_engine_if_needed
fi

"${SCRIPT_DIR}/run-static-engine.sh"
"${SCRIPT_DIR}/run-backend.sh" all

if [[ "${WITH_WEB}" == "1" ]]; then
  "${SCRIPT_DIR}/run-web.sh" --background
  CHECK_WEB_DEV=1 "${SCRIPT_DIR}/smoke.sh"
else
  "${SCRIPT_DIR}/smoke.sh"
fi

echo "Full-debug stack started."
