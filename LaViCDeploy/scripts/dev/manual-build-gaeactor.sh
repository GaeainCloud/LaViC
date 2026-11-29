#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

jobs="${BUILD_JOBS:-}"
jobs_explicit=0
if [[ -n "${BUILD_JOBS:-}" ]]; then
  jobs_explicit=1
fi
targets="${BUILD_PACKAGE_TARGETS:-Release}"
low_memory_mode=0

meminfo_kb() {
  local key="$1"
  awk -v key="${key}" '$1 == key ":" { print $2; exit }' /proc/meminfo 2>/dev/null
}

recommend_jobs() {
  local mem_total_kb
  local swap_total_kb
  local total_budget_kb

  mem_total_kb="$(meminfo_kb MemTotal || true)"
  swap_total_kb="$(meminfo_kb SwapTotal || true)"
  mem_total_kb="${mem_total_kb:-0}"
  swap_total_kb="${swap_total_kb:-0}"

  if [[ ! "${mem_total_kb}" =~ ^[0-9]+$ || ! "${swap_total_kb}" =~ ^[0-9]+$ ]]; then
    printf '%s\n' "4"
    return 0
  fi

  total_budget_kb=$((mem_total_kb + swap_total_kb))
  if (( total_budget_kb <= 12 * 1024 * 1024 )); then
    printf '%s\n' "1"
  elif (( total_budget_kb <= 16 * 1024 * 1024 )); then
    printf '%s\n' "2"
  else
    printf '%s\n' "4"
  fi
}

warn_if_low_memory_with_infra() {
  local infra_count
  infra_count="$(docker ps --format '{{.Names}}' | grep -Ec '^lavic-dev-(mongo|nacos|minio|neo4j)$' || true)"
  if [[ "${infra_count}" =~ ^[0-9]+$ ]] && (( infra_count > 0 )); then
    cat >&2 <<'EOF'
[WARN] LaViC infra containers are running during engine build.
[WARN] On an 8G VM this often triggers severe memory pressure or hard resets.
[WARN] Prefer stopping infra first, then build gaeactor, then start with:
[WARN]   ./scripts/dev/start-all.sh --skip-engine-build
EOF
  fi
}

usage() {
  cat <<'EOF'
Usage: ./scripts/dev/manual-build-gaeactor.sh [--jobs N] [--targets Release|Debug|Release,Debug] [--low-memory]

Manual gaeactor build wrapper for local development.
Defaults:
  BUILD_JOBS is auto-selected from RAM+swap budget
  BUILD_PACKAGE_TARGETS=Release

Examples:
  ./scripts/dev/manual-build-gaeactor.sh
  ./scripts/dev/manual-build-gaeactor.sh --low-memory
  ./scripts/dev/manual-build-gaeactor.sh --jobs 4 --targets Release,Debug
  TARGET_ARCH=arm64 BUILD_MODE=cross ./scripts/dev/manual-build-gaeactor.sh --targets Release
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --jobs)
      jobs="${2:-}"
      jobs_explicit=1
      shift 2
      ;;
    --targets)
      targets="${2:-}"
      shift 2
      ;;
    --low-memory)
      low_memory_mode=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "Unknown argument: $1" >&2
      usage >&2
      exit 1
      ;;
  esac
done

if [[ "${low_memory_mode}" == "1" && "${jobs_explicit}" != "1" ]]; then
  jobs="1"
elif [[ -z "${jobs}" ]]; then
  jobs="$(recommend_jobs)"
fi

if [[ -z "${jobs}" || ! "${jobs}" =~ ^[1-9][0-9]*$ ]]; then
  echo "Invalid --jobs value: ${jobs:-<empty>}. Use a positive integer." >&2
  exit 1
fi

require_cmd docker
require_env BRANCH_NAME
require_env BUILD_NUMBER

if ! validate_host_target_mode_combination; then
  exit 1
fi

if ! docker info >/dev/null 2>&1; then
  echo "Docker daemon is not reachable for the current shell." >&2
  echo "If you just joined the docker group, open a new shell or run the script with: sg docker -c './scripts/dev/manual-build-gaeactor.sh'" >&2
  exit 1
fi

warn_if_low_memory_with_infra

echo "Manual gaeactor build:"
echo "  TARGET_ARCH=${TARGET_ARCH}"
echo "  BUILD_MODE=${BUILD_MODE}"
echo "  BUILD_PACKAGE_TARGETS=${targets}"
echo "  BUILD_JOBS=${jobs}"
if [[ "${low_memory_mode}" == "1" ]]; then
  echo "  LOW_MEMORY_MODE=1"
fi

BUILD_JOBS="${jobs}" BUILD_PACKAGE_TARGETS="${targets}" "${SCRIPT_DIR}/build-engine.sh"
