#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

# The packaged kill script matches the bare group name with pgrep -f and can
# terminate this wrapper before precise cleanup runs.
cleanup_static_gaeactor_processes
