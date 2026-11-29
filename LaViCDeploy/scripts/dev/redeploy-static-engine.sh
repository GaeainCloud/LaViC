#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

usage() {
  cat <<'EOF'
Usage:
  ./scripts/dev/redeploy-static-engine.sh [--no-smoke]

Redeploy the already-built local static gaeactor runtime:
  1. Stop the current static gaeactor group and known static listeners.
  2. Re-extract the latest release package from gaeactor-build/dist.
  3. Start static gaeactor and wait for stability.
  4. Run smoke checks unless --no-smoke is passed.

This script does not build engine packages.
EOF
}

run_smoke=1
while [[ $# -gt 0 ]]; do
  case "$1" in
    --no-smoke)
      run_smoke=0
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

if [[ "${BUILD_MODE}" != "native" ]]; then
  echo "TARGET_ARCH=${TARGET_ARCH} BUILD_MODE=${BUILD_MODE} is package-build mode." >&2
  echo "Static runtime redeploy is supported only for native local full-debug flow." >&2
  exit 1
fi

if ! validate_host_target_mode_combination; then
  exit 1
fi

require_env GAEACTOR_WORK_DIR
require_env STATIC_GAEACTOR_GROUP
require_env STATIC_GAEACTOR_HUB_HTTP_PORT
require_env STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT
require_env STATIC_GAEACTOR_REDIS_PORT

list_static_pids() {
  local group="${STATIC_GAEACTOR_GROUP:-static}"
  local pid=""
  local cmd=""

  ps -eo pid=,args= \
    | while read -r pid cmd; do
        [[ -z "${pid}" || -z "${cmd}" ]] && continue
        [[ "${pid}" == "$$" ]] && continue
        if [[ "${cmd}" == *"${GAEACTOR_WORK_DIR}"* && "${cmd}" == *" ${group} "* ]]; then
          printf '%s\n' "${pid}"
          continue
        fi
        if [[ "${cmd}" == *"gaeactor-record"* && "${cmd}" == *" ${group} "* ]]; then
          printf '%s\n' "${pid}"
          continue
        fi
        if [[ "${cmd}" == *"gaeactor-environment-service"* ]] \
          && is_process_descended_from_gaeactor_group "${pid}" "${group}"; then
          printf '%s\n' "${pid}"
        fi
      done \
    | sort -u
}

list_listener_pids_for_port() {
  local port="$1"
  if command -v ss >/dev/null 2>&1; then
    ss -ltnp "sport = :${port}" 2>/dev/null \
      | grep -oE 'pid=[0-9]+' \
      | cut -d= -f2 \
      | sort -u || true
    return 0
  fi

  if command -v lsof >/dev/null 2>&1; then
    lsof -t -iTCP:"${port}" -sTCP:LISTEN 2>/dev/null | sort -u || true
    return 0
  fi

  return 0
}

kill_pids() {
  local pid
  local pids=("$@")
  [[ "${#pids[@]}" -eq 0 ]] && return 0

  for pid in "${pids[@]}"; do
    kill "${pid}" >/dev/null 2>&1 || true
  done
  sleep 1
  for pid in "${pids[@]}"; do
    if kill -0 "${pid}" >/dev/null 2>&1; then
      kill -9 "${pid}" >/dev/null 2>&1 || true
    fi
  done
}

stop_static_runtime() {
  local pids=()
  local pid
  local port

  echo "[INFO] stopping static gaeactor group: ${STATIC_GAEACTOR_GROUP}"

  mapfile -t pids < <(list_static_pids)
  for port in \
    "${STATIC_GAEACTOR_HUB_HTTP_PORT}" \
    "${STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT}" \
    "${STATIC_GAEACTOR_REDIS_PORT}" \
    "${STATIC_GAEACTOR_HUB_WEBSOCKET_PORT:-}" \
    "${STATIC_GAEACTOR_HUB_HEARTBEAT_PORT:-}" \
    "${STATIC_GAEACTOR_HUB_MANAGER_REVIEW_WEBSOCKET_PORT:-}" \
    "${STATIC_GAEACTOR_HUB_MANAGER_WEBSOCKET_PORT:-}" \
    "${STATIC_GAEACTOR_PROCESS_MONITOR_HTTP_PORT:-}"; do
    [[ -z "${port}" ]] && continue
    while IFS= read -r pid; do
      [[ -n "${pid}" ]] && pids+=("${pid}")
    done < <(list_listener_pids_for_port "${port}")
  done

  if [[ "${#pids[@]}" -gt 0 ]]; then
    mapfile -t pids < <(printf '%s\n' "${pids[@]}" | sort -u)
    echo "[INFO] reclaiming static runtime pids: ${pids[*]}"
    kill_pids "${pids[@]}"
  fi
}

ensure_no_active_non_static_gaeactor_processes "redeploy static gaeactor"
stop_static_runtime

echo "[INFO] preparing engine runtime from latest release package"
"${SCRIPT_DIR}/prepare-engine-runtime.sh"

echo "[INFO] starting static gaeactor"
"${SCRIPT_DIR}/run-static-engine.sh"

if [[ "${run_smoke}" == "1" ]]; then
  echo "[INFO] running smoke checks"
  "${SCRIPT_DIR}/smoke.sh"
fi

echo "[OK] static gaeactor redeployed"
