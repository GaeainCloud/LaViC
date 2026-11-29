#!/bin/bash
set -euo pipefail

ROOT_DIR=$(pwd)
use_local_sources="${USE_LOCAL_SOURCES:-1}"
workspace_root="${WORKSPACE_ROOT:-$(cd "${ROOT_DIR}/.." && pwd)}"
version_file="${VERSION_FILE:-${ROOT_DIR}/dist/.generated/VERSION}"
build_mode="${BUILD_MODE:-native}"

normalize_arch() {
    case "$1" in
        amd64|x86_64)
            printf '%s\n' "amd64"
            ;;
        arm64|aarch64)
            printf '%s\n' "arm64"
            ;;
        *)
            return 1
            ;;
    esac
}

target_arch_raw="${TARGET_ARCH:-amd64}"
target_arch="$(normalize_arch "${target_arch_raw}" || true)"
if [[ -z "${target_arch}" ]]; then
    echo "Unsupported TARGET_ARCH=${target_arch_raw}. Use one of: amd64, arm64" >&2
    exit 1
fi

case "${build_mode}" in
    native|cross)
        ;;
    *)
        echo "Unsupported BUILD_MODE=${build_mode}. Use one of: native, cross" >&2
        exit 1
        ;;
esac

platform="linux_${target_arch}"

parse_build_targets() {
    local raw_targets="${BUILD_PACKAGE_TARGETS:-Release,Debug}"
    local token
    local normalized
    local canonical
    local exists

    IFS=',' read -r -a _target_tokens <<<"${raw_targets}"
    build_targets=()

    for token in "${_target_tokens[@]}"; do
        normalized="$(tr -d '[:space:]' <<<"${token}")"
        [[ -z "${normalized}" ]] && continue
        normalized="$(tr '[:lower:]' '[:upper:]' <<<"${normalized}")"

        case "${normalized}" in
            RELEASE)
                canonical="Release"
                ;;
            DEBUG)
                canonical="Debug"
                ;;
            *)
                echo "Unsupported BUILD_PACKAGE_TARGETS entry: ${token}" >&2
                echo "Use comma-separated values from: Release,Debug" >&2
                exit 1
                ;;
        esac

        exists=0
        for token in "${build_targets[@]:-}"; do
            if [[ "${token}" == "${canonical}" ]]; then
                exists=1
                break
            fi
        done
        if [[ "${exists}" != "1" ]]; then
            build_targets+=("${canonical}")
        fi
    done

    if [[ "${#build_targets[@]}" -eq 0 ]]; then
        echo "BUILD_PACKAGE_TARGETS resolved to empty set." >&2
        echo "Use comma-separated values from: Release,Debug" >&2
        exit 1
    fi
}

declare -a build_targets
parse_build_targets

git config --global --add safe.directory "${workspace_root}" >/dev/null 2>&1 || true
git config --global --add safe.directory "${ROOT_DIR}" >/dev/null 2>&1 || true

for repo in \
    GaeactorEngine \
    CppSharedArtifacts \
    Deconflictor \
    MPAR \
    SAR \
    GaeactorEngineDynaModex; do
    if [[ ! -d "${workspace_root}/${repo}" ]]; then
        echo "Missing monorepo source directory: ${workspace_root}/${repo}" >&2
        exit 1
    fi
done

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

resolve_build_jobs() {
    local jobs="${BUILD_JOBS:-}"
    local low_memory_mode="${LOW_MEMORY_MODE:-0}"
    local mem_total_kb
    local swap_total_kb
    local total_budget_kb
    local low_mem_cap_gb="${ARM64_NATIVE_AUTO_SERIAL_MAX_TOTAL_MEM_GB:-12}"
    local low_mem_cap_kb=$((low_mem_cap_gb * 1024 * 1024))

    if [[ -n "${jobs}" ]]; then
        printf '%s\n' "${jobs}"
        return 0
    fi

    if [[ "${low_memory_mode}" == "1" ]]; then
        echo "[WARN] LOW_MEMORY_MODE=1: defaulting BUILD_JOBS=1." >&2
        printf '%s\n' "1"
        return 0
    fi

    jobs="$(nproc)"

    if [[ "${target_arch}:${build_mode}" != "arm64:native" ]]; then
        printf '%s\n' "${jobs}"
        return 0
    fi

    mem_total_kb="$(awk '/^MemTotal:/ {print $2; exit}' /proc/meminfo 2>/dev/null || true)"
    swap_total_kb="$(awk '/^SwapTotal:/ {print $2; exit}' /proc/meminfo 2>/dev/null || true)"
    mem_total_kb="${mem_total_kb:-0}"
    swap_total_kb="${swap_total_kb:-0}"

    if [[ ! "${mem_total_kb}" =~ ^[0-9]+$ || ! "${swap_total_kb}" =~ ^[0-9]+$ ]]; then
        printf '%s\n' "${jobs}"
        return 0
    fi

    total_budget_kb=$((mem_total_kb + swap_total_kb))
    if (( total_budget_kb < low_mem_cap_kb && jobs > 1 )); then
        echo "[WARN] Low memory budget detected for arm64 native build; defaulting BUILD_JOBS=1." >&2
        echo "[WARN] Override BUILD_JOBS explicitly if you want a different parallelism level." >&2
        jobs=1
    fi

    printf '%s\n' "${jobs}"
}

branch_name="${BRANCH_NAME:-${1:-}}"
if [[ -z "${branch_name}" ]]; then
    echo "Branch name required (BRANCH_NAME or first arg)" >&2
    exit 1
fi

build_number="${BUILD_NUMBER:-${GITHUB_RUN_NUMBER:-}}"
if [[ -z "${build_number}" ]]; then
    if [[ "${use_local_sources}" == "1" ]]; then
        build_number="$(date +%Y%m%d%H%M%S)"
    else
        echo "Build number required (BUILD_NUMBER or GITHUB_RUN_NUMBER)" >&2
        exit 1
    fi
fi

if [[ "${branch_name}" =~ ^release_([0-9]+)\.([0-9]+)\.([0-9]+)(_alpha\.([0-9]+))?$ ]]; then
    ver_major="${BASH_REMATCH[1]}"
    ver_minor="${BASH_REMATCH[2]}"
    ver_revision="${BASH_REMATCH[3]}"
elif [[ "${use_local_sources}" == "1" ]]; then
    ver_major="${VERSION_MAJOR:-0}"
    ver_minor="${VERSION_MINOR:-0}"
    ver_revision="${VERSION_REVISION:-0}"
else
    echo "Branch name must match release_<major>.<minor>.<revision> or release_<major>.<minor>.<revision>_alpha.<n>" >&2
    exit 1
fi

export BRANCH_NAME="${branch_name}"
export TARGET_ARCH="${target_arch}"
export BUILD_MODE="${build_mode}"
export WORKSPACE_ROOT="${workspace_root}"

if [[ -n "${THIRD_DIR:-}" || -n "${THIRD_DIR_ARM64:-}" ]]; then
    echo "THIRD_DIR/THIRD_DIR_ARM64 are no longer supported." >&2
    echo "Use THIRD_TARBALL/THIRD_TARBALL_ARM64 to provide third-party dependencies." >&2
    exit 1
fi

third_tarball="${THIRD_TARBALL:-}"
if [[ "${target_arch}" == "arm64" && -n "${THIRD_TARBALL_ARM64:-}" ]]; then
    third_tarball="${THIRD_TARBALL_ARM64}"
fi
if [[ -z "${third_tarball}" ]]; then
    third_tarball="$(find_latest_tarball "/opt/gaeactor/assets/3rd_${platform}_*.tar.gz" || true)"
fi
if [[ -z "${third_tarball}" ]]; then
    third_tarball="$(find_latest_tarball "${ROOT_DIR}/assets/3rd_${platform}_*.tar.gz" || true)"
fi
if [[ -z "${third_tarball}" ]]; then
    echo "Third-party tarball not found." >&2
    echo "Searched patterns:" >&2
    echo "  /opt/gaeactor/assets/3rd_${platform}_*.tar.gz" >&2
    echo "  ${ROOT_DIR}/assets/3rd_${platform}_*.tar.gz" >&2
    exit 1
fi
if [[ ! -f "${third_tarball}" ]]; then
    echo "Third-party tarball not found: ${third_tarball}" >&2
    exit 1
fi

third_tarball_stat="$(stat -c '%n|%s|%Y' "${third_tarball}")"
third_cache_root="${THIRD_CACHE_ROOT:-${ROOT_DIR}/.cache/third-party}"
third_unpack_root="${third_cache_root}/${platform}"
third_path="${third_unpack_root}/3rd/lnx"
third_cache_stamp="${third_unpack_root}/.third_tarball_fingerprint"
expected_third_cache_stamp="${target_arch}|${third_tarball_stat}"

if [[ -d "${third_path}" && -f "${third_cache_stamp}" ]] \
    && [[ "$(cat "${third_cache_stamp}")" == "${expected_third_cache_stamp}" ]]; then
    echo "Reusing cached third-party tree: ${third_path}"
else
    rm -rf "${third_unpack_root}"
    mkdir -p "${third_unpack_root}"
    tar -zxf "${third_tarball}" -C "${third_unpack_root}"
    printf '%s\n' "${expected_third_cache_stamp}" > "${third_cache_stamp}"
fi
if [[ ! -d "${third_path}" ]]; then
    echo "Unexpected third-party tarball layout (missing 3rd/lnx): ${third_tarball}" >&2
    exit 1
fi

skip_third_arch_audit="${SKIP_THIRD_ARCH_AUDIT:-0}"
if [[ "${skip_third_arch_audit}" != "1" ]]; then
    third_audit_stamp="${third_unpack_root}/.elf_arch_audit_${target_arch}.stamp"
    if [[ -f "${third_audit_stamp}" ]] && [[ "$(cat "${third_audit_stamp}")" == "${expected_third_cache_stamp}" ]]; then
        echo "Reusing cached ELF architecture audit for ${third_path} (${target_arch})."
    else
        bash scripts/audit_elf_arch.sh "${third_path}" "${target_arch}"
        printf '%s\n' "${expected_third_cache_stamp}" > "${third_audit_stamp}"
    fi
else
    echo "[WARN] SKIP_THIRD_ARCH_AUDIT=1: skipping ELF architecture audit for ${third_path}."
fi

empty_tarball="${EMPTY_TARBALL:-/opt/gaeactor/assets/gaeactor_${platform}_empty.tar.gz}"
if [[ "${target_arch}" == "arm64" && -n "${EMPTY_TARBALL_ARM64:-}" ]]; then
    empty_tarball="${EMPTY_TARBALL_ARM64}"
fi
qt_path="${QT_PATH:-/opt/Qt/5.15.2/gcc_64/lib/cmake}"
if [[ "${target_arch}" == "arm64" ]]; then
    qt_path="${QT_PATH_ARM64:-/usr/lib/aarch64-linux-gnu/cmake/Qt5}"
fi
toolchain_file_arm64="${CMAKE_TOOLCHAIN_FILE_ARM64:-${ROOT_DIR}/cmake/toolchains/linux-arm64.cmake}"

stage_debug_runtime_deps() {
    local deploy_dir="$1"
    local lib_dir="${deploy_dir}/lnx/lib"
    local qt_lib_dir

    if [[ "${target_arch}" != "amd64" ]]; then
        echo "[WARN] Skip debug runtime dependency staging for ${target_arch}." >&2
        return 0
    fi

    qt_lib_dir="$(dirname "${qt_path}")"

    mkdir -p "${lib_dir}"

    copy_lib() {
        local src="$1"
        local link_name="${2:-}"

        if [[ ! -f "${src}" ]]; then
            echo "Missing debug runtime lib: ${src}" >&2
            return 1
        fi

        cp -f "${src}" "${lib_dir}/"
        if [[ -n "${link_name}" ]]; then
            ln -sf "$(basename "${src}")" "${lib_dir}/${link_name}"
        fi
    }

    copy_qt_lib() {
        local base_name="$1"
        local versioned
        local base_file
        local major

        versioned="$(ls -1 "${qt_lib_dir}/${base_name}.so."* 2>/dev/null | sort -V | tail -n 1)"
        if [[ -z "${versioned}" ]]; then
            echo "Missing Qt runtime lib: ${qt_lib_dir}/${base_name}.so.*" >&2
            return 1
        fi

        cp -f "${versioned}" "${lib_dir}/"
        base_file="$(basename "${versioned}")"
        major="${base_file#${base_name}.so.}"
        major="${major%%.*}"

        ln -sf "${base_file}" "${lib_dir}/${base_name}.so.${major}"
        ln -sf "${base_file}" "${lib_dir}/${base_name}.so"
    }

    copy_lib "${third_path}/curl-8.4.0/Debug/lib/libcurl-d.so.4.8.0" "libcurl-d.so.4"
    copy_lib "${third_path}/gdal-3.7.0/Debug/lib/libgdald.so.33.3.7.0" "libgdald.so.33"
    copy_lib "${third_path}/ecal-5.12.4/Debug/lib/libhdf5_debug.so.103.4.0" "libhdf5_debug.so.103"
    copy_lib "${third_path}/ecal-5.12.4/Debug/lib/libhdf5_cpp_debug.so.103.4.2" "libhdf5_cpp_debug.so.103"
    copy_lib "${third_path}/ecal-5.12.4/Debug/lib/libprotobufd.so.3.21.12.0" "libprotobufd.so.32"
    copy_lib "${third_path}/ecal-5.12.4/Debug/lib/libprotobuf-lited.so.3.21.12.0" "libprotobuf-lited.so.32"
    copy_lib "${third_path}/oneTBB-2021.13/Debug/lib/libtbb_debug.so.12.13" "libtbb_debug.so.12"
    copy_lib "${third_path}/oneTBB-2021.13/Debug/lib/libtbbmalloc_proxy_debug.so.2.13" "libtbbmalloc_proxy_debug.so.2"
    copy_lib "${third_path}/oneTBB-2021.13/Debug/lib/libtbbmalloc_debug.so.2.13" "libtbbmalloc_debug.so.2"
    copy_lib "${third_path}/hiredis/Debug/lib/libhiredisd.so.1.2.1-dev"
    copy_lib "${third_path}/libhv-1.3.0/Debug/lib/libhv.so"

    copy_qt_lib "libQt5OpenGL"
    copy_qt_lib "libQt5WaylandClient"
}

echo "Using third-party tarball: ${third_tarball}"
echo "Using third-party path: ${third_path}"
echo "Build package targets: ${build_targets[*]}"

mkdir -p "$(dirname "${version_file}")"
VERSION_FILE="${version_file}" bash scripts/write_version.sh "${ver_major}" "${ver_minor}" "${ver_revision}" "${build_number}"

build_one() {
    local build_type="$1"
    local build_tag
    build_tag=$(echo "${build_type}" | tr '[:upper:]' '[:lower:]')

    local build_dir="${ROOT_DIR}/build_${build_tag}"
    local install_dir="${ROOT_DIR}/build_bin/${build_tag}"
    local deploy_dir="${ROOT_DIR}/deploy_bin/${build_tag}"
    local clean_build_dir="${CLEAN_BUILD_DIR:-0}"

    if [[ "${clean_build_dir}" == "1" ]]; then
        rm -rf "${build_dir}"
    fi
    rm -rf "${install_dir}" "${deploy_dir}"
    mkdir -p "${build_dir}" "${install_dir}" "${deploy_dir}"

    local -a cmake_args
    cmake_args=(
        -B "${build_dir}"
        -S "${ROOT_DIR}"
        -DCMAKE_BUILD_TYPE="${build_type}"
        -DCMAKE_INSTALL_PREFIX="${install_dir}"
        -DDEPLOY_PATH="${deploy_dir}"
        -DPROJECT_PATH="${workspace_root}"
        -D3RD_PATH="${third_path}"
        -DQT_PATH="${qt_path}"
    )

    if [[ "${target_arch}" == "arm64" && "${build_mode}" == "cross" ]]; then
        if [[ ! -f "${toolchain_file_arm64}" ]]; then
            echo "Missing ARM64 toolchain file: ${toolchain_file_arm64}" >&2
            exit 1
        fi
        cmake_args+=(-DCMAKE_TOOLCHAIN_FILE="${toolchain_file_arm64}")
    fi

    cmake "${cmake_args[@]}"

    local job_count
    job_count="$(resolve_build_jobs)"
    cmake --build "${build_dir}" --parallel "${job_count}"
    cmake --install "${build_dir}"

    bash scripts/post_install_cleanup.sh "${deploy_dir}"
    if [[ "${build_type}" == "Debug" ]]; then
        stage_debug_runtime_deps "${deploy_dir}"
    fi
    VERSION_FILE="${version_file}" \
        RUNTIME_DEP_THIRD_PATH="${third_path}" \
        bash scripts/package.sh "${build_type}" "${branch_name}" "${ver_major}" "${ver_minor}" "${ver_revision}" "${build_number}" "${deploy_dir}" "${empty_tarball}" "${ROOT_DIR}/dist" "${target_arch}"
}

for build_target in "${build_targets[@]}"; do
    build_one "${build_target}"
done
