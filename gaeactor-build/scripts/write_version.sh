#!/bin/bash
set -euo pipefail

if [[ $# -ne 4 ]]; then
    echo "Usage: $0 <major> <minor> <revision> <build>" >&2
    exit 1
fi

ver_major="$1"
ver_minor="$2"
ver_revision="$3"
ver_build="$4"

version_file="${VERSION_FILE:-deploy/VERSION}"
workspace_root="${WORKSPACE_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)}"

build_date=$(date +"%Y-%m-%d %H:%M:%S.%3N")

monorepo_sha=$(git -C "${workspace_root}" rev-parse HEAD)

{
    echo "VER_MAJOR=${ver_major}"
    echo "VER_MINOR=${ver_minor}"
    echo "VER_REVISION=${ver_revision}"
    echo "VER_BUILD=${ver_build}"
    echo "BUILD_DATE=${build_date}"
    echo "MONOREPO_COMMIT_SHA=${monorepo_sha}"
    echo "GAEACTOR_COMMIT_SHA=${monorepo_sha}"
    echo "DYNAMODEX_COMMIT_SHA=${monorepo_sha}"
    echo "MPAR_COMMIT_SHA=${monorepo_sha}"
    echo "SAR_COMMIT_SHA=${monorepo_sha}"
    echo "Deconflictor_COMMIT_SHA=${monorepo_sha}"
    echo "CppSharedArtifacts_COMMIT_SHA=${monorepo_sha}"
} > "${version_file}"
