#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
TAR_DIR="${1:-${PROJECT_DIR}/images}"
ENV_FILE="${PROJECT_DIR}/.env"
COMPOSE_FILE="${PROJECT_DIR}/docker-compose.yml"

if ! command -v docker >/dev/null 2>&1; then
  echo "docker is required but not found in PATH." >&2
  exit 1
fi

if ! docker compose version >/dev/null 2>&1; then
  echo "docker compose plugin is required but not found." >&2
  exit 1
fi

if [[ ! -f "${ENV_FILE}" ]]; then
  echo "Missing ${ENV_FILE}. Copy .env.example to .env and fill values first." >&2
  exit 1
fi

if [[ ! -d "${TAR_DIR}" ]]; then
  echo "Image tar directory not found: ${TAR_DIR}" >&2
  exit 1
fi

declare -A ENV_MAP=()

parse_env_file() {
  local file_path="$1"
  local raw_line

  while IFS= read -r raw_line || [[ -n "${raw_line}" ]]; do
    local line="${raw_line%$'\r'}"
    line="${line#"${line%%[![:space:]]*}"}"
    line="${line%"${line##*[![:space:]]}"}"

    [[ -z "${line}" ]] && continue
    [[ "${line:0:1}" == "#" ]] && continue

    if [[ "${line}" == export* ]]; then
      line="${line#export }"
      line="${line#"${line%%[![:space:]]*}"}"
    fi

    [[ "${line}" != *=* ]] && continue

    local key="${line%%=*}"
    local value="${line#*=}"

    key="${key#"${key%%[![:space:]]*}"}"
    key="${key%"${key##*[![:space:]]}"}"
    value="${value#"${value%%[![:space:]]*}"}"
    value="${value%"${value##*[![:space:]]}"}"

    if [[ ${#value} -ge 2 ]]; then
      if [[ "${value:0:1}" == '"' && "${value: -1}" == '"' ]]; then
        value="${value:1:${#value}-2}"
      elif [[ "${value:0:1}" == "'" && "${value: -1}" == "'" ]]; then
        value="${value:1:${#value}-2}"
      fi
    fi

    ENV_MAP["${key}"]="${value}"
  done < "${file_path}"
}

parse_env_file "${ENV_FILE}"

required_env=(
  MONGO_APP_PASSWORD
  MONGO_INITDB_ROOT_PASSWORD
  MINIO_ROOT_PASSWORD
  NEO4J_PASSWORD
  REDIS_PASSWORD
  JWT_SECRET
  LAVIC_PUBLIC_IP
)

for var_name in "${required_env[@]}"; do
  if [[ -z "${ENV_MAP[${var_name}]:-}" ]]; then
    echo "Required env var ${var_name} is empty in ${ENV_FILE}" >&2
    exit 1
  fi
done

"${SCRIPT_DIR}/load-images.sh" "${TAR_DIR}"

LAVIC_PUBLIC_IP="${ENV_MAP[LAVIC_PUBLIC_IP]}"
LAVIC_WEB_PORT="${ENV_MAP[LAVIC_WEB_PORT]:-8080}"

docker compose --env-file "${ENV_FILE}" -f "${COMPOSE_FILE}" config >/dev/null
docker compose --env-file "${ENV_FILE}" -f "${COMPOSE_FILE}" up -d --pull never --no-build

LAVIC_WEB_PORT="${LAVIC_WEB_PORT}" "${SCRIPT_DIR}/healthcheck.sh"

echo ""
echo "Deployment is up."
printf 'For a new application database, run %q before signing in.\n' "${SCRIPT_DIR}/init-local-account.sh"
echo "Web: http://${LAVIC_PUBLIC_IP}:${LAVIC_WEB_PORT}"
echo "Gateway: http://${LAVIC_PUBLIC_IP}:7980"
echo "Nacos: http://${LAVIC_PUBLIC_IP}:8848/nacos"
