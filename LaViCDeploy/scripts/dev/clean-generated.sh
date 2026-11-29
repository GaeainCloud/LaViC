#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"
ENV_FILE="${LAVIC_DEV_ENV_FILE:-${PROJECT_DIR}/.env.dev}"
if [[ -f "${ENV_FILE}" ]]; then
  set -a
  source "${ENV_FILE}"
  set +a
fi

LAVIC_WORKSPACE_ROOT="${LAVIC_WORKSPACE_ROOT:-$(cd "${PROJECT_DIR}/.." && pwd)}"
LAVIC_RUNTIME_ROOT="${LAVIC_RUNTIME_ROOT:-${HOME}/.lavic/runtime}"
DEV_STATE_DIR="${DEV_STATE_DIR:-${LAVIC_RUNTIME_ROOT}/dev-state}"
WORKSPACE_ROOT="${LAVIC_WORKSPACE_ROOT}"
lavic_service_dir="${WORKSPACE_ROOT}/LaViCServiceRemix"

FULL=0

usage() {
  echo "Usage: $0 [--full]" >&2
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --full)
      FULL=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      usage
      exit 1
      ;;
  esac
done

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

is_path_allowed() {
  local target="$1"
  shift
  local root

  for root in "$@"; do
    if is_path_within "${target}" "${root}"; then
      return 0
    fi
  done

  return 1
}

remove_path() {
  local target="$1"
  shift

  local allow_roots=("$@")
  if [[ ${#allow_roots[@]} -eq 0 ]]; then
    echo "[WARN] No allowlist roots provided for cleanup target: ${target}" >&2
    return 1
  fi

  if [[ ! -e "${target}" && ! -L "${target}" ]]; then
    return 0
  fi

  if ! is_path_allowed "${target}" "${allow_roots[@]}"; then
    echo "[WARN] Skip unsafe cleanup target: ${target}" >&2
    echo "       Allowed roots: ${allow_roots[*]}" >&2
    return 1
  fi

  if rm -rf "${target}" 2>/dev/null; then
    echo "Removed ${target}"
  else
    echo "[WARN] Could not remove ${target}. Run: sudo rm -rf '${target}'" >&2
  fi
}

remove_untracked_service_logs() {
  local repo_root="$1"
  local log_pattern='LaViCServiceRemix/lavic_core/src/main/resources/serviceData/logs/*.log'
  local dry_run

  if [[ ! -d "${repo_root}/.git" ]]; then
    return 0
  fi

  dry_run="$(git -C "${repo_root}" clean -f -n -- "${log_pattern}" 2>/dev/null | sed -n 's/^Would remove //p' || true)"
  if [[ -z "${dry_run}" ]]; then
    return 0
  fi

  git -C "${repo_root}" clean -f -- "${log_pattern}" >/dev/null 2>&1 || true
  echo "Removed untracked LaViCServiceRemix runtime logs"
}

remove_ignored_service_targets() {
  local repo_root="$1"
  local service_repo="$2"
  local removed=0

  if [[ ! -d "${repo_root}/.git" ]]; then
    return 0
  fi

  while IFS= read -r -d '' target_dir; do
    local rel
    rel="${target_dir#${repo_root}/}"
    if git -C "${repo_root}" check-ignore -q "${rel}/"; then
      rm -rf "${target_dir}" >/dev/null 2>&1 || true
      removed=1
    fi
  done < <(find "${service_repo}" -type d -name target -print0 2>/dev/null)

  if [[ "${removed}" == "1" ]]; then
    echo "Removed ignored LaViCServiceRemix target directories"
  fi
}

if [[ -x "${SCRIPT_DIR}/stop-all.sh" ]]; then
  "${SCRIPT_DIR}/stop-all.sh" >/dev/null 2>&1 || true
fi

remove_path "${PROJECT_DIR}/.dev" "${PROJECT_DIR}"
remove_path "${DEV_STATE_DIR}" "${LAVIC_RUNTIME_ROOT}" "${PROJECT_DIR}"
remove_path "/tmp/lavic-engine" "/tmp"
remove_untracked_service_logs "${WORKSPACE_ROOT}"

if [[ "${FULL}" == "1" ]]; then
  gaeactor_build_dir="${WORKSPACE_ROOT}/gaeactor-build"
  lavic_web_dir="${WORKSPACE_ROOT}/LaViC3DWEB"

  remove_path "${gaeactor_build_dir}/3rd" "${gaeactor_build_dir}"
  remove_path "${gaeactor_build_dir}/build_bin" "${gaeactor_build_dir}"
  remove_path "${gaeactor_build_dir}/build_debug" "${gaeactor_build_dir}"
  remove_path "${gaeactor_build_dir}/build_release" "${gaeactor_build_dir}"
  remove_path "${gaeactor_build_dir}/deploy_bin" "${gaeactor_build_dir}"
  remove_path "${gaeactor_build_dir}/dist" "${gaeactor_build_dir}"

  if [[ -d "${lavic_service_dir}" ]]; then
    remove_ignored_service_targets "${WORKSPACE_ROOT}" "${lavic_service_dir}"
  fi

  remove_path "${lavic_web_dir}/node_modules" "${lavic_web_dir}"

  if command -v docker >/dev/null 2>&1 && docker ps >/dev/null 2>&1; then
    docker volume ls --format '{{.Name}}' \
      | rg '^lavic-full-debug' \
      | xargs -r docker volume rm >/dev/null 2>&1 || true
    echo "Removed lavic-full-debug docker volumes (if present)"
  else
    echo "[WARN] Docker is not available in this shell; skip volume cleanup." >&2
  fi
fi

echo "Generated state cleanup complete."
