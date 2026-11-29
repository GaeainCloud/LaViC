#!/bin/bash
set -euo pipefail

base_repo="${BASE_IMAGE_REPO:-ghcr.io/gaeaincloud/gaeactor-build-base}"
base_tag="${1:-$(date +%Y%m%d)}"
push_image="${PUSH:-0}"

find_latest_tarball() {
    local pattern="$1"
    local candidates=()
    local nullglob_state

    nullglob_state=$(shopt -p nullglob)
    shopt -s nullglob
    candidates=(${pattern})
    eval "${nullglob_state}"

    if [[ ${#candidates[@]} -eq 0 ]]; then
        return 1
    fi

    printf '%s\n' "${candidates[@]}" | sort -V | tail -n 1
}

third_tarball="${THIRD_TARBALL:-}"
if [[ -z "${third_tarball}" ]]; then
    third_tarball="$(find_latest_tarball "assets/3rd_linux_amd64_*.tar.gz" || true)"
fi

if [[ -z "${third_tarball}" ]]; then
    echo "Missing assets/3rd_linux_amd64_*.tar.gz" >&2
    exit 1
fi

third_tarball="${third_tarball#./}"
if [[ ! -f "${third_tarball}" ]]; then
    echo "Third-party tarball not found: ${third_tarball}" >&2
    exit 1
fi

if [[ "${third_tarball}" != assets/* ]]; then
    echo "Third-party tarball must be under assets/ for Docker build context: ${third_tarball}" >&2
    exit 1
fi

empty_tarball="assets/gaeactor_linux_amd64_empty.tar.gz"
if [[ ! -f "${empty_tarball}" ]]; then
    echo "Missing ${empty_tarball}" >&2
    exit 1
fi

docker build -f Dockerfile.base \
    --build-arg THIRD_TARBALL="${third_tarball}" \
    --build-arg EMPTY_TARBALL="${empty_tarball}" \
    -t "${base_repo}:${base_tag}" \
    -t "${base_repo}:latest" .

if [[ "${push_image}" == "1" ]]; then
    docker push "${base_repo}:${base_tag}"
    docker push "${base_repo}:latest"
fi
