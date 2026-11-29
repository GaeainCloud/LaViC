#!/usr/bin/env bash
# =============================================================================
# runtime-agent — V1 production daemon manager (Linux)
#
# Start/stop/restart runtime-agent against an existing V1 Hub/Manager:
#   - runtime-agent  (port 8096) — agent decision loop + web UI
#
# Usage:
#   ./scripts/start-daemon.sh {start|stop|restart|status|health|logs|token}
#
# Configuration via environment variables (all have sensible defaults):
#   AGENT_HOST           HTTP listen host              (default: 0.0.0.0)
#   AGENT_PORT           HTTP listen port              (default: 8096)
#   AGENT_CONFIG_PATH    Path to JSON5 config          (default: examples/runtime-agent.config.json5)
#   AGENT_PID_FILE       PID file path                 (default: /tmp/runtime-agent.pid)
#   AGENT_LOG_DIR        Log directory                 (default: .runtime/log)
#   AGENT_WORKSPACE      Workspace root                (default: examples)
#
#   CONTROL_PLANE_BASE_URL    V1 Hub URL alias
#   CONTROL_PLANE_MODE        v1 only                   (default: v1)
#   CONTROL_PLANE_HUB_URL     V1 upstream Hub (default: LaViCDeploy static Hub port)
#   CONTROL_PLANE_HUB_MANAGER_URL  v1 hub-manager URL  (default: LaViCDeploy .env.dev manager port, fallback 19089)
#
#
#   RUNTIME_AGENT_LLM_PROVIDER       Optional LLM provider override
#   RUNTIME_AGENT_LLM_BASE_URL       Optional LLM API base override
#   RUNTIME_AGENT_LLM_API_KEY        LLM API key
#   RUNTIME_AGENT_LLM_PLANNER_MODEL  Optional planner model override
#   RUNTIME_AGENT_LLM_REVIEWER_MODEL Optional reviewer model override
#
# Examples:
#   # One-click start everything
#   npm run daemon:start
#
#   # Start with deepseek LLM
#   RUNTIME_AGENT_LLM_PROVIDER=openai-compatible \
#   RUNTIME_AGENT_LLM_BASE_URL=https://api.deepseek.com/v1 \
#   RUNTIME_AGENT_LLM_API_KEY=sk-xxx \
#   AGENT_PORT=8097 \
#     ./scripts/start-daemon.sh start
#
#   # Stop everything
#   npm run daemon:stop
# =============================================================================

set -euo pipefail

# ── Resolve project root (parent of scripts/) ──────────────────────────
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
MONOREPO_ROOT="$(cd "$PROJECT_ROOT/.." && pwd 2>/dev/null || echo "$PROJECT_ROOT")"

# Optional private environment shared with the V1 engine launcher. Never log its values.
RUNTIME_AGENT_ENV_FILE="${RUNTIME_AGENT_ENV_FILE:-${PROJECT_ROOT}/.runtime/runtime-control.env}"
if [[ -f "$RUNTIME_AGENT_ENV_FILE" ]]; then
  set -a
  # shellcheck disable=SC1090
  source "$RUNTIME_AGENT_ENV_FILE"
  set +a
fi

load_lavic_dev_env_value() {
  local key="$1"
  local fallback="${2:-}"
  local env_file="${MONOREPO_ROOT}/LaViCDeploy/.env.dev"
  local value=""

  if [ -f "$env_file" ]; then
    value="$(
      awk -F= -v key="$key" '
        $0 ~ /^[[:space:]]*#/ { next }
        $1 == key {
          sub(/^[^=]*=/, "")
          print
          exit
        }
      ' "$env_file"
    )"
  fi

  if [ -n "$value" ]; then
    printf "%s" "$value"
  else
    printf "%s" "$fallback"
  fi
}

# ── Defaults ───────────────────────────────────────────────────────────
AGENT_HOST="${AGENT_HOST:-0.0.0.0}"
AGENT_PORT="${AGENT_PORT:-8096}"
DEFAULT_AGENT_CONFIG_PATH="examples/runtime-agent.config.local.json5"
AGENT_SAMPLE_CONFIG_PATH="examples/runtime-agent.config.json5"
AGENT_CONFIG_PATH="${AGENT_CONFIG_PATH:-${DEFAULT_AGENT_CONFIG_PATH}}"
AGENT_PID_FILE="${AGENT_PID_FILE:-/tmp/runtime-agent.pid}"
AGENT_LOG_DIR="${AGENT_LOG_DIR:-.runtime/log}"
AGENT_WORKSPACE="${AGENT_WORKSPACE:-examples}"
AGENT_LOG_FILE="${AGENT_LOG_FILE:-}"

STATIC_GAEACTOR_HUB_HTTP_PORT_DEFAULT="$(load_lavic_dev_env_value STATIC_GAEACTOR_HUB_HTTP_PORT 19088)"
STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT_DEFAULT="$(load_lavic_dev_env_value STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT 19089)"

CONTROL_PLANE_BASE_URL="${CONTROL_PLANE_BASE_URL:-http://127.0.0.1:${STATIC_GAEACTOR_HUB_HTTP_PORT_DEFAULT}}"
CONTROL_PLANE_MODE="${CONTROL_PLANE_MODE:-v1}"
CONTROL_PLANE_HUB_URL="${CONTROL_PLANE_HUB_URL:-${CONTROL_PLANE_BASE_URL}}"
CONTROL_PLANE_HUB_MANAGER_URL="${CONTROL_PLANE_HUB_MANAGER_URL:-http://127.0.0.1:${STATIC_GAEACTOR_HUB_MANAGER_HTTP_PORT_DEFAULT}}"
CONTROL_PLANE_REQUEST_TIMEOUT_MS="${CONTROL_PLANE_REQUEST_TIMEOUT_MS:-5000}"
CONTROL_PLANE_RECONNECT_DELAY_MS="${CONTROL_PLANE_RECONNECT_DELAY_MS:-1000}"

RUNTIME_AGENT_AUDIT_FILE="${RUNTIME_AGENT_AUDIT_FILE:-/tmp/runtime-agent.audit.ndjson}"

# Startup / shutdown tuning
HEALTH_CHECK_TIMEOUT="${HEALTH_CHECK_TIMEOUT:-30}"   # max seconds to wait for healthy on start
HEALTH_CHECK_INTERVAL="${HEALTH_CHECK_INTERVAL:-1}"   # seconds between health probes
GRACEFUL_TIMEOUT="${GRACEFUL_TIMEOUT:-15}"            # seconds to wait after SIGTERM before SIGKILL

# ── Colours (auto-detect) ──────────────────────────────────────────────
if [ -t 1 ] && command -v tput >/dev/null 2>&1; then
  # Some terminals expose only colours 0-7, so `tput setaf 8` returns 1.
  # Do not let an optional colour capability abort daemon startup under
  # `set -e`; an empty escape sequence is a safe fallback.
  RED=$(tput setaf 1 2>/dev/null || true)
  GREEN=$(tput setaf 2 2>/dev/null || true)
  YELLOW=$(tput setaf 3 2>/dev/null || true)
  CYAN=$(tput setaf 6 2>/dev/null || true)
  GRAY=$(tput setaf 8 2>/dev/null || true)
  BOLD=$(tput bold 2>/dev/null || true)
  RESET=$(tput sgr0 2>/dev/null || true)
else
  RED='' GREEN='' YELLOW='' CYAN='' GRAY='' BOLD='' RESET=''
fi

log_info()  { echo -e "${GRAY}[$(date '+%H:%M:%S')]${RESET} $*"; }
log_ok()    { echo -e "${GRAY}[$(date '+%H:%M:%S')]${RESET} ${GREEN}✓${RESET} $*"; }
log_warn()  { echo -e "${GRAY}[$(date '+%H:%M:%S')]${RESET} ${YELLOW}⚠${RESET} $*"; }
log_err()   { echo -e "${GRAY}[$(date '+%H:%M:%S')]${RESET} ${RED}✗${RESET} $*" >&2; }
banner()    { echo -e "${CYAN}${BOLD}$*${RESET}"; }

# ── Ensure log directory exists and is writable ───────────────────────
ensure_log_dir() {
  if [ -z "$AGENT_LOG_DIR" ]; then
    AGENT_LOG_DIR="$PROJECT_ROOT/.runtime/log"
  elif [[ "$AGENT_LOG_DIR" != /* ]]; then
    AGENT_LOG_DIR="$PROJECT_ROOT/$AGENT_LOG_DIR"
  fi
  if [ ! -d "$AGENT_LOG_DIR" ]; then
    mkdir -p "$AGENT_LOG_DIR" 2>/dev/null || true
  fi
  # Verify writeability
  local probe="${AGENT_LOG_DIR}/.writecheck"
  if ! touch "$probe" 2>/dev/null; then
    log_warn "$AGENT_LOG_DIR is not writable, falling back to /tmp"
    AGENT_LOG_DIR="/tmp"
  else
    rm -f "$probe"
  fi
  if [ -z "$AGENT_LOG_FILE" ]; then
    AGENT_LOG_FILE="${AGENT_LOG_DIR}/runtime-agent.log"
  fi
}

# ── Ensure workspace directory exists ──────────────────────────────────
ensure_workspace() {
  local ws
  ws="$PROJECT_ROOT/$AGENT_WORKSPACE"
  if [ ! -d "$ws" ]; then
    mkdir -p "$ws" 2>/dev/null || {
      log_warn "Cannot create workspace $ws"
    }
  fi
}

# ── Check if process is running ────────────────────────────────────────
is_running() {
  if [ -f "$AGENT_PID_FILE" ]; then
    local pid
    pid="$(cat "$AGENT_PID_FILE" 2>/dev/null || true)"
    if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
      return 0
    fi
  fi
  return 1
}

# ── Get process PID from file ──────────────────────────────────────────
get_pid() {
  if [ -f "$AGENT_PID_FILE" ]; then
    cat "$AGENT_PID_FILE" 2>/dev/null || true
  fi
}

# ── Find PID by listening port (fallback when PID file is missing) ─────
find_pid_by_port() {
  local port="${1:-$AGENT_PORT}"
  local pid=""
  # Prefer lsof (widely available)
  if command -v lsof >/dev/null 2>&1; then
    pid="$(lsof -ti :"$port" -sTCP:LISTEN 2>/dev/null || true)"
  fi
  # Fallback to ss + awk
  if [ -z "$pid" ] && command -v ss >/dev/null 2>&1; then
    pid="$(ss -tlnp "sport = :$port" 2>/dev/null | awk 'NR>1 {sub(/.*pid=/,""); sub(/,.*/,""); print}' | head -1)"
  fi
  # Last resort: fuser
  if [ -z "$pid" ] && command -v fuser >/dev/null 2>&1; then
    pid="$(fuser "$port"/tcp 2>/dev/null | tr -d ' ' || true)"
  fi
  if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
    echo "$pid"
  fi
}

# ── Check if port is free ──────────────────────────────────────────────
port_is_free() {
  local port="${1:-$AGENT_PORT}"
  local pid
  pid="$(find_pid_by_port "$port")"
  [ -z "$pid" ]
}

# ── Kill everything on a port (aggressive cleanup) ─────────────────────
kill_port() {
  local port="${1:-$AGENT_PORT}"
  local pids
  if command -v lsof >/dev/null 2>&1; then
    pids="$(lsof -ti :"$port" 2>/dev/null || true)"
  fi
  if [ -n "$pids" ]; then
    for pid in $pids; do
      kill -KILL "$pid" 2>/dev/null || true
    done
    sleep 0.5
  fi
}

# Daemons started through setsid include npm/npx wrapper processes. Signal the
# whole independent session so a restart cannot leave the Node listener behind.
signal_daemon() {
  local pid="$1"
  local signal="$2"
  local pgid=""
  local sid=""
  local shell_pgid=""

  pgid="$(ps -o pgid= -p "$pid" 2>/dev/null | tr -d ' ' || true)"
  sid="$(ps -o sid= -p "$pid" 2>/dev/null | tr -d ' ' || true)"
  shell_pgid="$(ps -o pgid= -p "$$" 2>/dev/null | tr -d ' ' || true)"
  if [ -n "$pgid" ] && [ "$sid" = "$pgid" ] && [ "$pgid" != "$shell_pgid" ]; then
    kill "-$signal" -- "-$pgid" 2>/dev/null || true
  else
    kill "-$signal" "$pid" 2>/dev/null || true
  fi
}

local_http_host() {
  case "${AGENT_HOST}" in
    0.0.0.0|::|"[::]")
      echo "127.0.0.1"
      ;;
    *)
      echo "${AGENT_HOST}"
      ;;
  esac
}

ensure_agent_config() {
  local config_file="${PROJECT_ROOT}/${AGENT_CONFIG_PATH}"
  if [ -f "$config_file" ]; then
    return 0
  fi

  if [ "$AGENT_CONFIG_PATH" = "$DEFAULT_AGENT_CONFIG_PATH" ]; then
    local sample_file="${PROJECT_ROOT}/${AGENT_SAMPLE_CONFIG_PATH}"
    if [ -f "$sample_file" ]; then
      mkdir -p "$(dirname "$config_file")"
      cp "$sample_file" "$config_file"
      log_info "Created local runtime-agent config: ${AGENT_CONFIG_PATH}"
      return 0
    fi
  fi

  log_err "Runtime-agent config not found: ${config_file}"
  log_err "Set AGENT_CONFIG_PATH or create ${AGENT_CONFIG_PATH}."
  return 1
}

# ── Health check via HTTP ──────────────────────────────────────────────
health_check() {
  local url="http://$(local_http_host):${AGENT_PORT}/api/runtime/control-plane/ping"
  local result
  # Pass the credential through stdin, not process arguments or logs.
  if [[ -n "${RUNTIME_AGENT_API_TOKEN:-}" ]]; then
    result="$(printf 'Authorization: Bearer %s\n' "$RUNTIME_AGENT_API_TOKEN" | curl -sf --max-time 3 --header @- "$url")" || return 1
  else
    result="$(curl -sf --max-time 3 "$url")" || return 1
  fi
  [[ "$result" =~ \"connected\"[[:space:]]*:[[:space:]]*true ]]
}

# ── Ensure tsx is available ────────────────────────────────────────────
ensure_tsx() {
  if ! command -v npx >/dev/null 2>&1; then
    log_err "npx not found. Install Node.js (>=22.13) first."
    exit 1
  fi
}

# ═══════════════════════════════════════════════════════════════════════
#  COMMAND: status
# ═══════════════════════════════════════════════════════════════════════
cmd_status() {
  # ── Runtime Agent ────────────────────────────────────────────────────
  echo ""
  local pid
  pid="$(get_pid)"
  if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
    log_ok "runtime-agent is ${GREEN}running${RESET} (PID $pid, port $AGENT_PORT)"
    echo "  HTTP:  http://${AGENT_HOST}:${AGENT_PORT}"
    echo "  Page:  http://${AGENT_HOST}:${AGENT_PORT}/runtime/command-center"
    echo "  PID:   $pid"
    echo "  Log:   $AGENT_LOG_FILE"

    # Quick health probe
    if health_check; then
      echo "  Health: ${GREEN}reachable${RESET}"
    else
      echo "  Health: ${YELLOW}unreachable${RESET} (process alive but HTTP not responding)"
    fi
  else
    log_warn "runtime-agent is ${RED}not running${RESET}"
    if [ -n "$pid" ]; then
      echo "  Stale PID file at $AGENT_PID_FILE (PID $pid)"
    fi
    return 1
  fi
}

# ═══════════════════════════════════════════════════════════════════════
#  COMMAND: health
# ═══════════════════════════════════════════════════════════════════════
cmd_health() {
  local all_ok=true

  # ── Runtime Agent ────────────────────────────────────────────────────
  if health_check; then
    log_ok "runtime-agent is ${GREEN}healthy${RESET} at http://${AGENT_HOST}:${AGENT_PORT}"
  else
    log_err "runtime-agent is ${RED}unreachable${RESET} at http://${AGENT_HOST}:${AGENT_PORT}"
    all_ok=false
  fi

  if $all_ok; then return 0; else return 1; fi
}

# ═══════════════════════════════════════════════════════════════════════
#  COMMAND: start
# ═══════════════════════════════════════════════════════════════════════
cmd_start() {
  if [ "$CONTROL_PLANE_MODE" != "v1" ]; then
    log_err "CONTROL_PLANE_MODE_DISABLED: only v1 is enabled"
    return 1
  fi

  ensure_tsx
  ensure_log_dir
  ensure_workspace

  # Rotate before the daemon opens the files. Replacing an active log file
  # would leave the process writing to an unlinked inode.
  for f in "$AGENT_LOG_FILE"; do
    if [ -f "$f" ]; then
      tail -500 "$f" > "${f}.tmp" && mv "${f}.tmp" "$f"
    fi
  done

  banner "════════════════════════════════════════════════════════"
  banner "  runtime-agent — V1 Production Daemon"
  banner "════════════════════════════════════════════════════════"
  echo ""
  echo ""
  log_info "Agent Host:        ${AGENT_HOST}:${AGENT_PORT}"
  log_info "Config:            ${AGENT_CONFIG_PATH}"
  log_info "Control Plane:     ${CONTROL_PLANE_BASE_URL}  (mode=${CONTROL_PLANE_MODE})"
  log_info "LLM Provider:      ${RUNTIME_AGENT_LLM_PROVIDER:-config file}"
  log_info "LLM Base URL:      ${RUNTIME_AGENT_LLM_BASE_URL:-config file}"
  log_info "Planner:           ${RUNTIME_AGENT_LLM_PLANNER_MODEL:-config file}"
  log_info "Reviewer:          ${RUNTIME_AGENT_LLM_REVIEWER_MODEL:-config file}"
  log_info "Workspace:         ${PROJECT_ROOT}/${AGENT_WORKSPACE}"
  log_info "Agent log:         ${AGENT_LOG_FILE}"
  echo ""


  # ── Pre-flight: check if already running ──────────────────────────────
  if is_running; then
    local pid
    pid="$(get_pid)"
    log_warn "runtime-agent is already running (PID $pid)"
    echo "  Use 'restart' to stop and start again."
    return 1
  fi

  if ! port_is_free "$AGENT_PORT"; then
    local occupying_pid
    occupying_pid="$(find_pid_by_port "$AGENT_PORT")"
    log_err "Port $AGENT_PORT is already occupied (PID ${occupying_pid:-unknown})."
    log_err "Stop the occupying process first: $0 stop"
    log_err "  or manually: lsof -ti :$AGENT_PORT | xargs kill -9"
    return 1
  fi

  [ -f "$AGENT_PID_FILE" ] && rm -f "$AGENT_PID_FILE"

  ensure_agent_config

  # Export all relevant env vars for the child process
  export HOST="$AGENT_HOST"
  export PORT="$AGENT_PORT"
  export RUNTIME_AGENT_CONFIG_PATH="${PROJECT_ROOT}/${AGENT_CONFIG_PATH}"
  export RUNTIME_AGENT_WORKSPACE_ROOT="${PROJECT_ROOT}/${AGENT_WORKSPACE}"

  export CONTROL_PLANE_BASE_URL
  export CONTROL_PLANE_MODE
  export CONTROL_PLANE_REQUEST_TIMEOUT_MS
  export CONTROL_PLANE_RECONNECT_DELAY_MS
  # Only export if actually set (empty string causes "not configured" warnings)
  [[ -n "${CONTROL_PLANE_HUB_URL:-}" ]] && export CONTROL_PLANE_HUB_URL || true
  [[ -n "${CONTROL_PLANE_HUB_MANAGER_URL:-}" ]] && export CONTROL_PLANE_HUB_MANAGER_URL || true
  export CONTROL_PLANE_WS_URL="${CONTROL_PLANE_WS_URL:-}"
  export CONTROL_PLANE_IFFCODE="${CONTROL_PLANE_IFFCODE:-}"

  [[ -n "${RUNTIME_AGENT_LLM_PROVIDER:-}" ]] && export RUNTIME_AGENT_LLM_PROVIDER || true
  [[ -n "${RUNTIME_AGENT_LLM_BASE_URL:-}" ]] && export RUNTIME_AGENT_LLM_BASE_URL || true
  [[ -n "${RUNTIME_AGENT_LLM_API_KEY:-}" ]] && export RUNTIME_AGENT_LLM_API_KEY || true
  [[ -n "${RUNTIME_AGENT_LLM_API_KEY_ENV:-}" ]] && export RUNTIME_AGENT_LLM_API_KEY_ENV || true
  [[ -n "${RUNTIME_AGENT_LLM_TEMPERATURE:-}" ]] && export RUNTIME_AGENT_LLM_TEMPERATURE || true
  [[ -n "${RUNTIME_AGENT_LLM_PLANNER_MODEL:-}" ]] && export RUNTIME_AGENT_LLM_PLANNER_MODEL || true
  [[ -n "${RUNTIME_AGENT_LLM_REVIEWER_MODEL:-}" ]] && export RUNTIME_AGENT_LLM_REVIEWER_MODEL || true
  [[ -n "${RUNTIME_AGENT_LLM_EXTRACTOR_MODEL:-}" ]] && export RUNTIME_AGENT_LLM_EXTRACTOR_MODEL || true
  export RUNTIME_AGENT_AUDIT_FILE

  # Start runtime-agent
  log_info "Starting runtime-agent..."
  cd "$PROJECT_ROOT"

  if command -v setsid >/dev/null 2>&1; then
    nohup setsid npm exec tsx src/index.ts \
      >>"$AGENT_LOG_FILE" 2>&1 &
  else
    nohup npm exec tsx src/index.ts \
      >>"$AGENT_LOG_FILE" 2>&1 &
  fi

  local agent_pid=$!
  echo "$agent_pid" > "$AGENT_PID_FILE"

  log_info "PID: $agent_pid"

  # Wait for health check
  log_info "Waiting for runtime-agent (max ${HEALTH_CHECK_TIMEOUT}s)..."

  local waited=0
  while [ $waited -lt "$HEALTH_CHECK_TIMEOUT" ]; do
    sleep "$HEALTH_CHECK_INTERVAL"
    waited=$((waited + HEALTH_CHECK_INTERVAL))

    if ! kill -0 "$agent_pid" 2>/dev/null; then
      local listening_pid
      listening_pid="$(find_pid_by_port "$AGENT_PORT")"
      if [ -n "$listening_pid" ]; then
        agent_pid="$listening_pid"
        echo "$agent_pid" > "$AGENT_PID_FILE"
      else
        log_err "runtime-agent exited prematurely. Check log:"
        log_err "  tail -50 $AGENT_LOG_FILE"
        rm -f "$AGENT_PID_FILE"
        exit 1
      fi
    fi

    if health_check; then
      local listening_pid
      listening_pid="$(find_pid_by_port "$AGENT_PORT")"
      if [ -n "$listening_pid" ]; then
        echo "$listening_pid" > "$AGENT_PID_FILE"
      fi
      log_ok "runtime-agent started successfully (took ${waited}s)"
      echo ""
      echo "  ${GREEN}▶${RESET}  Command Center: ${CYAN}http://${AGENT_HOST}:${AGENT_PORT}/runtime/command-center${RESET}"
      echo "  ${GREEN}▶${RESET}  Health:         ${CYAN}http://${AGENT_HOST}:${AGENT_PORT}/api/runtime/control-plane/ping${RESET}"
      echo "  ${GREEN}▶${RESET}  Status:         ${CYAN}http://${AGENT_HOST}:${AGENT_PORT}/api/runtime/status${RESET}"
      echo "  ${GREEN}▶${RESET}  Log:            ${GRAY}tail -f $AGENT_LOG_FILE${RESET}"
      echo ""
      echo "  Stop:  ${GRAY}$0 stop${RESET}"
      echo ""
      return 0
    fi
  done

  # Timeout — check if process is at least still alive
  if kill -0 "$agent_pid" 2>/dev/null; then
    local listening_pid
    listening_pid="$(find_pid_by_port "$AGENT_PORT")"
    if [ -n "$listening_pid" ]; then
      echo "$listening_pid" > "$AGENT_PID_FILE"
    fi
    log_warn "runtime-agent started (PID $agent_pid) but health check timed out after ${HEALTH_CHECK_TIMEOUT}s"
    log_warn "The control-plane may be unreachable. Check:"
    log_warn "  tail -f $AGENT_LOG_FILE"
    log_warn "  $0 health"
    log_warn ""
    log_warn "To stop: $0 stop"
    return 0
  else
    log_err "runtime-agent failed to start. Check: tail -50 $AGENT_LOG_FILE"
    rm -f "$AGENT_PID_FILE"
    return 1
  fi
}

# ═══════════════════════════════════════════════════════════════════════
#  COMMAND: stop
# ═══════════════════════════════════════════════════════════════════════
cmd_stop() {
  local pid
  pid="$(get_pid)"

  # ── If PID file exists but process is dead, clean up ──────────────────
  if [ -n "$pid" ] && ! kill -0 "$pid" 2>/dev/null; then
    log_info "Process PID $pid is dead (stale PID file). Cleaning up."
    rm -f "$AGENT_PID_FILE"
    pid=""
  fi

  # ── No PID file → try to find by port ─────────────────────────────────
  if [ -z "$pid" ]; then
    pid="$(find_pid_by_port "$AGENT_PORT")"
    if [ -n "$pid" ]; then
      log_info "No PID file, but found process PID $pid on port $AGENT_PORT"
    fi
  fi

  if [ -z "$pid" ]; then
    # Double-check: maybe a stale process is still clinging to the port
    if ! port_is_free "$AGENT_PORT"; then
      log_warn "Port $AGENT_PORT is occupied but cannot identify the process."
      log_warn "Attempting aggressive port cleanup..."
      kill_port "$AGENT_PORT"
      sleep 0.5
      if port_is_free "$AGENT_PORT"; then
        log_ok "Port $AGENT_PORT freed after cleanup."
      else
        log_err "Port $AGENT_PORT is still occupied. Manual intervention required."
        return 1
      fi
    fi
    log_info "No runtime-agent process found."
    rm -f "$AGENT_PID_FILE"
    return 0
  fi

  log_info "Stopping runtime-agent (PID $pid)..."

  # Graceful shutdown: SIGTERM first
  signal_daemon "$pid" TERM

  local waited=0
  while [ $waited -lt "$GRACEFUL_TIMEOUT" ] && kill -0 "$pid" 2>/dev/null; do
    sleep 1
    waited=$((waited + 1))
  done

  if kill -0 "$pid" 2>/dev/null; then
    log_warn "Process did not stop after ${GRACEFUL_TIMEOUT}s. Sending SIGKILL."
    signal_daemon "$pid" KILL
    sleep 1
  fi

  if kill -0 "$pid" 2>/dev/null; then
    log_err "Failed to stop process (PID $pid). Trying aggressive port cleanup..."
    kill_port "$AGENT_PORT"
    sleep 0.5
    if port_is_free "$AGENT_PORT"; then
      log_ok "Port freed after aggressive cleanup."
    else
      log_err "Port $AGENT_PORT is still occupied. Check manually: lsof -i :$AGENT_PORT"
      return 1
    fi
  fi

  # Verify port is actually free
  if ! port_is_free "$AGENT_PORT"; then
    log_warn "Process killed but port $AGENT_PORT is still occupied; cleaning up listener on that port."
    kill_port "$AGENT_PORT"
    log_warn "Waiting up to 5s for port to free..."
    local pw=0
    while [ $pw -lt 5 ] && ! port_is_free "$AGENT_PORT"; do
      sleep 1
      pw=$((pw + 1))
    done
    if ! port_is_free "$AGENT_PORT"; then
      log_err "Port $AGENT_PORT still occupied after waiting. Try again in a few seconds."
      return 1
    fi
  fi

  rm -f "$AGENT_PID_FILE"
  log_ok "runtime-agent stopped (port $AGENT_PORT free)."


}

# ═══════════════════════════════════════════════════════════════════════
#  COMMAND: restart
# ═══════════════════════════════════════════════════════════════════════
cmd_restart() {
  if [ "$CONTROL_PLANE_MODE" != "v1" ]; then
    log_err "CONTROL_PLANE_MODE_DISABLED: only v1 is enabled"
    return 1
  fi

  banner "Restarting runtime-agent..."
  echo ""
  cmd_stop
  echo ""
  # Wait until port is actually free (up to 10s for OS socket cleanup)
  if ! port_is_free "$AGENT_PORT"; then
    log_info "Waiting for port $AGENT_PORT to be released..."
    local rw=0
    while [ $rw -lt 10 ] && ! port_is_free "$AGENT_PORT"; do
      sleep 1
      rw=$((rw + 1))
    done
    if ! port_is_free "$AGENT_PORT"; then
      log_err "Port $AGENT_PORT still occupied after ${rw}s. Cannot restart."
      log_err "Try: lsof -i :$AGENT_PORT"
      return 1
    fi
  fi
  cmd_start
}

# ═══════════════════════════════════════════════════════════════════════
#  COMMAND: logs
# ═══════════════════════════════════════════════════════════════════════
cmd_logs() {
  if [ -f "$AGENT_LOG_FILE" ]; then
    echo "=== runtime-agent log: $AGENT_LOG_FILE ==="
    echo ""
    tail -100 "$AGENT_LOG_FILE"
    echo ""
    echo "(Use 'tail -f $AGENT_LOG_FILE' to follow)"
  else
    log_warn "No log file found at $AGENT_LOG_FILE"
  fi
}

# ═══════════════════════════════════════════════════════════════════════
#  Main dispatcher
# ═══════════════════════════════════════════════════════════════════════
usage() {
  echo "Usage: $0 {start|stop|restart|status|health|logs|token}"
  echo ""
  echo "  start    Start runtime-agent using V1 Hub/Manager"
  echo "  stop     Stop runtime-agent"
  echo "  restart  Stop and start again"
  echo "  status   Show process status for runtime-agent"
  echo "  health   Quick HTTP health probe (exit code 0 = healthy)"
  echo "  logs     Show recent log output (runtime-agent)"
  echo "  token    Print the configured operator Token for the command center"
  echo ""
  echo "Environment overrides:"
  echo "  AGENT_HOST, AGENT_PORT, AGENT_CONFIG_PATH, AGENT_PID_FILE, AGENT_LOG_DIR"
  echo "  CONTROL_PLANE_BASE_URL, CONTROL_PLANE_MODE"
  echo "  RUNTIME_AGENT_LLM_PROVIDER, RUNTIME_AGENT_LLM_BASE_URL, RUNTIME_AGENT_LLM_API_KEY"
  echo "  RUNTIME_AGENT_LLM_PLANNER_MODEL, RUNTIME_AGENT_LLM_REVIEWER_MODEL"
  echo ""
  echo "Examples:"
  echo "  $0 start"
  echo "  $0 status"
  echo "  AGENT_PORT=8097 RUNTIME_AGENT_LLM_API_KEY=sk-xxx $0 start"
  exit 1
}

# ── Trap to clean PIDs on Ctrl+C when running in foreground ─────────────
trap_cleanup() {
  if is_running; then
    log_warn "Caught interrupt signal. Shutting down..."
    cmd_stop
  fi
  exit 0
}

case "${1:-}" in
  token)
    if [[ -z "${RUNTIME_AGENT_API_TOKEN:-}" ]]; then
      echo "No RUNTIME_AGENT_API_TOKEN is configured; check RUNTIME_AGENT_ENV_FILE or the service environment." >&2
      exit 1
    fi
    printf '%s\n' "$RUNTIME_AGENT_API_TOKEN"
    ;;
  start)
    cmd_start
    ;;
  stop)
    cmd_stop
    ;;
  restart)
    cmd_restart
    ;;
  status)
    cmd_status
    ;;
  health)
    cmd_health
    ;;
  logs)
    cmd_logs
    ;;
  *)
    usage
    ;;
esac
