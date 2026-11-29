#!/usr/bin/env bash
set -euo pipefail

wait_for_port() {
  local name="$1"
  local host="$2"
  local port="$3"
  local timeout="${4:-180}"
  local start_ts
  start_ts="$(date +%s)"

  echo "Checking ${name} on ${host}:${port} ..."
  while true; do
    if (echo >"/dev/tcp/${host}/${port}") >/dev/null 2>&1; then
      echo "[OK] ${name} is reachable on ${host}:${port}"
      return 0
    fi

    if (( "$(date +%s)" - start_ts >= timeout )); then
      echo "[FAIL] ${name} did not become reachable on ${host}:${port} within ${timeout}s" >&2
      return 1
    fi

    sleep 2
  done
}

wait_for_port "mongo" "127.0.0.1" "27017"
wait_for_port "nacos" "127.0.0.1" "8848"
wait_for_port "minio" "127.0.0.1" "9000"
wait_for_port "neo4j-http" "127.0.0.1" "7474"
wait_for_port "neo4j-bolt" "127.0.0.1" "7687"
wait_for_port "lavic-gateway" "127.0.0.1" "7980"
wait_for_port "lavic-user" "127.0.0.1" "7981"
wait_for_port "lavic-core" "127.0.0.1" "7982"
wait_for_port "lavic-web" "127.0.0.1" "${LAVIC_WEB_PORT:-8080}"
wait_for_port "gaeactor-hub" "127.0.0.1" "19088"
wait_for_port "gaeactor-manager" "127.0.0.1" "19089"

echo "All service checks passed."
