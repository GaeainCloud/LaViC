#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="${SCRIPT_DIR}"
DEPLOY_DIR="${REPO_ROOT}/LaViCDeploy"
DEFAULT_OODA_CHAIN_LOG_FILE="${DEPLOY_DIR}/.dev/runtime/serviceData/logs/lavic_ooda_chain.log"

export LAVIC_OODA_CHAIN_DISABLED="${LAVIC_OODA_CHAIN_DISABLED:-1}"
export LAVIC_OODA_CHAIN_FILE_LOG="${LAVIC_OODA_CHAIN_FILE_LOG:-0}"
export LAVIC_OODA_CHAIN_STDOUT="${LAVIC_OODA_CHAIN_STDOUT:-0}"
export LAVIC_DEBUG_OODA_CHAIN="${LAVIC_DEBUG_OODA_CHAIN:-0}"
export LAVIC_DEBUG_COVERAGE_ECHO="${LAVIC_DEBUG_COVERAGE_ECHO:-0}"
export LAVIC_OODA_CHAIN_ACTION_LOG="${LAVIC_OODA_CHAIN_ACTION_LOG:-0}"

for port in 3010 8096; do
  pids="$(ss -ltnp 2>/dev/null | awk -v p=":${port}" '$4 ~ p {print $NF}' | grep -o 'pid=[0-9]*' | cut -d= -f2 | sort -u || true)"
  if [[ -n "${pids}" ]]; then
    kill ${pids} || true
  fi
done

cd "${DEPLOY_DIR}"

if [[ ! -f ".env.dev" ]]; then
  echo "Missing ${DEPLOY_DIR}/.env.dev"
  exit 1
fi

if [[ -n "${LAVIC_OODA_CHAIN_DISABLED}" && "${LAVIC_OODA_CHAIN_DISABLED}" != "0" ]]; then
  echo "OODA chain logging: disabled"
elif [[ -n "${LAVIC_OODA_CHAIN_FILE_LOG}" && "${LAVIC_OODA_CHAIN_FILE_LOG}" != "0" ]]; then
  export LAVIC_OODA_CHAIN_LOG_FILE="${LAVIC_OODA_CHAIN_LOG_FILE:-${DEFAULT_OODA_CHAIN_LOG_FILE}}"
  mkdir -p "$(dirname "${LAVIC_OODA_CHAIN_LOG_FILE}")"
  echo "OODA chain file log: ${LAVIC_OODA_CHAIN_LOG_FILE}"
else
  echo "OODA chain file log: disabled"
fi

echo "Using LaViC workspace: ${REPO_ROOT}"

echo "[1/3] Stopping LaViC..."
./scripts/dev/stop-all.sh || true

echo "[2/3] Building and starting LaViC from the current workspace..."
./scripts/dev/start-all.sh "$@"

echo "[3/3] Running smoke checks..."
./scripts/dev/smoke.sh

echo "LaViC is ready."
