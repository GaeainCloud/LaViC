#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"
ENV_FILE="${LAVIC_DEV_ENV_FILE:-${PROJECT_DIR}/.env.dev}"
COMPOSE_FILE="${LAVIC_DEV_INFRA_COMPOSE_FILE:-${PROJECT_DIR}/docker-compose.dev-infra.yml}"

usage() {
  cat <<'EOF'
Usage:
  ./scripts/dev/configure-docker-proxy.sh [--proxy URL] [--no-proxy LIST] [--pull-lavic-infra]

Examples:
  ./scripts/dev/configure-docker-proxy.sh --proxy http://127.0.0.1:7897 --pull-lavic-infra
  HTTP_PROXY=http://127.0.0.1:7897 ./scripts/dev/configure-docker-proxy.sh --pull-lavic-infra

This configures the Docker daemon proxy through a systemd drop-in and restarts Docker.
EOF
}

proxy_url="${HTTP_PROXY:-${http_proxy:-}}"
no_proxy="${NO_PROXY:-${no_proxy:-localhost,127.0.0.1,::1,192.168.0.0/16,10.0.0.0/8,172.16.0.0/12}}"
pull_lavic_infra=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --proxy)
      proxy_url="${2:-}"
      shift 2
      ;;
    --no-proxy)
      no_proxy="${2:-}"
      shift 2
      ;;
    --pull-lavic-infra)
      pull_lavic_infra=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      usage >&2
      exit 1
      ;;
  esac
done

if [[ -z "${proxy_url}" ]]; then
  echo "Missing proxy URL. Pass --proxy or set HTTP_PROXY." >&2
  exit 1
fi

if [[ "${EUID}" -ne 0 ]]; then
  sudo_args=(--proxy "${proxy_url}" --no-proxy "${no_proxy}")
  if [[ "${pull_lavic_infra}" == "1" ]]; then
    sudo_args+=(--pull-lavic-infra)
  fi
  exec sudo -E bash "$0" "${sudo_args[@]}"
fi

if ! command -v systemctl >/dev/null 2>&1; then
  echo "systemctl is required to configure the Docker daemon proxy." >&2
  exit 1
fi

mkdir -p /etc/systemd/system/docker.service.d
cat >/etc/systemd/system/docker.service.d/http-proxy.conf <<EOF
[Service]
Environment="HTTP_PROXY=${proxy_url}"
Environment="HTTPS_PROXY=${proxy_url}"
Environment="NO_PROXY=${no_proxy}"
EOF

systemctl daemon-reload
systemctl restart docker

echo "Docker daemon proxy configured:"
systemctl show --property=Environment docker

if ! docker ps >/dev/null; then
  echo "Docker daemon restarted but is not reachable by this shell." >&2
  exit 1
fi

if [[ "${pull_lavic_infra}" == "1" ]]; then
  if docker compose version >/dev/null 2>&1; then
    docker compose --env-file "${ENV_FILE}" -f "${COMPOSE_FILE}" pull
  elif command -v docker-compose >/dev/null 2>&1; then
    docker-compose --env-file "${ENV_FILE}" -f "${COMPOSE_FILE}" pull
  else
    echo "docker compose plugin or docker-compose command is required to pull LaViC infra images." >&2
    exit 1
  fi
fi
