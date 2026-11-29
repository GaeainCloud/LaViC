#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

if [[ "${BUILD_MODE}" != "native" ]]; then
  echo "TARGET_ARCH=${TARGET_ARCH} BUILD_MODE=${BUILD_MODE} is package-build mode." >&2
  echo "Static runtime startup is supported only for native local full-debug flow." >&2
  echo "Use ./scripts/dev/build-engine.sh for package artifact builds." >&2
  exit 1
fi

if ! validate_host_target_mode_combination; then
  exit 1
fi

require_env GAEACTOR_WORK_DIR
require_env GAEACTOR_START_SCRIPT
require_env REDIS_PASSWORD

if [[ ! -x "${GAEACTOR_START_SCRIPT}" ]]; then
  echo "Start script is missing or not executable: ${GAEACTOR_START_SCRIPT}" >&2
  exit 1
fi

cmd="cd \"${GAEACTOR_WORK_DIR}\" && \"${GAEACTOR_START_SCRIPT}\" \
\"${STATIC_GAEACTOR_GROUP:-static}\" \
\"${STATIC_GAEACTOR_LOCAL_IP:-127.0.0.1}\" \
\"${STATIC_GAEACTOR_HUB_HTTP_PORT:-19088}\" \
\"${STATIC_GAEACTOR_HUB_WEBSOCKET_PORT:-31769}\" \
\"${STATIC_GAEACTOR_HUB_HEARTBEAT_PORT:-31770}\" \
\"${STATIC_GAEACTOR_HUB_MANAGER_REVIEW_WEBSOCKET_PORT:-31771}\" \
\"${STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT:-19089}\" \
\"${STATIC_GAEACTOR_HUB_MANAGER_WEBSOCKET_PORT:-19092}\" \
\"${STATIC_GAEACTOR_PROCESS_MONITOR_HTTP_PORT:-19093}\" \
\"${STATIC_GAEACTOR_REDIS_IP:-127.0.0.1}\" \
\"${STATIC_GAEACTOR_REDIS_PORT:-16379}\" \
\"${REDIS_PASSWORD}\""

max_attempts="${STATIC_GAEACTOR_START_MAX_ATTEMPTS:-3}"
start_timeout="${STATIC_GAEACTOR_START_TIMEOUT_SECONDS:-180}"
stability_seconds="${STATIC_GAEACTOR_STABILITY_SECONDS:-180}"
host="$(resolve_static_gaeactor_probe_host "${STATIC_GAEACTOR_LOCAL_IP:-127.0.0.1}")"
hub_port="${STATIC_GAEACTOR_HUB_HTTP_PORT:-19088}"
manager_port="${STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT:-19089}"
redis_port="${STATIC_GAEACTOR_REDIS_PORT:-16379}"

port_open() {
  local check_host="$1"
  local check_port="$2"
  (echo >"/dev/tcp/${check_host}/${check_port}") >/dev/null 2>&1
}

process_running() {
  local pattern="$1"
  pgrep -f "${pattern}" >/dev/null 2>&1
}

list_listener_pids() {
  local check_port="$1"
  if command -v ss >/dev/null 2>&1; then
    ss -ltnp "sport = :${check_port}" 2>/dev/null \
      | grep -oE 'pid=[0-9]+' \
      | cut -d= -f2 \
      | sort -u || true
    return 0
  fi

  if command -v lsof >/dev/null 2>&1; then
    lsof -t -iTCP:"${check_port}" -sTCP:LISTEN 2>/dev/null | sort -u || true
    return 0
  fi

  echo "Neither ss nor lsof is available to inspect port listeners." >&2
  return 1
}

is_known_lavic_listener() {
  local pid="$1"
  local check_port="$2"
  local cmd
  local group="${STATIC_GAEACTOR_GROUP:-static}"

  cmd="$(ps -p "${pid}" -o args= 2>/dev/null || true)"
  if [[ -z "${cmd}" ]]; then
    return 1
  fi

  if grep -Eq '(gaeactor-hub-manager|gaeactor-hub|MPAR-Service|sar_runtime|gaeactor-process-monitor|SensorClusterService|CommPhysicsLayerService|gaeactor-environment-service|gaeactor-record)' <<<"${cmd}"; then
    return 0
  fi

  if [[ "${cmd}" == *"/.lavic/runtime/gaeactor/"* ]]; then
    return 0
  fi

  if [[ "${cmd}" == *" ${group}"* ]] && [[ "${cmd}" == *"gaeactor"* ]]; then
    return 0
  fi

  if is_static_gaeactor_redis_command "${cmd}" "${check_port}"; then
    return 0
  fi

  return 1
}

reclaim_listener_pid() {
  local pid="$1"
  local check_port="$2"
  local cmd

  cmd="$(ps -p "${pid}" -o args= 2>/dev/null || true)"
  [[ -z "${cmd}" ]] && return 0

  echo "[WARN] Reclaiming port ${check_port} from pid ${pid}: ${cmd}"
  kill "${pid}" >/dev/null 2>&1 || true
  sleep 1
  if kill -0 "${pid}" >/dev/null 2>&1; then
    kill -9 "${pid}" >/dev/null 2>&1 || true
  fi
}

reclaim_port_or_fail() {
  local check_port="$1"
  local force_reclaim="${STATIC_GAEACTOR_FORCE_PORT_RECLAIM:-0}"
  local pid
  local unknown_found=0

  while IFS= read -r pid; do
    [[ -z "${pid}" ]] && continue
    if [[ "${force_reclaim}" == "1" ]] || is_known_lavic_listener "${pid}" "${check_port}"; then
      reclaim_listener_pid "${pid}" "${check_port}"
    else
      echo "[FAIL] Port ${check_port} is occupied by a non-LaViC process (pid ${pid})." >&2
      echo "Command: $(ps -p "${pid}" -o args= 2>/dev/null || echo '<unknown>')" >&2
      unknown_found=1
    fi
  done < <(list_listener_pids "${check_port}")

  if [[ "${unknown_found}" == "1" ]]; then
    echo "Refusing to kill unknown listeners automatically." >&2
    echo "If this is intentional for local recovery, set STATIC_GAEACTOR_FORCE_PORT_RECLAIM=1." >&2
    return 1
  fi
  return 0
}

guarded_reclaim_critical_ports() {
  local enabled="${STATIC_GAEACTOR_RECLAIM_PORTS:-1}"
  if [[ "${enabled}" != "1" ]]; then
    return 0
  fi

  reclaim_port_or_fail "${redis_port}"
  reclaim_port_or_fail "${hub_port}"
  reclaim_port_or_fail "${manager_port}"
}

is_static_healthy() {
  local group="${STATIC_GAEACTOR_GROUP:-static}"
  port_open "${host}" "${hub_port}" \
    && port_open "${host}" "${manager_port}" \
    && process_running "gaeactor-hub ${group}" \
    && process_running "gaeactor-hub-manager ${group}"
}

ports_stable() {
  local seconds="$1"
  local group="${STATIC_GAEACTOR_GROUP:-static}"
  for ((i = 0; i < seconds; i++)); do
    if ! port_open "${host}" "${hub_port}" \
      || ! port_open "${host}" "${manager_port}" \
      || ! process_running "gaeactor-hub ${group}" \
      || ! process_running "gaeactor-hub-manager ${group}"; then
      return 1
    fi
    sleep 1
  done
  return 0
}

cleanup_failed_start() {
  cleanup_static_gaeactor_processes
}

if ! is_static_healthy; then
  ensure_no_active_non_static_gaeactor_processes "start static gaeactor"
  guarded_reclaim_critical_ports
  cleanup_failed_start
fi

for ((attempt = 1; attempt <= max_attempts; attempt++)); do
  start_background "static-gaeactor" "${cmd}"

  if wait_for_port static-gaeactor-hub "${host}" "${hub_port}" "${start_timeout}" \
    && wait_for_port static-gaeactor-manager "${host}" "${manager_port}" "${start_timeout}" \
    && is_static_healthy \
    && ports_stable "${stability_seconds}"; then
    echo "Static gaeactor startup stable after ${stability_seconds}s."
    exit 0
  fi

  echo "[WARN] static gaeactor startup attempt ${attempt}/${max_attempts} was not stable."
  cleanup_failed_start
  sleep 2
done

echo "[FAIL] static gaeactor could not reach stable state after ${max_attempts} attempts." >&2
exit 1
