#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"
WORKSPACE_ROOT="${LAVIC_WORKSPACE_ROOT:-$(cd "${PROJECT_DIR}/.." && pwd)}"
SCOPE="${FINISH_CHECK_SCOPE:-changed}"

usage() {
  echo "Usage: $0 [--scope changed|all]" >&2
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --scope)
      if [[ $# -lt 2 ]]; then
        usage
        exit 1
      fi
      SCOPE="$2"
      shift 2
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

case "${SCOPE}" in
  changed|all)
    ;;
  *)
    echo "Invalid scope: ${SCOPE}. Use 'changed' or 'all'." >&2
    exit 1
    ;;
esac

if ! git -C "${WORKSPACE_ROOT}" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  echo "Invalid workspace root: ${WORKSPACE_ROOT}" >&2
  exit 1
fi

if git -C "${WORKSPACE_ROOT}" ls-files --error-unmatch LaViC3DWEB/yarn.lock >/dev/null 2>&1; then
  echo "Finish check failed: LaViC3DWEB/yarn.lock must not be tracked." >&2
  echo "Use npm with LaViC3DWEB/package-lock.json as the canonical frontend lockfile." >&2
  exit 1
fi

status_lines="$(git -C "${WORKSPACE_ROOT}" status --porcelain)"
if [[ -z "${status_lines}" ]]; then
  echo "[OK] monorepo: clean"
  echo "Finish check passed: clean workspace."
  exit 0
fi

had_untracked_or_conflict=0
had_tracked_changes=0

echo "[INFO] monorepo:"
while IFS= read -r line; do
  [[ -z "${line}" ]] && continue
  case "${line:0:2}" in
    "??")
      echo "  [UNTRACKED] ${line:3}"
      had_untracked_or_conflict=1
      ;;
    "UU"|"AA"|"DD"|"AU"|"UA"|"DU"|"UD")
      echo "  [CONFLICT] ${line}"
      had_untracked_or_conflict=1
      ;;
    *)
      echo "  [TRACKED] ${line}"
      had_tracked_changes=1
      ;;
  esac
done <<< "${status_lines}"

if [[ "${had_untracked_or_conflict}" == "1" ]]; then
  echo "Finish check failed: untracked or conflict files detected." >&2
  echo "Stage intentional files or move temporary files into ignored runtime paths." >&2
  exit 1
fi

if [[ "${had_tracked_changes}" == "1" ]]; then
  echo "Finish check passed with tracked changes present."
  echo "Ensure staged set is intentional before commit."
  exit 0
fi

echo "Finish check passed: clean workspace."
