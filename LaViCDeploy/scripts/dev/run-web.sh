#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

require_cmd npm
require_env APP_ENV

WEB_ROOT="${LAVIC_WEB_REPO_DIR:-${LAVIC_WORKSPACE_ROOT}/LaViC3DWEB}"
if [[ ! -f "${WEB_ROOT}/package.json" ]]; then
  echo "LaViC3DWEB repo not found at ${WEB_ROOT}" >&2
  exit 1
fi

mode="${1:-foreground}"
config_dir="${WEB_ROOT}/public/js/config"
config_source="${config_dir}/index.${APP_ENV}.js"

if [[ ! -f "${config_source}" ]]; then
  echo "Unsupported APP_ENV for web config: ${APP_ENV}" >&2
  echo "Expected file: ${config_source}" >&2
  exit 1
fi

echo "Using web config profile APP_ENV=${APP_ENV} (served as /js/config/index.js from ${config_source})"

web_public_host="${LAVIC_WEB_PUBLIC_HOST:-${LAVIC_DEV_PUBLIC_HOST}}"
web_gateway_port="${GATEWAY_PORT:-7980}"
web_base_url="${LAVIC_WEB_BASE_URL:-http://${web_public_host}:${web_gateway_port}/api/v1}"
web_ws_url="${LAVIC_WEB_WS_URL:-${web_public_host}:${web_gateway_port}/}"
web_review_url="${LAVIC_WEB_REVIEW_URL:-${GAEACTOR_REVIEW_URL:-http://${web_public_host}:19088}}"
web_gaeactor_hub_url="${LAVIC_WEB_GAEA_HUB_URL:-}"
web_gaeactor_ws_url="${LAVIC_WEB_GAEA_WS_URL:-}"
web_gaeactor_review_ws_url="${LAVIC_WEB_GAEA_REVIEW_WS_URL:-}"
web_gaeactor_manager_ws_url="${LAVIC_WEB_GAEA_MANAGER_WS_URL:-}"
web_to_outher_url="${LAVIC_WEB_TO_OUTHER_URL:-http://${web_public_host}:${web_gateway_port}}"
web_neo4j_url="${LAVIC_WEB_NEO4J_URL:-}"
neo4j_uri_host=""
if [[ -z "${web_neo4j_url}" ]]; then
  neo4j_uri_host="$(extract_url_host "${NEO4J_URI:-}")"
  if [[ -n "${NEO4J_URI:-}" ]] && { [[ "${LAVIC_PREFER_LOOPBACK_PUBLIC_HOST:-0}" == "1" ]] || ! is_loopback_host "${neo4j_uri_host}"; }; then
    web_neo4j_url="${NEO4J_URI}"
  else
    web_neo4j_url="bolt://${web_public_host}:${NEO4J_BOLT_PORT:-7687}"
  fi
fi
echo "Serving browser-facing web config for host ${web_public_host}"

npm_install_fallback="${WEB_NPM_INSTALL_FALLBACK:-1}"
if [[ ! -d "${WEB_ROOT}/node_modules" ]]; then
  (
    cd "${WEB_ROOT}"
    if ! npm ci --no-audit --no-fund; then
      if [[ "${npm_install_fallback}" == "1" ]]; then
        echo "[WARN] npm ci failed; trying fallback install for local dev reliability."
        npm install --prefer-offline --no-audit --no-fund --legacy-peer-deps --no-package-lock
      else
        echo "npm ci failed and WEB_NPM_INSTALL_FALLBACK=${npm_install_fallback}." >&2
        echo "Set WEB_NPM_INSTALL_FALLBACK=1 to allow local fallback install." >&2
        exit 1
      fi
    fi
  )
fi

cmd="cd \"${WEB_ROOT}\" && APP_ENV=\"${APP_ENV}\" LAVIC_WEB_PUBLIC_HOST=\"${web_public_host}\" LAVIC_WEB_BASE_URL=\"${web_base_url}\" LAVIC_WEB_WS_URL=\"${web_ws_url}\" LAVIC_WEB_REVIEW_URL=\"${web_review_url}\" LAVIC_WEB_GAEA_HUB_URL=\"${web_gaeactor_hub_url}\" LAVIC_WEB_GAEA_WS_URL=\"${web_gaeactor_ws_url}\" LAVIC_WEB_GAEA_REVIEW_WS_URL=\"${web_gaeactor_review_ws_url}\" LAVIC_WEB_GAEA_MANAGER_WS_URL=\"${web_gaeactor_manager_ws_url}\" LAVIC_WEB_TO_OUTHER_URL=\"${web_to_outher_url}\" LAVIC_WEB_NEO4J_URL=\"${web_neo4j_url}\" npm run dev -- --host 0.0.0.0 --port ${WEB_DEV_PORT:-5173}"

if [[ "${mode}" == "--background" ]]; then
  start_background "lavic-web-dev" "${cmd}"
else
  bash -lc "${cmd}"
fi
