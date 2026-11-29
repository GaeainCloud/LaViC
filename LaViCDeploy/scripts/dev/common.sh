#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"
ENV_FILE="${LAVIC_DEV_ENV_FILE:-${PROJECT_DIR}/.env.dev}"
COMPOSE_FILE="${LAVIC_DEV_INFRA_COMPOSE_FILE:-${PROJECT_DIR}/docker-compose.dev-infra.yml}"

if [[ ! -f "${ENV_FILE}" ]]; then
  echo "Missing ${ENV_FILE}. Copy .env.dev.example to .env.dev first." >&2
  exit 1
fi

# Load .env defaults but keep explicit caller overrides (for example:
# TARGET_ARCH/BUILD_MODE/GAEACTOR_BUILD_BASE_IMAGE passed on command line).
preserve_env_keys=(
  LAVIC_DEV_ENV_FILE
  LAVIC_DEV_INFRA_COMPOSE_FILE
  LAVIC_WORKSPACE_ROOT
  WORKSPACE_ROOT
  GAEACTOR_BUILD_REPO_DIR
  GAEACTOR_BUILD_BASE_IMAGE
  TARGET_ARCH
  BUILD_MODE
  BUILD_PACKAGE_TARGETS
  CLEAN_BUILD_DIR
  LOW_MEMORY_MODE
  USE_LOCAL_SOURCES
  THIRD_CACHE_ROOT
  WEB_NPM_INSTALL_FALLBACK
  STATIC_GAEACTOR_RECLAIM_PORTS
  STATIC_GAEACTOR_FORCE_PORT_RECLAIM
  ALLOW_GAEACTOR_RUNTIME_REDEPLOY_WITH_ACTIVE_GROUPS
  START_MPAR_SAR_SERVICES
  BRANCH_NAME
  BUILD_NUMBER
  VERSION_MAJOR
  VERSION_MINOR
  VERSION_REVISION
  THIRD_TARBALL
  THIRD_TARBALL_ARM64
  SKIP_THIRD_ARCH_AUDIT
  EMPTY_TARBALL
  EMPTY_TARBALL_ARM64
  QT_PATH
  QT_PATH_ARM64
  CMAKE_TOOLCHAIN_FILE_ARM64
  BUILD_JOBS
  GHCR_USERNAME
  GHCR_PAT
  MONGO_IMAGE
  MONGO_PORT
  NACOS_IMAGE
  NACOS_PORT
  MINIO_IMAGE
  MINIO_PORT
  MINIO_CONSOLE_PORT
  NEO4J_IMAGE
  NEO4J_HTTP_PORT
  NEO4J_BOLT_PORT
  HTTP_PROXY
  HTTPS_PROXY
  NO_PROXY
  LAVIC_PREFER_LOOPBACK_PUBLIC_HOST
  LAVIC_WEB_PUBLIC_HOST
  LAVIC_WEB_BASE_URL
  LAVIC_WEB_WS_URL
  LAVIC_WEB_REVIEW_URL
  LAVIC_WEB_GAEA_HUB_URL
  LAVIC_WEB_GAEA_WS_URL
  LAVIC_WEB_GAEA_REVIEW_WS_URL
  LAVIC_WEB_GAEA_MANAGER_WS_URL
  LAVIC_WEB_TO_OUTHER_URL
  LAVIC_WEB_NEO4J_URL
  LAVIC_WEB_CESIUM_ION_TOKEN
  LAVIC_WEB_CESIUM_ION_COMMON_MAP_TOKEN
  LAVIC_WEB_CESIUM_ION_GEO_REGION_TOKEN
  LAVIC_WEB_MAPBOX_ACCESS_TOKEN
  LAVIC_WEB_MAPBOX_OODA_ACCESS_TOKEN
  http_proxy
  https_proxy
  no_proxy
)
declare -A preserve_env_values=()
for key in "${preserve_env_keys[@]}"; do
  if [[ "${!key+x}" == "x" ]]; then
    preserve_env_values["${key}"]="${!key}"
  fi
done

set -a
source "${ENV_FILE}"
set +a

for key in "${!preserve_env_values[@]}"; do
  export "${key}=${preserve_env_values[${key}]}"
done
unset key preserve_env_keys preserve_env_values

resolve_runtime_mode() {
  local runtime_mode="${LAVIC_RUNTIME_MODE:-}"
  if [[ -z "${runtime_mode}" ]]; then
    return 0
  fi

  case "${runtime_mode}" in
    local)
      : "${SPRING_PROFILES_ACTIVE:=prd,local}"
      : "${APP_ENV:=local}"
      ;;
    cloud)
      : "${SPRING_PROFILES_ACTIVE:=prd}"
      : "${APP_ENV:=prd}"
      ;;
    *)
      echo "Invalid LAVIC_RUNTIME_MODE: ${runtime_mode}. Use one of: local, cloud." >&2
      exit 1
      ;;
  esac
}

derive_runtime_defaults() {
  if [[ -z "${SPRING_PROFILES_ACTIVE:-}" && -z "${APP_ENV:-}" ]]; then
    SPRING_PROFILES_ACTIVE="prd,local"
    APP_ENV="local"
    return 0
  fi

  if [[ -z "${SPRING_PROFILES_ACTIVE:-}" ]]; then
    case "${APP_ENV:-}" in
      local) SPRING_PROFILES_ACTIVE="prd,local" ;;
      prd|uat) SPRING_PROFILES_ACTIVE="prd" ;;
    esac
  fi

  if [[ -z "${APP_ENV:-}" ]]; then
    if [[ "${SPRING_PROFILES_ACTIVE:-}" == *local* ]]; then
      APP_ENV="local"
    else
      APP_ENV="prd"
    fi
  fi
}

derive_backend_credential_defaults() {
  : "${NEO4J_APP_USERNAME:=neo4j}"
  if [[ -z "${NEO4J_APP_PASSWORD:-}" && -n "${NEO4J_PASSWORD:-}" ]]; then
    NEO4J_APP_PASSWORD="${NEO4J_PASSWORD}"
  fi

  export NEO4J_APP_USERNAME
  export NEO4J_APP_PASSWORD
}

resolve_runtime_mode
derive_runtime_defaults
derive_backend_credential_defaults

normalize_target_arch() {
  case "$1" in
    amd64|x86_64)
      printf '%s\n' "amd64"
      ;;
    arm64|aarch64)
      printf '%s\n' "arm64"
      ;;
    *)
      return 1
      ;;
  esac
}

is_loopback_host() {
  local host="${1:-}"

  case "${host}" in
    ""|localhost|127.0.0.1|::1)
      return 0
      ;;
  esac

  return 1
}

extract_url_host() {
  local raw="${1:-}"
  raw="${raw#*://}"
  raw="${raw%%/*}"
  raw="${raw%%:*}"
  printf '%s\n' "${raw}"
}

extract_host_port_host() {
  local raw="${1:-}"
  raw="${raw%%:*}"
  printf '%s\n' "${raw}"
}

detect_non_loopback_host_ip() {
  local candidate=""
  local token

  if command -v hostname >/dev/null 2>&1; then
    for token in $(hostname -I 2>/dev/null || true); do
      if [[ "${token}" =~ ^([0-9]{1,3}\.){3}[0-9]{1,3}$ ]] && ! is_loopback_host "${token}"; then
        printf '%s\n' "${token}"
        return 0
      fi
    done
  fi

  if command -v ip >/dev/null 2>&1; then
    candidate="$(ip -4 route get 1.1.1.1 2>/dev/null | awk '/src/ {for (i=1;i<=NF;i++) if ($i == "src") {print $(i+1); exit}}')"
    if [[ -n "${candidate}" ]] && ! is_loopback_host "${candidate}"; then
      printf '%s\n' "${candidate}"
      return 0
    fi

    candidate="$(ip -o -4 addr show scope global 2>/dev/null | awk '{split($4, a, "/"); print a[1]; exit}')"
    if [[ -n "${candidate}" ]] && ! is_loopback_host "${candidate}"; then
      printf '%s\n' "${candidate}"
      return 0
    fi
  fi

  return 1
}

derive_public_network_defaults() {
  local prefer_loopback="${LAVIC_PREFER_LOOPBACK_PUBLIC_HOST:-0}"
  local detected_public_host=""
  local review_port="${STATIC_GAEACTOR_HUB_HTTP_PORT:-19088}"
  local manager_http_port="${STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT:-19089}"
  local minio_port="${MINIO_PORT:-9000}"
  local public_ip_host=""
  local minio_host=""
  local review_url_host=""
  local plugins_url_host=""

  if [[ "${prefer_loopback}" != "1" ]]; then
    detected_public_host="$(detect_non_loopback_host_ip || true)"
  fi

  public_ip_host="${LAVIC_PUBLIC_IP:-}"
  if [[ -z "${public_ip_host}" ]] || { [[ "${prefer_loopback}" != "1" ]] && is_loopback_host "${public_ip_host}"; }; then
    if [[ -n "${detected_public_host}" ]]; then
      LAVIC_PUBLIC_IP="${detected_public_host}"
    fi
  fi

  LAVIC_DEV_PUBLIC_HOST="${LAVIC_PUBLIC_IP:-127.0.0.1}"

  minio_host="$(extract_host_port_host "${MINIO_PUBLIC_ENDPOINT:-}")"
  if [[ -z "${MINIO_PUBLIC_ENDPOINT:-}" ]] || { [[ "${prefer_loopback}" != "1" ]] && is_loopback_host "${minio_host}"; }; then
    MINIO_PUBLIC_ENDPOINT="${LAVIC_DEV_PUBLIC_HOST}:${minio_port}"
  fi

  if [[ -z "${STATIC_GAEACTOR_LOCAL_IP:-}" ]] || { [[ "${prefer_loopback}" != "1" ]] && is_loopback_host "${STATIC_GAEACTOR_LOCAL_IP}"; }; then
    if [[ "${prefer_loopback}" == "1" ]]; then
      STATIC_GAEACTOR_LOCAL_IP="127.0.0.1"
    else
      STATIC_GAEACTOR_LOCAL_IP="0.0.0.0"
    fi
  fi

  review_url_host="$(extract_url_host "${GAEACTOR_REVIEW_URL:-}")"
  if [[ -z "${GAEACTOR_REVIEW_URL:-}" ]] || { [[ "${prefer_loopback}" != "1" ]] && is_loopback_host "${review_url_host}"; }; then
    GAEACTOR_REVIEW_URL="http://${LAVIC_DEV_PUBLIC_HOST}:${review_port}"
  fi

  plugins_url_host="$(extract_url_host "${GAEACTOR_GET_PLUGINS_URL:-}")"
  if [[ -z "${GAEACTOR_GET_PLUGINS_URL:-}" ]] || { [[ "${prefer_loopback}" != "1" ]] && is_loopback_host "${plugins_url_host}"; }; then
    GAEACTOR_GET_PLUGINS_URL="http://${LAVIC_DEV_PUBLIC_HOST}:${manager_http_port}/getPlugins"
  fi
}

derive_infra_port_defaults() {
  local nacos_host="127.0.0.1"
  local neo4j_host="127.0.0.1"

  if [[ -n "${NACOS_SERVER_ADDR:-}" ]]; then
    nacos_host="${NACOS_SERVER_ADDR%:*}"
    : "${NACOS_PORT:=${NACOS_SERVER_ADDR##*:}}"
  fi
  : "${NACOS_PORT:=8848}"
  NACOS_SERVER_ADDR="${nacos_host}:${NACOS_PORT}"

  if [[ -n "${NEO4J_URI:-}" ]]; then
    neo4j_host="$(extract_url_host "${NEO4J_URI}")"
  fi
  : "${NEO4J_BOLT_PORT:=7687}"
  NEO4J_URI="bolt://${neo4j_host}:${NEO4J_BOLT_PORT}"

  : "${NEO4J_HTTP_PORT:=7474}"
  : "${MINIO_PORT:=9000}"
  : "${MINIO_CONSOLE_PORT:=9001}"
}

resolve_static_gaeactor_probe_host() {
  local bind_host="${1:-${STATIC_GAEACTOR_LOCAL_IP:-127.0.0.1}}"

  case "${bind_host}" in
    ""|0.0.0.0|::|[::]|::0)
      printf '%s\n' "127.0.0.1"
      ;;
    *)
      printf '%s\n' "${bind_host}"
      ;;
  esac
}

detect_host_arch() {
  local host_arch_raw

  host_arch_raw="$(uname -m 2>/dev/null || true)"
  host_arch_raw="${host_arch_raw:-unknown}"
  normalize_target_arch "${host_arch_raw}" || {
    echo "Unsupported host architecture: ${host_arch_raw}. Use one of: amd64, arm64." >&2
    return 1
  }
}

resolve_target_arch() {
  local target_arch_raw="${TARGET_ARCH:-}"
  local target_arch

  if [[ -z "${target_arch_raw}" ]]; then
    target_arch="$(detect_host_arch)" || exit 1
  else
    target_arch="$(normalize_target_arch "${target_arch_raw}" || true)"
    if [[ -z "${target_arch}" ]]; then
      echo "Unsupported TARGET_ARCH=${target_arch_raw}. Use one of: amd64, arm64." >&2
      exit 1
    fi
  fi

  TARGET_ARCH="${target_arch}"
}

resolve_build_mode() {
  local build_mode="${BUILD_MODE:-native}"

  case "${build_mode}" in
    native|cross)
      BUILD_MODE="${build_mode}"
      ;;
    *)
      echo "Unsupported BUILD_MODE=${build_mode}. Use one of: native, cross." >&2
      exit 1
      ;;
  esac
}

default_gaeactor_build_base_image() {
  case "${TARGET_ARCH}:${BUILD_MODE}" in
    amd64:native)
      printf '%s\n' "ghcr.io/gaeaincloud/gaeactor-build-base:latest"
      ;;
    arm64:native)
      printf '%s\n' "ghcr.io/gaeaincloud/gaeactor-build-base:native-arm64-latest"
      ;;
    arm64:cross)
      printf '%s\n' "ghcr.io/gaeaincloud/gaeactor-build-base:cross-arm64-latest"
      ;;
    *)
      printf '%s\n' "ghcr.io/gaeaincloud/gaeactor-build-base:latest"
      ;;
  esac
}

print_base_image_missing_guidance() {
  local image="${1:-${GAEACTOR_BUILD_BASE_IMAGE}}"

  case "${TARGET_ARCH}:${BUILD_MODE}" in
    amd64:native)
      cat >&2 <<EOF
Pull it from private GHCR first:
  export GHCR_USERNAME=<github_user>
  export GHCR_PAT=<pat_with_read:packages>
  echo "\$GHCR_PAT" | docker login ghcr.io -u "\$GHCR_USERNAME" --password-stdin
  docker pull ${image}

If GHCR access is unavailable, build it locally from gaeactor-build/assets:
  (cd ${GAEACTOR_BUILD_REPO_DIR} && ./scripts/build_base_image.sh)
EOF
      ;;
    arm64:native)
      cat >&2 <<EOF
Pull it from private GHCR first:
  export GHCR_USERNAME=<github_user>
  export GHCR_PAT=<pat_with_read:packages>
  echo "\$GHCR_PAT" | docker login ghcr.io -u "\$GHCR_USERNAME" --password-stdin
  docker pull ${image}

If GHCR access is unavailable, build it locally from gaeactor-build/assets:
  (cd ${GAEACTOR_BUILD_REPO_DIR} && ./scripts/build_base_image_native_arm64.sh)
EOF
      ;;
    arm64:cross)
      cat >&2 <<EOF
Cross-build flow does not assume a published GHCR base image.
Build it locally from gaeactor-build/assets:
  (cd ${GAEACTOR_BUILD_REPO_DIR} && ./scripts/build_base_image_cross.sh)
EOF
      ;;
    *)
      cat >&2 <<EOF
Missing base image remediation:
  export GHCR_USERNAME=<github_user>
  export GHCR_PAT=<pat_with_read:packages>
  echo "\$GHCR_PAT" | docker login ghcr.io -u "\$GHCR_USERNAME" --password-stdin
  docker pull ${image}
EOF
      ;;
  esac
}

docker_login_ghcr_if_configured() {
  if [[ -z "${GHCR_USERNAME:-}" && -z "${GHCR_PAT:-}" ]]; then
    return 0
  fi

  if [[ -z "${GHCR_USERNAME:-}" || -z "${GHCR_PAT:-}" ]]; then
    echo "[WARN] Incomplete GHCR credentials: set both GHCR_USERNAME and GHCR_PAT, or rely on an existing docker login." >&2
    return 0
  fi

  echo "[INFO] Logging into ghcr.io as ${GHCR_USERNAME} for base-image pull." >&2
  if ! printf '%s' "${GHCR_PAT}" | docker login ghcr.io -u "${GHCR_USERNAME}" --password-stdin >/dev/null; then
    echo "GHCR login failed for ${GHCR_USERNAME}@ghcr.io." >&2
    return 1
  fi

  return 0
}

ensure_gaeactor_build_base_image() {
  local image="${1:-${GAEACTOR_BUILD_BASE_IMAGE}}"
  local combo="${TARGET_ARCH}:${BUILD_MODE}"

  if docker image inspect "${image}" >/dev/null 2>&1; then
    return 0
  fi

  echo "Missing base image: ${image}" >&2

  case "${combo}" in
    amd64:native|arm64:native)
      if ! docker_login_ghcr_if_configured; then
        print_base_image_missing_guidance "${image}"
        return 1
      fi

      echo "[INFO] Attempting to pull ${image} from GHCR..." >&2
      if docker pull "${image}"; then
        return 0
      fi

      echo "Failed to pull ${image} from GHCR." >&2
      print_base_image_missing_guidance "${image}"
      return 1
      ;;
    *)
      print_base_image_missing_guidance "${image}"
      return 1
      ;;
  esac
}

validate_host_target_mode_combination() {
  local combo="${BUILD_MODE}:${HOST_ARCH}:${TARGET_ARCH}"

  case "${combo}" in
    native:amd64:amd64|native:arm64:arm64|cross:amd64:arm64)
      return 0
      ;;
    native:*)
      echo "BUILD_MODE=native requires TARGET_ARCH to match the host arch." >&2
      echo "HOST_ARCH=${HOST_ARCH}" >&2
      echo "TARGET_ARCH=${TARGET_ARCH}" >&2
      return 1
      ;;
    cross:*)
      echo "BUILD_MODE=cross is supported only for amd64 hosts building arm64 packages." >&2
      echo "HOST_ARCH=${HOST_ARCH}" >&2
      echo "TARGET_ARCH=${TARGET_ARCH}" >&2
      return 1
      ;;
  esac

  return 1
}

LAVIC_RUNTIME_ROOT="${LAVIC_RUNTIME_ROOT:-${HOME}/.lavic/runtime}"
LAVIC_SERVICE_DATA_DIR="${LAVIC_SERVICE_DATA_DIR:-${LAVIC_RUNTIME_ROOT}/serviceData}"
resolve_target_arch
resolve_build_mode
HOST_ARCH="$(detect_host_arch)" || exit 1
derive_public_network_defaults
derive_infra_port_defaults
GAEACTOR_RUNTIME_ARCH="${GAEACTOR_RUNTIME_ARCH:-${TARGET_ARCH}}"
GAEACTOR_RUNTIME_ARCH="$(normalize_target_arch "${GAEACTOR_RUNTIME_ARCH}" || true)"
if [[ -z "${GAEACTOR_RUNTIME_ARCH}" ]]; then
  echo "Unsupported GAEACTOR_RUNTIME_ARCH=${GAEACTOR_RUNTIME_ARCH:-<empty>}. Use one of: amd64, arm64." >&2
  exit 1
fi
GAEACTOR_WORK_DIR="${GAEACTOR_WORK_DIR:-${LAVIC_RUNTIME_ROOT}/gaeactor/gaeactor_linux_${GAEACTOR_RUNTIME_ARCH}/gaeactor_linux}"
GAEACTOR_START_SCRIPT="${GAEACTOR_START_SCRIPT:-${GAEACTOR_WORK_DIR}/run_group_cmd.sh}"
GAEACTOR_KILL_SCRIPT="${GAEACTOR_KILL_SCRIPT:-${GAEACTOR_WORK_DIR}/kill_process1.sh}"
GAEACTOR_LOG_DIR="${GAEACTOR_LOG_DIR:-${LAVIC_SERVICE_DATA_DIR}/logs}"
START_MPAR_SAR_SERVICES="${START_MPAR_SAR_SERVICES:-0}"
export LAVIC_RUNTIME_ROOT LAVIC_SERVICE_DATA_DIR TARGET_ARCH BUILD_MODE HOST_ARCH
export LAVIC_PUBLIC_IP LAVIC_DEV_PUBLIC_HOST MINIO_PUBLIC_ENDPOINT
export STATIC_GAEACTOR_LOCAL_IP GAEACTOR_REVIEW_URL GAEACTOR_GET_PLUGINS_URL
export GAEACTOR_RUNTIME_ARCH GAEACTOR_WORK_DIR GAEACTOR_START_SCRIPT GAEACTOR_KILL_SCRIPT GAEACTOR_LOG_DIR

# Optional private V1 guard credentials, inherited by static engines and Core's dynamic launchers.
# Keep shell statements out of .env.dev because Docker Compose also parses that file.
if [[ -n "${GAEACTOR_RUNTIME_ENV_FILE:-}" ]]; then
  if [[ ! -r "$GAEACTOR_RUNTIME_ENV_FILE" ]]; then
    echo "Runtime guard environment file is not readable: $GAEACTOR_RUNTIME_ENV_FILE" >&2
    exit 1
  fi
  set -a
  # shellcheck disable=SC1090
  source "$GAEACTOR_RUNTIME_ENV_FILE"
  set +a
fi
export START_MPAR_SAR_SERVICES

ensure_service_data_runtime_dirs() {
  local base_dir="${LAVIC_SERVICE_DATA_DIR:-}"
  local -a required_dirs
  local service_data_seed_dir
  local base_dir_canonical
  local seed_dir_canonical

  if [[ -z "${base_dir}" ]]; then
    return 0
  fi

  if [[ "${base_dir}" == *"/path/to/"* ]]; then
    return 0
  fi

  required_dirs=(
    "${AGENT_EXPORT_DIR:-${base_dir}/agent}"
    "${DOE_DATA_DIR:-${base_dir}/doe/data}"
    "${DOE_RESULT_DIR:-${base_dir}/doe/result}"
    "${DOE_WORK_DIR:-${base_dir}/doe/doe}"
    "${MARKITDOWN_DIR:-${base_dir}/coze/markitdown}"
    "${MODEL_ZIP_DIR:-${base_dir}/coze/model/zip}"
    "${MODEL_TEMP_DIR:-${base_dir}/coze/model/temp}"
    "${GAEACTOR_LOG_DIR:-${base_dir}/logs}"
  )

  service_data_seed_dir="${LAVIC_SERVICE_DATA_SEED_DIR:-${LAVIC_WORKSPACE_ROOT}/LaViCServiceRemix/lavic_core/src/main/resources/serviceData}"
  mkdir -p "${required_dirs[@]}"

  if [[ -d "${service_data_seed_dir}" ]]; then
    base_dir_canonical="$(canonical_path "${base_dir}")"
    seed_dir_canonical="$(canonical_path "${service_data_seed_dir}")"
    if [[ "${base_dir_canonical}" != "${seed_dir_canonical}" ]]; then
      cp -an "${service_data_seed_dir}/." "${base_dir}/" 2>/dev/null || true
    fi
  fi
}

LAVIC_WORKSPACE_ROOT="${LAVIC_WORKSPACE_ROOT:-$(cd "${PROJECT_DIR}/.." && pwd)}"
if [[ -n "${WORKSPACE_ROOT:-}" && "${WORKSPACE_ROOT}" != "${LAVIC_WORKSPACE_ROOT}" ]]; then
  echo "WORKSPACE_ROOT must match LAVIC_WORKSPACE_ROOT when both are set." >&2
  echo "LAVIC_WORKSPACE_ROOT=${LAVIC_WORKSPACE_ROOT}" >&2
  echo "WORKSPACE_ROOT=${WORKSPACE_ROOT}" >&2
  exit 1
fi
WORKSPACE_ROOT="${WORKSPACE_ROOT:-${LAVIC_WORKSPACE_ROOT}}"
GAEACTOR_BUILD_REPO_DIR="${GAEACTOR_BUILD_REPO_DIR:-${WORKSPACE_ROOT}/gaeactor-build}"
GAEACTOR_BUILD_BASE_IMAGE="${GAEACTOR_BUILD_BASE_IMAGE:-$(default_gaeactor_build_base_image)}"
export LAVIC_WORKSPACE_ROOT WORKSPACE_ROOT GAEACTOR_BUILD_REPO_DIR GAEACTOR_BUILD_BASE_IMAGE

DEV_STATE_DIR="${DEV_STATE_DIR:-${LAVIC_RUNTIME_ROOT}/dev-state}"
DEV_LOG_DIR="${DEV_STATE_DIR}/logs"
DEV_PID_DIR="${DEV_STATE_DIR}/pids"
export DEV_STATE_DIR DEV_LOG_DIR DEV_PID_DIR
mkdir -p "${DEV_LOG_DIR}" "${DEV_PID_DIR}"

require_cmd() {
  local name="$1"
  if ! command -v "${name}" >/dev/null 2>&1; then
    echo "Command not found: ${name}" >&2
    exit 1
  fi
}

require_env() {
  local key="$1"
  if [[ -z "${!key:-}" ]]; then
    echo "Required env var is empty: ${key}" >&2
    exit 1
  fi
}

canonical_path() {
  local target="$1"
  if command -v realpath >/dev/null 2>&1; then
    realpath -m "${target}"
    return 0
  fi

  if command -v readlink >/dev/null 2>&1; then
    readlink -m "${target}"
    return 0
  fi

  printf '%s\n' "${target}"
}

is_path_within() {
  local candidate="$1"
  local parent="$2"
  local candidate_canonical
  local parent_canonical

  candidate_canonical="$(canonical_path "${candidate}")"
  parent_canonical="$(canonical_path "${parent}")"

  [[ "${candidate_canonical}" == "${parent_canonical}" || "${candidate_canonical}" == "${parent_canonical}/"* ]]
}

require_path_within() {
  local candidate="$1"
  local parent="$2"
  local label="${3:-path}"

  if ! is_path_within "${candidate}" "${parent}"; then
    echo "Unsafe ${label}: ${candidate}" >&2
    echo "Expected to be under: ${parent}" >&2
    exit 1
  fi
}

run_compose() {
  require_cmd docker
  if docker compose version >/dev/null 2>&1; then
    docker compose --env-file "${ENV_FILE}" -f "${COMPOSE_FILE}" "$@"
    return 0
  fi

  if command -v docker-compose >/dev/null 2>&1 && docker-compose version >/dev/null 2>&1; then
    docker-compose --env-file "${ENV_FILE}" -f "${COMPOSE_FILE}" "$@"
    return 0
  fi

  echo "docker compose plugin or docker-compose command is required." >&2
  exit 1
}

require_compose() {
  require_cmd docker
  if docker compose version >/dev/null 2>&1; then
    return 0
  fi

  if command -v docker-compose >/dev/null 2>&1 && docker-compose version >/dev/null 2>&1; then
    return 0
  fi

  echo "docker compose plugin or docker-compose command is required." >&2
  exit 1
}

wait_for_port() {
  local name="$1"
  local host="$2"
  local port="$3"
  local timeout="${4:-120}"
  local start_ts

  start_ts="$(date +%s)"
  while true; do
    if (echo >"/dev/tcp/${host}/${port}") >/dev/null 2>&1; then
      echo "[OK] ${name} on ${host}:${port}"
      return 0
    fi

    if (( "$(date +%s)" - start_ts >= timeout )); then
      echo "[FAIL] ${name} did not become reachable on ${host}:${port} within ${timeout}s" >&2
      return 1
    fi
    sleep 2
  done
}

LAST_HTTP_STATUS=""
LAST_HTTP_BODY=""

wait_for_http_status() {
  local name="$1"
  local url="$2"
  local expected_status="$3"
  local timeout="${4:-120}"
  local start_ts
  local body_file
  local err_file
  local status=""
  local curl_rc=0

  require_cmd curl

  body_file="$(mktemp)"
  err_file="$(mktemp)"
  start_ts="$(date +%s)"
  LAST_HTTP_STATUS=""
  LAST_HTTP_BODY=""

  while true; do
    status=""
    if status="$(curl -sS -o "${body_file}" -w '%{http_code}' "${url}" 2>"${err_file}")"; then
      LAST_HTTP_STATUS="${status}"
      LAST_HTTP_BODY="$(cat "${body_file}")"
      curl_rc=0
    else
      curl_rc=$?
      LAST_HTTP_STATUS=""
      LAST_HTTP_BODY="$(cat "${err_file}")"
    fi

    if [[ "${status}" == "${expected_status}" ]]; then
      echo "[OK] ${name} at ${url} returned HTTP ${status}"
      rm -f "${body_file}" "${err_file}"
      return 0
    fi

    if (( "$(date +%s)" - start_ts >= timeout )); then
      echo "[FAIL] ${name} did not return HTTP ${expected_status} within ${timeout}s" >&2
      if (( curl_rc == 0 )) && [[ -n "${LAST_HTTP_STATUS}" ]]; then
        echo "Last HTTP status: ${LAST_HTTP_STATUS}" >&2
      fi
      if [[ -n "${LAST_HTTP_BODY}" ]]; then
        echo "Last response body: ${LAST_HTTP_BODY}" >&2
      fi
      rm -f "${body_file}" "${err_file}"
      return 1
    fi

    sleep 2
  done
}

wait_for_nacos_readiness() {
  local host="${1:-127.0.0.1}"
  local port="${2:-8848}"
  local timeout="${3:-120}"

  wait_for_http_status \
    "nacos-readiness" \
    "http://${host}:${port}/nacos/v1/console/health/readiness" \
    "200" \
    "${timeout}"
}

start_background() {
  local name="$1"
  local cmd="$2"
  local log_file="${DEV_LOG_DIR}/${name}.log"
  local pid_file="${DEV_PID_DIR}/${name}.pid"

  if [[ -f "${pid_file}" ]]; then
    local existing_pid
    existing_pid="$(cat "${pid_file}")"
    if kill -0 "${existing_pid}" >/dev/null 2>&1; then
      echo "${name} already running (pid ${existing_pid})."
      return 0
    fi
    rm -f "${pid_file}"
  fi

  # Detach from parent session so services keep running after launcher shell exits.
  if command -v setsid >/dev/null 2>&1; then
    setsid bash -lc "${cmd}" >"${log_file}" 2>&1 < /dev/null &
  else
    nohup bash -lc "${cmd}" >"${log_file}" 2>&1 < /dev/null &
  fi
  echo $! >"${pid_file}"
  echo "Started ${name} (pid $(cat "${pid_file}")), log: ${log_file}"
}

stop_background() {
  local name="$1"
  local pid_file="${DEV_PID_DIR}/${name}.pid"

  if [[ ! -f "${pid_file}" ]]; then
    echo "${name} is not running (no pid file)."
    return 0
  fi

  local pid
  pid="$(cat "${pid_file}")"
  if kill -0 "${pid}" >/dev/null 2>&1; then
    # start_background uses setsid when available, so the recorded pid is the
    # process-group leader for the detached command tree. Stop the whole group
    # first so child processes such as Vite or Spring Boot do not outlive the
    # launcher shell.
    kill -- "-${pid}" >/dev/null 2>&1 || kill "${pid}" || true
    sleep 1
    if kill -0 -- "-${pid}" >/dev/null 2>&1; then
      kill -9 -- "-${pid}" >/dev/null 2>&1 || true
    elif kill -0 "${pid}" >/dev/null 2>&1; then
      kill -9 "${pid}" || true
    fi
    echo "Stopped ${name} (pid ${pid})."
  fi
  rm -f "${pid_file}"
}

is_static_gaeactor_redis_command() {
  local cmd="$1"
  local port="$2"

  [[ "${cmd}" == *"redis-server"* ]] || return 1

  if [[ "${cmd}" != *"--port ${port}"* ]] && [[ ! "${cmd}" =~ (^|[[:space:]])[^[:space:]]*:${port}($|[[:space:]]) ]]; then
    return 1
  fi

  if [[ "${cmd}" == *"/.lavic/runtime/gaeactor/"* ]] \
    || [[ "${cmd}" == *"redis-7.2.4/bin/redis-server"* ]] \
    || [[ "${cmd}" == "./redis-server "* ]] \
    || [[ "${cmd}" == "redis-server "* ]]; then
    return 0
  fi

  return 1
}

list_active_non_static_gaeactor_processes() {
  local work_dir="${1:-${GAEACTOR_WORK_DIR:-}}"
  local static_group="${2:-${STATIC_GAEACTOR_GROUP:-static}}"

  [[ -z "${work_dir}" ]] && return 0

  ps -eo pid=,args= \
    | awk -v work_dir="${work_dir}" -v static_group="${static_group}" '
        function is_known_gaeactor_process(line) {
          return index(line, "gaeactor-hub-manager ") \
            || index(line, "gaeactor-hub ") \
            || index(line, "MPAR-Service ") \
            || index(line, "sar_runtime ") \
            || index(line, "gaeactor-process-monitor ") \
            || index(line, "SensorClusterService ") \
            || index(line, "CommPhysicsLayerService ") \
            || index(line, "gaeactor-record ")
        }
        index($0, "ps -eo pid=,args=") { next }
        index($0, "awk -v work_dir") { next }
        $0 ~ ("[[:space:]]" static_group "([[:space:]]|$)") { next }
        index($0, work_dir) == 0 && !is_known_gaeactor_process($0) { next }
        { print }
      ' \
    | sort -n
}

has_active_non_static_gaeactor_processes() {
  [[ -n "$(list_active_non_static_gaeactor_processes "$@")" ]]
}

ensure_no_active_non_static_gaeactor_processes() {
  local action="${1:-modify gaeactor runtime}"
  local active=""

  if [[ "${ALLOW_GAEACTOR_RUNTIME_REDEPLOY_WITH_ACTIVE_GROUPS:-0}" == "1" ]]; then
    return 0
  fi

  active="$(list_active_non_static_gaeactor_processes || true)"
  if [[ -z "${active}" ]]; then
    return 0
  fi

  echo "[FAIL] Refusing to ${action} while non-static gaeactor processes are active under ${GAEACTOR_WORK_DIR}." >&2
  echo "Stop the dynamic scenario first, or set ALLOW_GAEACTOR_RUNTIME_REDEPLOY_WITH_ACTIVE_GROUPS=1 for intentional local recovery." >&2
  printf '%s\n' "${active}" >&2
  return 1
}

is_lavic_gaeactor_runtime_pid() {
  local pid="$1"
  local cmd="$2"
  local cwd=""

  [[ -n "${pid}" && "${pid}" != "$$" ]] || return 1

  cwd="$(readlink "/proc/${pid}/cwd" 2>/dev/null || true)"

  if [[ -n "${GAEACTOR_WORK_DIR:-}" ]] \
    && { [[ "${cwd}" == "${GAEACTOR_WORK_DIR}" ]] \
      || [[ "${cmd}" == "${GAEACTOR_WORK_DIR}/"* ]] \
      || [[ "${cmd}" == *" ${GAEACTOR_WORK_DIR}/"* ]]; }; then
    return 0
  fi

  if [[ -n "${LAVIC_RUNTIME_ROOT:-}" ]] \
    && { [[ "${cwd}" == "${LAVIC_RUNTIME_ROOT}/gaeactor/"* ]] \
      || [[ "${cmd}" == *"${LAVIC_RUNTIME_ROOT}/gaeactor/"* ]]; }; then
    return 0
  fi

  if [[ "${cwd}" == *"/LaViCDeploy/.dev/runtime/gaeactor/"* ]] \
    || [[ "${cmd}" == *"/LaViCDeploy/.dev/runtime/gaeactor/"* ]] \
    || [[ "${cwd}" == *"/.lavic/runtime/gaeactor/"* ]] \
    || [[ "${cmd}" == *"/.lavic/runtime/gaeactor/"* ]]; then
    return 0
  fi

  return 1
}

is_process_descended_from_gaeactor_group() {
  local pid="$1"
  local group="$2"
  local current="${pid}"
  local parent=""
  local cmd=""
  local depth=0

  while [[ -n "${current}" && "${current}" != "1" && "${depth}" -lt 10 ]]; do
    parent="$(ps -p "${current}" -o ppid= 2>/dev/null | awk '{print $1}')"
    [[ -z "${parent}" ]] && return 1

    cmd="$(ps -p "${parent}" -o args= 2>/dev/null || true)"
    if [[ "${cmd}" == *"run_group_cmd.sh ${group} "* ]] || [[ "${cmd}" == *"run_group_cmd.sh ${group}" ]]; then
      return 0
    fi

    current="${parent}"
    depth=$((depth + 1))
  done

  return 1
}

terminate_lavic_gaeactor_pid() {
  local label="$1"
  local pid="$2"
  local cmd="$3"

  echo "[INFO] Stopping ${label} pid ${pid}: ${cmd}"
  kill "${pid}" >/dev/null 2>&1 || true
  sleep 1
  if kill -0 "${pid}" >/dev/null 2>&1; then
    kill -9 "${pid}" >/dev/null 2>&1 || true
  fi
}

cleanup_mpar_sar_processes() {
  local group="${STATIC_GAEACTOR_GROUP:-static}"
  local bin=""
  local pid=""
  local cmd=""
  local -a bins=(
    MPAR-Service
    sar_runtime
  )

  for bin in "${bins[@]}"; do
    while IFS= read -r pid; do
      [[ -z "${pid}" ]] && continue
      cmd="$(ps -p "${pid}" -o args= 2>/dev/null || true)"
      [[ -z "${cmd}" ]] && continue
      if [[ "${cmd}" == *" ${group} "* ]] || is_process_descended_from_gaeactor_group "${pid}" "${group}"; then
        terminate_lavic_gaeactor_pid "${bin}" "${pid}" "${cmd}"
      fi
    done < <(pgrep -x "${bin}" || true)
  done
}

cleanup_static_gaeactor_processes() {
  local group="${STATIC_GAEACTOR_GROUP:-static}"
  local redis_port="${STATIC_GAEACTOR_REDIS_PORT:-16379}"
  local cmd=""
  local pid=""
  local -a bins=(
    gaeactor-hub-manager
    gaeactor-hub
    MPAR-Service
    sar_runtime
    gaeactor-process-monitor
    SensorClusterService
    CommPhysicsLayerService
    gaeactor-environment-service
    gaeactor-record
  )

  stop_background "static-gaeactor"

  for bin in "${bins[@]}"; do
    pkill -9 -f "${bin} ${group}" || true
  done
  pkill -9 -f "run_group_cmd.sh ${group}" || true
  if [[ "${START_MPAR_SAR_SERVICES:-0}" != "1" ]]; then
    cleanup_mpar_sar_processes
  fi

  if has_active_non_static_gaeactor_processes; then
    echo "[WARN] Non-static gaeactor processes are still active; skipping Redis cleanup on port ${redis_port}." >&2
    return 0
  fi

  while IFS= read -r pid; do
    [[ -z "${pid}" ]] && continue
    cmd="$(ps -p "${pid}" -o args= 2>/dev/null || true)"
    if [[ -n "${cmd}" ]] && is_static_gaeactor_redis_command "${cmd}" "${redis_port}"; then
      kill "${pid}" >/dev/null 2>&1 || true
      sleep 1
      if kill -0 "${pid}" >/dev/null 2>&1; then
        kill -9 "${pid}" >/dev/null 2>&1 || true
      fi
    fi
  done < <(pgrep -f "redis-server" || true)
}
