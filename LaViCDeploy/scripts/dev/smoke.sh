#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

wait_for_port mongo 127.0.0.1 "${MONGO_PORT:-27017}" 60
nacos_port="${NACOS_PORT:-${NACOS_SERVER_ADDR##*:}}"
wait_for_port nacos 127.0.0.1 "${nacos_port:-8848}" 60
wait_for_nacos_readiness 127.0.0.1 "${nacos_port:-8848}" 60
wait_for_port minio 127.0.0.1 "${MINIO_PORT:-9000}" 60
wait_for_port neo4j-http 127.0.0.1 "${NEO4J_HTTP_PORT:-7474}" 60
wait_for_port neo4j-bolt 127.0.0.1 "${NEO4J_BOLT_PORT:-7687}" 60

wait_for_port lavic-gateway 127.0.0.1 "${GATEWAY_PORT:-7980}" 60
wait_for_port lavic-user 127.0.0.1 "${USER_PORT:-7981}" 60
wait_for_port lavic-core 127.0.0.1 "${CORE_PORT:-7982}" 60

if [[ "${CHECK_STATIC_GAEACTOR:-1}" == "1" ]]; then
  static_probe_host="$(resolve_static_gaeactor_probe_host)"
  wait_for_port static-gaeactor-hub "${static_probe_host}" "${STATIC_GAEACTOR_HUB_HTTP_PORT:-19088}" 60
  wait_for_port static-gaeactor-manager "${static_probe_host}" "${STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT:-19089}" 60
fi

if [[ "${CHECK_WEB_DEV:-0}" == "1" ]]; then
  wait_for_port lavic-web-dev 127.0.0.1 "${WEB_DEV_PORT:-5173}" 60
fi

echo "Smoke checks passed."
