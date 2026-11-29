#!/bin/bash
set -euo pipefail

base_repo="${BASE_IMAGE_REPO:-ghcr.io/gaeaincloud/gaeactor-build-base}"
base_tag="${1:-$(date +%Y%m%d)}"
dockerfile="${DOCKERFILE_NATIVE_ARM64:-Dockerfile.base.native-arm64}"
push_image="${PUSH:-0}"
base_image="${BASE_IMAGE:-ubuntu:22.04}"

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

resolve_ubuntu_member() {
    local archive="$1"
    local archive_entries nested_matches=() entry

    if tar -tzf "${archive}" ./ubuntu.tar >/dev/null 2>&1; then
        printf '%s\n' "./ubuntu.tar"
        return 0
    fi

    archive_entries="$(tar -tzf "${archive}")" || return 1
    while IFS= read -r entry; do
        [[ -z "${entry}" ]] && continue
        if [[ "${entry}" == */ubuntu.tar && "${entry}" != "./ubuntu.tar" ]]; then
            nested_matches+=("${entry}")
        fi
    done <<<"${archive_entries}"

    if [[ "${#nested_matches[@]}" -eq 1 ]]; then
        printf '%s\n' "${nested_matches[0]}"
        return 0
    fi

    return 1
}

third_tarball="${THIRD_TARBALL_ARM64:-${THIRD_TARBALL:-}}"
if [[ -z "${third_tarball}" ]]; then
    third_tarball="$(find_latest_tarball "assets/3rd_linux_arm64_*.tar.gz" || true)"
fi

if [[ -z "${third_tarball}" ]]; then
    echo "Missing assets/3rd_linux_arm64_*.tar.gz" >&2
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

empty_tarball="${EMPTY_TARBALL_ARM64:-assets/gaeactor_linux_arm64_empty.tar.gz}"
empty_tarball="${empty_tarball#./}"
if [[ ! -f "${empty_tarball}" ]]; then
    echo "Missing ${empty_tarball}" >&2
    exit 1
fi

if [[ "${empty_tarball}" != assets/* ]]; then
    echo "Empty template tarball must be under assets/ for Docker build context: ${empty_tarball}" >&2
    exit 1
fi

if ! docker image inspect "${base_image}" >/dev/null 2>&1; then
    ubuntu_member=""

    echo "Loading bundled ARM base image archive from ${empty_tarball}"
    ubuntu_member="$(resolve_ubuntu_member "${empty_tarball}" || true)"
    if [[ -z "${ubuntu_member}" ]]; then
        echo "Missing ubuntu.tar inside ${empty_tarball}" >&2
        echo "Expected ubuntu.tar at archive root or under one top-level template directory." >&2
        exit 1
    fi

    tar -xOf "${empty_tarball}" "${ubuntu_member}" | docker load
fi

if ! docker image inspect "${base_image}" >/dev/null 2>&1; then
    echo "Base image not available after loading bundled archive: ${base_image}" >&2
    exit 1
fi

docker build -f "${dockerfile}" \
    --build-arg BASE_IMAGE="${base_image}" \
    --build-arg THIRD_TARBALL="${third_tarball}" \
    --build-arg EMPTY_TARBALL="${empty_tarball}" \
    --build-arg HTTP_PROXY="${HTTP_PROXY:-}" \
    --build-arg HTTPS_PROXY="${HTTPS_PROXY:-}" \
    --build-arg NO_PROXY="${NO_PROXY:-}" \
    --build-arg http_proxy="${http_proxy:-${HTTP_PROXY:-}}" \
    --build-arg https_proxy="${https_proxy:-${HTTPS_PROXY:-}}" \
    --build-arg no_proxy="${no_proxy:-${NO_PROXY:-}}" \
    -t "${base_repo}:native-arm64-${base_tag}" \
    -t "${base_repo}:native-arm64-latest" .

if [[ "${push_image}" == "1" ]]; then
    docker push "${base_repo}:native-arm64-${base_tag}"
    docker push "${base_repo}:native-arm64-latest"
fi
