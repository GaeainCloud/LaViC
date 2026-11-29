#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

require_cmd mvn
require_env SPRING_PROFILES_ACTIVE
require_env MONGO_APP_PASSWORD
require_env REDIS_PASSWORD
require_env JWT_SECRET
require_env MINIO_APP_USERNAME
require_env MINIO_APP_PASSWORD
require_env NEO4J_APP_USERNAME
require_env NEO4J_APP_PASSWORD
require_env LAVIC_SERVICE_DATA_DIR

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

SERVICE_ROOT="${LAVIC_SERVICE_REPO_DIR:-${LAVIC_WORKSPACE_ROOT}/LaViCServiceRemix}"
if [[ ! -f "${SERVICE_ROOT}/pom.xml" ]]; then
  echo "LaViCServiceRemix repo not found at ${SERVICE_ROOT}" >&2
  exit 1
fi

ensure_service_data_runtime_dirs
require_java_11

target="${1:-all}"
background="${2:-}"

setup_taskflow_dep() {
  local taskflow_jar="${SERVICE_ROOT}/libs/taskflow-core-1.0.0-SNAPSHOT.jar"
  if [[ ! -f "${taskflow_jar}" ]]; then
    echo "Missing ${taskflow_jar}" >&2
    exit 1
  fi
  (
    cd "${SERVICE_ROOT}"
    mvn -q install:install-file \
      -Dfile=libs/taskflow-core-1.0.0-SNAPSHOT.jar \
      -DgroupId=org.taskflow \
      -DartifactId=taskflow-core \
      -Dversion=1.0.0-SNAPSHOT \
      -Dpackaging=jar
  )
}

build_module_deps() {
  local module="$1"
  (
    cd "${SERVICE_ROOT}"
    mvn -pl "${module}" -am -DskipTests install
  )
}

build_all_deps() {
  (
    cd "${SERVICE_ROOT}"
    mvn -pl lavic_gateway,lavic_user,lavic_core -am -DskipTests install
  )
}

service_cmd() {
  local module="$1"
  echo "cd \"${SERVICE_ROOT}\" && mvn -f ${module}/pom.xml spring-boot:run -Dspring-boot.run.profiles=${SPRING_PROFILES_ACTIVE} -Dspring-boot.run.fork=false"
}

start_service() {
  local name="$1"
  local module="$2"
  local cmd
  cmd="$(service_cmd "${module}")"

  if [[ "${background}" == "--background" || "${target}" == "all" ]]; then
    start_background "${name}" "${cmd}"
  else
    echo "Starting ${name} in foreground..."
    bash -lc "${cmd}"
  fi
}

setup_taskflow_dep

case "${target}" in
  gateway)
    build_module_deps "lavic_gateway"
    start_service "lavic-gateway" "lavic_gateway"
    ;;
  user)
    build_module_deps "lavic_user"
    start_service "lavic-user" "lavic_user"
    ;;
  core)
    build_module_deps "lavic_core"
    start_service "lavic-core" "lavic_core"
    ;;
  all)
    build_all_deps
    start_service "lavic-gateway" "lavic_gateway"
    start_service "lavic-user" "lavic_user"
    start_service "lavic-core" "lavic_core"
    ;;
  *)
    echo "Usage: $0 <gateway|user|core|all> [--background]" >&2
    exit 1
    ;;
esac
