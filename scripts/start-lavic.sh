#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
DEPLOY_DIR="${REPO_ROOT}/LaViCDeploy"

if [[ ! -d "${DEPLOY_DIR}" ]]; then
  echo "Missing deploy directory: ${DEPLOY_DIR}" >&2
  exit 1
fi

if [[ ! -f "${DEPLOY_DIR}/.env.dev" ]]; then
  echo "Missing env file: ${DEPLOY_DIR}/.env.dev" >&2
  exit 1
fi

cd "${DEPLOY_DIR}"
exec ./scripts/dev/start-all.sh --skip-engine-build "$@"
