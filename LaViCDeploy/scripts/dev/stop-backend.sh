#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/common.sh"

target="${1:-all}"

case "${target}" in
  gateway)
    stop_background "lavic-gateway"
    ;;
  user)
    stop_background "lavic-user"
    ;;
  core)
    stop_background "lavic-core"
    ;;
  all)
    stop_background "lavic-core"
    stop_background "lavic-user"
    stop_background "lavic-gateway"
    ;;
  *)
    echo "Usage: $0 <gateway|user|core|all>" >&2
    exit 1
    ;;
esac
