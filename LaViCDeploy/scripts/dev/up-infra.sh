#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

require_env MONGO_INITDB_ROOT_PASSWORD
require_env MONGO_APP_PASSWORD
require_env MINIO_ROOT_PASSWORD
require_env NEO4J_PASSWORD

run_compose up -d

nacos_port="${NACOS_PORT:-${NACOS_SERVER_ADDR##*:}}"

wait_for_port mongo 127.0.0.1 "${MONGO_PORT:-27017}" 180
wait_for_port nacos 127.0.0.1 "${nacos_port:-8848}" 180
if ! wait_for_nacos_readiness 127.0.0.1 "${nacos_port:-8848}" 180; then
  echo "Inspect Nacos logs with: docker compose --env-file \"${ENV_FILE}\" -f \"${COMPOSE_FILE}\" logs nacos" >&2
  exit 1
fi
wait_for_port minio 127.0.0.1 "${MINIO_PORT:-9000}" 180
wait_for_port neo4j-http 127.0.0.1 "${NEO4J_HTTP_PORT:-7474}" 180
wait_for_port neo4j-bolt 127.0.0.1 "${NEO4J_BOLT_PORT:-7687}" 180

echo "Infra is ready."
