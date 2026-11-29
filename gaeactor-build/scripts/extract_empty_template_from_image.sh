#!/usr/bin/env bash
set -euo pipefail

BASE_IMAGE="${BASE_IMAGE:-ghcr.io/gaeaincloud/gaeactor-build-base:latest}"
EMPTY_TARBALL_PATH="${EMPTY_TARBALL_PATH:-/opt/gaeactor/assets/gaeactor_linux_amd64_empty.tar.gz}"
OUT_FILE="${OUT_FILE:-assets/gaeactor_linux_amd64_empty.tar.gz}"

if ! command -v docker >/dev/null 2>&1; then
    echo "docker is required but not found in PATH." >&2
    exit 1
fi

tmp_dir="$(mktemp -d)"
container_id=""

cleanup() {
    if [[ -n "${container_id}" ]]; then
        docker rm -f "${container_id}" >/dev/null 2>&1 || true
    fi
    rm -rf "${tmp_dir}"
}
trap cleanup EXIT

container_id="$(docker create "${BASE_IMAGE}" true)"

tmp_tarball="${tmp_dir}/gaeactor_linux_amd64_empty.tar.gz"
docker cp "${container_id}:${EMPTY_TARBALL_PATH}" "${tmp_tarball}"

mkdir -p "$(dirname "${OUT_FILE}")"
mv -f "${tmp_tarball}" "${OUT_FILE}"

echo "Extracted ${EMPTY_TARBALL_PATH} from ${BASE_IMAGE} -> ${OUT_FILE}"
