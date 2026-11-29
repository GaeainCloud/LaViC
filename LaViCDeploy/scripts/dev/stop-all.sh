#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

"${SCRIPT_DIR}/stop-web.sh" || true
"${SCRIPT_DIR}/stop-backend.sh" all || true
# stop-static-engine may SIGKILL its own launcher shell; swallow noisy shell diagnostics.
{ bash -lc "\"${SCRIPT_DIR}/stop-static-engine.sh\""; } >/dev/null 2>&1 || true
"${SCRIPT_DIR}/down-infra.sh" || true

echo "Full-debug stack stopped."
