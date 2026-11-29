#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

MIN_DISK_GB="${MIN_DISK_GB:-3}"
RECOMMENDED_DISK_GB="${RECOMMENDED_DISK_GB:-6}"
WITH_WEB=0
ALLOW_MISSING_ENGINE_RUNTIME=0
SKIP_ENGINE_BUILD=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --with-web)
      WITH_WEB=1
      shift
      ;;
    --allow-missing-engine-runtime)
      ALLOW_MISSING_ENGINE_RUNTIME=1
      shift
      ;;
    --skip-engine-build)
      SKIP_ENGINE_BUILD=1
      shift
      ;;
    *)
      echo "Usage: $0 [--with-web] [--allow-missing-engine-runtime] [--skip-engine-build]" >&2
      exit 1
      ;;
  esac
done

profile_has() {
  local needle="$1"
  local item
  IFS=',' read -r -a _profiles <<<"${SPRING_PROFILES_ACTIVE}"
  for item in "${_profiles[@]}"; do
    item="${item//[[:space:]]/}"
    if [[ "${item}" == "${needle}" ]]; then
      return 0
    fi
  done
  return 1
}

validate_runtime_profile_contract() {
  local app_env="${APP_ENV}"
  case "${app_env}" in
    local)
      if ! profile_has prd || ! profile_has local; then
        echo "APP_ENV=local requires SPRING_PROFILES_ACTIVE to include both 'prd' and 'local'." >&2
        exit 1
      fi
      ;;
    prd|uat)
      if ! profile_has prd; then
        echo "APP_ENV=${app_env} requires SPRING_PROFILES_ACTIVE to include 'prd'." >&2
        exit 1
      fi
      ;;
    *)
      echo "Invalid APP_ENV=${app_env}. Use one of: local, uat, prd." >&2
      exit 1
      ;;
  esac

  case "${LAVIC_RUNTIME_MODE:-}" in
    "")
      ;;
    local)
      if [[ "${APP_ENV}" != "local" ]]; then
        echo "LAVIC_RUNTIME_MODE=local requires APP_ENV=local." >&2
        exit 1
      fi
      ;;
    cloud)
      if [[ "${APP_ENV}" == "local" ]]; then
        echo "LAVIC_RUNTIME_MODE=cloud cannot be used with APP_ENV=local." >&2
        exit 1
      fi
      ;;
    *)
      echo "Invalid LAVIC_RUNTIME_MODE=${LAVIC_RUNTIME_MODE}. Use one of: local, cloud." >&2
      exit 1
      ;;
  esac
}

resolve_java_bin() {
  if [[ -n "${JAVA_HOME:-}" ]]; then
    if [[ -x "${JAVA_HOME}/bin/java" ]]; then
      printf '%s\n' "${JAVA_HOME}/bin/java"
      return 0
    fi
    echo "JAVA_HOME is set but invalid: ${JAVA_HOME}/bin/java not found or not executable." >&2
    return 1
  fi

  if command -v java >/dev/null 2>&1; then
    command -v java
    return 0
  fi

  echo "Command not found: java" >&2
  return 1
}

java_major_version() {
  local java_bin="$1"
  local version_line
  local version_token
  local major

  version_line="$("${java_bin}" -version 2>&1 | head -n1 || true)"
  version_token="$(sed -E 's/.*version "([^"]+)".*/\1/' <<<"${version_line}")"
  if [[ -z "${version_token}" || "${version_token}" == "${version_line}" ]]; then
    version_token="$(awk -F\" '/version/ {print $2; exit}' <<<"$("${java_bin}" -version 2>&1 || true)")"
  fi
  if [[ -z "${version_token}" ]]; then
    return 1
  fi

  if [[ "${version_token}" == 1.* ]]; then
    major="${version_token#1.}"
    major="${major%%.*}"
  else
    major="${version_token%%.*}"
  fi

  if [[ ! "${major}" =~ ^[0-9]+$ ]]; then
    return 1
  fi
  printf '%s\n' "${major}"
}

require_java_11() {
  local java_bin
  local java_major
  local version_line

  java_bin="$(resolve_java_bin)" || exit 1
  java_major="$(java_major_version "${java_bin}" || true)"
  version_line="$("${java_bin}" -version 2>&1 | head -n1 || true)"
  if [[ -z "${java_major}" ]]; then
    echo "Failed to parse Java version from: ${java_bin}" >&2
    echo "java -version: ${version_line}" >&2
    exit 1
  fi

  if [[ "${java_major}" != "11" ]]; then
    echo "Unsupported Java runtime for local backend build: ${version_line}" >&2
    echo "Detected java binary: ${java_bin}" >&2
    echo "Java 11 is required. Set JAVA_HOME to a JDK 11 installation (for example /usr/lib/jvm/java-1.11.0-openjdk-amd64)." >&2
    exit 1
  fi
}

meminfo_kb() {
  local key="$1"
  awk -v key="${key}" '$1 == key ":" { print $2; exit }' /proc/meminfo 2>/dev/null
}

validate_arm64_native_memory_budget() {
  local min_total_gb="${ARM64_NATIVE_MIN_TOTAL_MEM_GB:-8}"
  local recommended_total_gb="${ARM64_NATIVE_RECOMMENDED_TOTAL_MEM_GB:-12}"
  local min_total_kb=$((min_total_gb * 1024 * 1024))
  local recommended_total_kb=$((recommended_total_gb * 1024 * 1024))
  local mem_total_kb
  local swap_total_kb
  local total_budget_kb
  local total_budget_gb

  if [[ "${SKIP_ENGINE_BUILD}" == "1" ]]; then
    return 0
  fi

  if [[ "${TARGET_ARCH}:${BUILD_MODE}" != "arm64:native" ]]; then
    return 0
  fi

  mem_total_kb="$(meminfo_kb MemTotal || true)"
  swap_total_kb="$(meminfo_kb SwapTotal || true)"
  mem_total_kb="${mem_total_kb:-0}"
  swap_total_kb="${swap_total_kb:-0}"

  if [[ ! "${mem_total_kb}" =~ ^[0-9]+$ || ! "${swap_total_kb}" =~ ^[0-9]+$ ]]; then
    echo "[WARN] Could not determine host RAM/swap budget for arm64 native engine build." >&2
    echo "[WARN] If this host is small, prefer BUILD_JOBS=1 and additional swap before running start-all.sh." >&2
    return 0
  fi

  total_budget_kb=$((mem_total_kb + swap_total_kb))
  total_budget_gb=$((total_budget_kb / 1024 / 1024))

  if (( total_budget_kb < min_total_kb )); then
    echo "Low memory budget for arm64 native engine build: detected about ${total_budget_gb}GiB total RAM+swap." >&2
    echo "Minimum required before local startup is ${min_total_gb}GiB total RAM+swap." >&2
    echo "Recommended recovery:" >&2
    echo "  BUILD_JOBS=1 ./scripts/dev/start-all.sh" >&2
    echo "  sudo fallocate -l 8G /swap.lavic && sudo chmod 600 /swap.lavic && sudo mkswap /swap.lavic && sudo swapon /swap.lavic" >&2
    if [[ "${LAVIC_IGNORE_ARM64_MEMORY_CHECK:-0}" == "1" ]]; then
      echo "[WARN] LAVIC_IGNORE_ARM64_MEMORY_CHECK=1 set; continuing despite low memory budget." >&2
      return 0
    fi
    echo "Set LAVIC_IGNORE_ARM64_MEMORY_CHECK=1 only if you intentionally want to continue." >&2
    exit 1
  fi

  if (( total_budget_kb < recommended_total_kb )); then
    echo "[WARN] arm64 native engine build has only about ${total_budget_gb}GiB total RAM+swap." >&2
    echo "[WARN] Recommended budget is ${recommended_total_gb}GiB or more." >&2
    echo "[WARN] Prefer BUILD_JOBS=1 and additional swap if compilation is killed by the kernel." >&2
  fi
}

require_cmd docker
require_cmd mvn
require_java_11
if [[ "${WITH_WEB}" == "1" ]]; then
  require_cmd npm
fi

if [[ "${SKIP_ENGINE_BUILD}" != "1" ]]; then
  require_cmd git
fi

require_compose

if ! docker ps >/dev/null 2>&1; then
  echo "Docker daemon is not reachable for this user." >&2
  echo "Run: sudo usermod -aG docker \$USER && newgrp docker" >&2
  exit 1
fi

avail_kb="$(df --output=avail -k / | tail -n 1 | tr -d '[:space:]')"
min_kb="$((MIN_DISK_GB * 1024 * 1024))"
if [[ "${avail_kb}" -lt "${min_kb}" ]]; then
  echo "Low disk space on /: need >= ${MIN_DISK_GB}GB free before full-debug bootstrap." >&2
  df -h /
  exit 1
fi

recommended_kb="$((RECOMMENDED_DISK_GB * 1024 * 1024))"
if [[ "${avail_kb}" -lt "${recommended_kb}" ]]; then
  echo "[WARN] Free disk is below recommended ${RECOMMENDED_DISK_GB}GB; engine rebuild may fail." >&2
fi

required_env=(
  MONGO_INITDB_ROOT_PASSWORD
  MONGO_APP_PASSWORD
  MINIO_ROOT_PASSWORD
  NEO4J_PASSWORD
  REDIS_PASSWORD
  JWT_SECRET
  SPRING_PROFILES_ACTIVE
  APP_ENV
  LAVIC_SERVICE_DATA_DIR
  GAEACTOR_WORK_DIR
  GAEACTOR_START_SCRIPT
  GAEACTOR_KILL_SCRIPT
)

if [[ "${SKIP_ENGINE_BUILD}" != "1" ]]; then
  required_env+=(
    BRANCH_NAME
    BUILD_NUMBER
    WORKSPACE_ROOT
    GAEACTOR_BUILD_REPO_DIR
  )
fi

for key in "${required_env[@]}"; do
  require_env "${key}"
done

if [[ -n "${THIRD_DIR:-}" || -n "${THIRD_DIR_ARM64:-}" ]]; then
  echo "THIRD_DIR and THIRD_DIR_ARM64 are no longer supported." >&2
  echo "Use THIRD_TARBALL and THIRD_TARBALL_ARM64 for third-party dependency overrides." >&2
  exit 1
fi

if ! validate_host_target_mode_combination; then
  exit 1
fi

validate_runtime_profile_contract
validate_arm64_native_memory_budget

if [[ "${LAVIC_RUNTIME_ROOT}" == *"/path/to/"* ]]; then
  echo "LAVIC_RUNTIME_ROOT still uses placeholder path: ${LAVIC_RUNTIME_ROOT}" >&2
  exit 1
fi

if [[ "${GAEACTOR_WORK_DIR}" == *"/path/to/"* ]]; then
  echo "GAEACTOR_WORK_DIR still uses placeholder path: ${GAEACTOR_WORK_DIR}" >&2
  exit 1
fi

if [[ "${LAVIC_SERVICE_DATA_DIR}" == *"/path/to/"* ]]; then
  echo "LAVIC_SERVICE_DATA_DIR still uses placeholder path: ${LAVIC_SERVICE_DATA_DIR}" >&2
  exit 1
fi

if [[ "${LAVIC_ALLOW_NONSTANDARD_PATHS:-0}" != "1" ]]; then
  require_path_within "${LAVIC_SERVICE_DATA_DIR}" "${LAVIC_RUNTIME_ROOT}" "LAVIC_SERVICE_DATA_DIR"
  require_path_within "${GAEACTOR_WORK_DIR}" "${LAVIC_RUNTIME_ROOT}" "GAEACTOR_WORK_DIR"
  require_path_within "${GAEACTOR_START_SCRIPT}" "${LAVIC_RUNTIME_ROOT}" "GAEACTOR_START_SCRIPT"
  require_path_within "${GAEACTOR_KILL_SCRIPT}" "${LAVIC_RUNTIME_ROOT}" "GAEACTOR_KILL_SCRIPT"
else
  echo "[WARN] LAVIC_ALLOW_NONSTANDARD_PATHS=1: skip runtime path boundary checks."
fi

if [[ "${SKIP_ENGINE_BUILD}" != "1" ]]; then
  if [[ "${WORKSPACE_ROOT}" == *"/path/to/"* ]]; then
    echo "WORKSPACE_ROOT still uses placeholder path: ${WORKSPACE_ROOT}" >&2
    exit 1
  fi

  if [[ "${GAEACTOR_BUILD_REPO_DIR}" == *"/path/to/"* ]]; then
    echo "GAEACTOR_BUILD_REPO_DIR still uses placeholder path: ${GAEACTOR_BUILD_REPO_DIR}" >&2
    exit 1
  fi

  if [[ ! -d "${WORKSPACE_ROOT}" ]]; then
    echo "WORKSPACE_ROOT does not exist: ${WORKSPACE_ROOT}" >&2
    exit 1
  fi

  if [[ ! -d "${GAEACTOR_BUILD_REPO_DIR}" ]]; then
    echo "GAEACTOR_BUILD_REPO_DIR does not exist: ${GAEACTOR_BUILD_REPO_DIR}" >&2
    exit 1
  fi

  workspace_root_real="$(cd "${WORKSPACE_ROOT}" && pwd -P)"
  gaeactor_build_repo_real="$(cd "${GAEACTOR_BUILD_REPO_DIR}" && pwd -P)"
  if [[ "${gaeactor_build_repo_real}" != "${workspace_root_real}" && "${gaeactor_build_repo_real}" != "${workspace_root_real}/"* ]]; then
    echo "GAEACTOR_BUILD_REPO_DIR must be inside WORKSPACE_ROOT for docker bind mount to work." >&2
    echo "WORKSPACE_ROOT=${WORKSPACE_ROOT}" >&2
    echo "GAEACTOR_BUILD_REPO_DIR=${GAEACTOR_BUILD_REPO_DIR}" >&2
    exit 1
  fi

  if [[ ! -f "${GAEACTOR_BUILD_REPO_DIR}/scripts/build_packages.sh" ]]; then
    echo "Invalid GAEACTOR_BUILD_REPO_DIR (missing scripts/build_packages.sh): ${GAEACTOR_BUILD_REPO_DIR}" >&2
    exit 1
  fi
fi

if ! ensure_service_data_runtime_dirs; then
  echo "Failed to initialize runtime serviceData directories under ${LAVIC_SERVICE_DATA_DIR}" >&2
  exit 1
fi

if [[ "${ALLOW_MISSING_ENGINE_RUNTIME}" == "1" ]]; then
  if [[ ! -x "${GAEACTOR_START_SCRIPT}" || ! -x "${GAEACTOR_KILL_SCRIPT}" ]]; then
    echo "[INFO] Engine runtime scripts not found yet; expected on fresh bootstrap before extraction."
  fi
else
  if [[ ! -x "${GAEACTOR_START_SCRIPT}" ]]; then
    echo "GAEACTOR_START_SCRIPT is missing or not executable: ${GAEACTOR_START_SCRIPT}" >&2
    exit 1
  fi

  if [[ ! -x "${GAEACTOR_KILL_SCRIPT}" ]]; then
    echo "GAEACTOR_KILL_SCRIPT is missing or not executable: ${GAEACTOR_KILL_SCRIPT}" >&2
    exit 1
  fi
fi

if [[ "${SKIP_ENGINE_BUILD}" != "1" ]]; then
  if ! ensure_gaeactor_build_base_image "${GAEACTOR_BUILD_BASE_IMAGE}"; then
    exit 1
  fi
fi

echo "Preflight checks passed."
