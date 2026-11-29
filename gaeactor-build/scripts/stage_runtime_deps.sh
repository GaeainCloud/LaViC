#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 ]]; then
    echo "Usage: $0 <deploy_path> <target_arch> [third_path]" >&2
    exit 1
fi

deploy_path="$1"
target_arch_raw="$2"
third_path="${3:-}"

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

target_arch="$(normalize_arch "${target_arch_raw}" || true)"
if [[ -z "${target_arch}" ]]; then
    echo "Unsupported target arch: ${target_arch_raw}. Use one of: amd64, arm64" >&2
    exit 1
fi

if ! command -v file >/dev/null 2>&1; then
    echo "file is required but not found in PATH." >&2
    exit 1
fi

readelf_bin=""
if command -v readelf >/dev/null 2>&1; then
    readelf_bin="$(command -v readelf)"
elif command -v llvm-readelf >/dev/null 2>&1; then
    readelf_bin="$(command -v llvm-readelf)"
else
    echo "readelf is required but not found in PATH (checked: readelf, llvm-readelf)." >&2
    exit 1
fi

runtime_root="${deploy_path}/lnx"
lib_dir="${runtime_root}/lib"
if [[ ! -d "${runtime_root}" ]]; then
    if [[ -d "${deploy_path}" ]]; then
        runtime_root="${deploy_path}"
        lib_dir="${runtime_root}"
    else
        echo "Runtime root not found: ${runtime_root}" >&2
        exit 1
    fi
fi

mkdir -p "${lib_dir}"
arm64_runtime_crt_dir="${ARM64_RUNTIME_CRT_DIR:-crt}"
arm64_runtime_crt_path="${runtime_root}/${arm64_runtime_crt_dir}"

is_target_elf() {
    local file_path="$1"
    local desc
    desc="$(file -Lb "${file_path}" || true)"
    if [[ "${desc}" != *"ELF"* ]]; then
        return 1
    fi

    case "${target_arch}" in
        amd64)
            grep -Eq 'x86-64|x86_64' <<<"${desc}"
            ;;
        arm64)
            grep -Eq 'AArch64|ARM aarch64' <<<"${desc}"
            ;;
    esac
}

declare -A provided_names=()
declare -A source_map=()
declare -A ignored_sonames=()

add_ignored_soname() {
    local soname="$1"
    if [[ -n "${soname}" ]]; then
        ignored_sonames["${soname}"]=1
    fi
}

is_ignored_soname() {
    local soname="$1"
    [[ -n "${ignored_sonames[${soname}]:-}" ]]
}

add_provided_name() {
    local name="$1"
    if [[ -n "${name}" ]]; then
        provided_names["${name}"]=1
    fi
}

scan_provided_names() {
    local root="$1"
    local path

    while IFS= read -r -d '' path; do
        add_provided_name "$(basename "${path}")"
    done < <(find "${root}" -type f -print0)

    while IFS= read -r -d '' path; do
        add_provided_name "$(basename "${path}")"
    done < <(find "${root}" -type l -print0)
}

add_source_key() {
    local key="$1"
    local source_path="$2"
    if [[ -z "${source_map[${key}]:-}" ]]; then
        source_map["${key}"]="${source_path}"
    fi
}

add_source_aliases() {
    local source_path="$1"
    local base_name stem version_tail alias
    local -a version_parts=()

    base_name="$(basename "${source_path}")"
    add_source_key "${base_name}" "${source_path}"

    if [[ "${base_name}" != *.so.* ]]; then
        return 0
    fi

    stem="${base_name%%.so.*}.so"
    version_tail="${base_name#${stem}.}"
    IFS='.' read -r -a version_parts <<<"${version_tail}"

    alias="${stem}"
    for part in "${version_parts[@]}"; do
        alias="${alias}.${part}"
        add_source_key "${alias}" "${source_path}"
    done

    add_source_key "${stem}" "${source_path}"
}

scan_source_dir() {
    local root="$1"
    local path

    if [[ ! -d "${root}" ]]; then
        return 0
    fi

    while IFS= read -r -d '' path; do
        if ! is_target_elf "${path}"; then
            continue
        fi
        add_source_aliases "${path}"
    done < <(
        find "${root}" \
            \( -type d \( \
                -name Debug -o \
                -name debug -o \
                -name include -o \
                -name CMakeFiles -o \
                -name cmake -o \
                -name CMake -o \
                -name doc -o \
                -name docs -o \
                -name test -o \
                -name tests -o \
                -name example -o \
                -name examples -o \
                -name .git -o \
                -name .github \
            \) -prune \) -o \
            -type f \
            \( -name '*.so' -o -name '*.so.*' -o -perm -111 \) \
            -print0
    )

    while IFS= read -r -d '' path; do
        if [[ ! -e "${path}" ]]; then
            continue
        fi
        if ! is_target_elf "${path}"; then
            continue
        fi
        add_source_aliases "${path}"
    done < <(
        find "${root}" \
            \( -type d \( \
                -name Debug -o \
                -name debug -o \
                -name include -o \
                -name CMakeFiles -o \
                -name cmake -o \
                -name CMake -o \
                -name doc -o \
                -name docs -o \
                -name test -o \
                -name tests -o \
                -name example -o \
                -name examples -o \
                -name .git -o \
                -name .github \
            \) -prune \) -o \
            -type l \
            \( -name '*.so' -o -name '*.so.*' \) \
            -print0
    )
}

resolve_source() {
    local soname="$1"
    local stem version_tail candidate
    local -a parts=()
    local level

    if [[ -n "${source_map[${soname}]:-}" ]]; then
        printf '%s\n' "${source_map[${soname}]}"
        return 0
    fi

    if [[ "${soname}" != *.so.* ]]; then
        return 1
    fi

    stem="${soname%%.so.*}.so"
    version_tail="${soname#${stem}.}"
    IFS='.' read -r -a parts <<<"${version_tail}"

    for (( level=${#parts[@]}-1; level>=1; level-- )); do
        candidate="${stem}"
        for (( i=0; i<level; i++ )); do
            candidate="${candidate}.${parts[$i]}"
        done
        if [[ -n "${source_map[${candidate}]:-}" ]]; then
            printf '%s\n' "${source_map[${candidate}]}"
            return 0
        fi
    done

    if [[ -n "${source_map[${stem}]:-}" ]]; then
        printf '%s\n' "${source_map[${stem}]}"
        return 0
    fi

    return 1
}

copy_runtime_candidate() {
    local soname="$1"
    local source_path="$2"
    local resolved_source source_base resolved_base target_path

    resolved_source="$(readlink -f "${source_path}" || true)"
    if [[ -z "${resolved_source}" || ! -f "${resolved_source}" ]]; then
        if [[ -f "${source_path}" ]]; then
            resolved_source="${source_path}"
        else
            return 1
        fi
    fi

    source_base="$(basename "${source_path}")"
    resolved_base="$(basename "${resolved_source}")"
    target_path="${lib_dir}/${resolved_base}"

    if [[ "${resolved_source}" != "${target_path}" ]]; then
        cp -a "${resolved_source}" "${target_path}"
    fi
    add_provided_name "${resolved_base}"

    if [[ "${source_base}" != "${resolved_base}" ]]; then
        ln -sf "${resolved_base}" "${lib_dir}/${source_base}"
        add_provided_name "${source_base}"
    fi

    if [[ "${soname}" != "${resolved_base}" ]]; then
        ln -sf "${resolved_base}" "${lib_dir}/${soname}"
        add_provided_name "${soname}"
    fi

    return 0
}

collect_needed_sonames() {
    local root="$1"
    local path
    local desc
    local needed

    while IFS= read -r -d '' path; do
        desc="$(file -b "${path}" || true)"
        if [[ "${desc}" != *"ELF"* ]]; then
            continue
        fi
        if ! is_target_elf "${path}"; then
            continue
        fi
        while IFS= read -r needed; do
            if [[ -n "${needed}" ]]; then
                printf '%s\n' "${needed}"
            fi
        done < <("${readelf_bin}" -d "${path}" 2>/dev/null | sed -n 's/.*Shared library: \[\(.*\)\].*/\1/p')
    done < <(find "${root}" -type f -print0)
}

if [[ -n "${third_path}" && ! -d "${third_path}" ]]; then
    echo "Warning: third_path does not exist: ${third_path}" >&2
fi

source_dirs=()
source_dirs+=("${runtime_root}")
if [[ -n "${third_path}" ]]; then
    source_dirs+=("${third_path}")
    if [[ "${target_arch}" == "arm64" ]]; then
        source_dirs+=("${third_path}/sysroot/lib")
        source_dirs+=("${third_path}/sysroot/lib/aarch64-linux-gnu")
        source_dirs+=("${third_path}/sysroot/usr/lib")
        source_dirs+=("${third_path}/sysroot/usr/lib/aarch64-linux-gnu")
    fi
fi

if [[ "${target_arch}" == "amd64" ]]; then
    source_dirs+=("/lib")
    source_dirs+=("/lib/x86_64-linux-gnu")
    source_dirs+=("/usr/lib")
    source_dirs+=("/usr/lib/x86_64-linux-gnu")
    source_dirs+=("/usr/local/lib")
    source_dirs+=("/usr/bin")
    source_dirs+=("/usr/sbin")
fi

if [[ "${target_arch}" == "arm64" ]]; then
    source_dirs+=("/lib")
    source_dirs+=("/lib/aarch64-linux-gnu")
    source_dirs+=("/usr/lib")
    source_dirs+=("${third_path}/sysroot/usr/bin")
    source_dirs+=("${third_path}/sysroot/usr/sbin")
    source_dirs+=("/usr/lib/aarch64-linux-gnu")
    source_dirs+=("/usr/bin")
    source_dirs+=("/usr/sbin")
fi

if [[ -n "${RUNTIME_DEP_SOURCE_DIRS:-}" ]]; then
    IFS=':' read -r -a extra_dirs <<<"${RUNTIME_DEP_SOURCE_DIRS}"
    source_dirs+=("${extra_dirs[@]}")
fi

scan_provided_names "${runtime_root}"
for source_dir in "${source_dirs[@]}"; do
    scan_source_dir "${source_dir}"
done

if [[ "${#source_map[@]}" -eq 0 ]]; then
    echo "No runtime dependency candidates indexed." >&2
    exit 1
fi

stage_required_binaries() {
    local target_dir="$1"
    shift
    local bin_name source_path cmd_path
    local added=0

    mkdir -p "${target_dir}"

    for bin_name in "$@"; do
        if [[ -x "${target_dir}/${bin_name}" ]]; then
            continue
        fi
        source_path="$(resolve_source "${bin_name}" || true)"
        if [[ -z "${source_path}" ]] && command -v "${bin_name}" >/dev/null 2>&1; then
            cmd_path="$(command -v "${bin_name}")"
            if [[ -n "${cmd_path}" && -e "${cmd_path}" ]] && is_target_elf "${cmd_path}"; then
                source_path="${cmd_path}"
            fi
        fi
        if [[ -z "${source_path}" ]]; then
            continue
        fi
        cp -a "$(readlink -f "${source_path}" || printf '%s' "${source_path}")" "${target_dir}/${bin_name}"
        chmod +x "${target_dir}/${bin_name}" || true
        add_provided_name "${bin_name}"
        added=$((added + 1))
    done

    printf '%s\n' "${added}"
}

stage_required_runtime_files() {
    local target_dir="$1"
    shift
    local file_name source_path
    local added=0

    mkdir -p "${target_dir}"

    for file_name in "$@"; do
        if [[ -e "${target_dir}/${file_name}" ]]; then
            add_provided_name "${file_name}"
            continue
        fi
        source_path="$(resolve_source "${file_name}" || true)"
        if [[ -z "${source_path}" ]]; then
            continue
        fi
        cp -a "$(readlink -f "${source_path}" || printf '%s' "${source_path}")" "${target_dir}/${file_name}"
        add_provided_name "${file_name}"
        added=$((added + 1))
    done

    printf '%s\n' "${added}"
}

stage_required_runtime_libs() {
    local lib_name source_path
    local added=0

    for lib_name in "$@"; do
        if [[ -z "${lib_name}" || -n "${provided_names[${lib_name}]:-}" ]] || is_ignored_soname "${lib_name}"; then
            continue
        fi
        source_path="$(resolve_source "${lib_name}" || true)"
        if [[ -z "${source_path}" ]]; then
            continue
        fi
        if copy_runtime_candidate "${lib_name}" "${source_path}"; then
            added=$((added + 1))
        fi
    done

    printf '%s\n' "${added}"
}

copied_count=0
max_iter="${RUNTIME_DEP_MAX_ITER:-12}"
required_exec_raw="${RUNTIME_DEP_REQUIRED_EXECUTABLES:-}"
required_soname_raw="${RUNTIME_DEP_REQUIRED_SONAMES:-}"
ignored_soname_raw="${RUNTIME_DEP_IGNORED_SONAMES:-}"

if [[ -n "${ignored_soname_raw}" ]]; then
    IFS=':' read -r -a ignored_soname_list <<<"${ignored_soname_raw}"
    for soname in "${ignored_soname_list[@]}"; do
        add_ignored_soname "${soname}"
    done
fi

staged_exec_count=0
if [[ -d "${runtime_root}/redis-7.2.4/bin" ]]; then
    staged_exec_count="$(stage_required_binaries "${runtime_root}/redis-7.2.4/bin" \
        redis-server redis-cli redis-benchmark redis-check-aof redis-check-rdb)"
fi

staged_core_count=0
if [[ "${target_arch}" == "arm64" ]]; then
    staged_core_count="$(stage_required_runtime_files "${arm64_runtime_crt_path}" \
        ld-linux-aarch64.so.1 libc.so.6 libm.so.6 libpthread.so.0 librt.so.1 libdl.so.2)"
fi

staged_required_lib_count=0
if [[ -n "${required_soname_raw}" ]]; then
    IFS=':' read -r -a required_sonames <<<"${required_soname_raw}"
    staged_required_lib_count="$(stage_required_runtime_libs "${required_sonames[@]}")"
    copied_count=$((copied_count + staged_required_lib_count))
fi

for ((iter=1; iter<=max_iter; iter++)); do
    copied_this_iter=0
    mapfile -t needed_list < <(collect_needed_sonames "${runtime_root}" | sort -u)

    for soname in "${needed_list[@]}"; do
        if is_ignored_soname "${soname}"; then
            continue
        fi
        if [[ -n "${provided_names[${soname}]:-}" ]]; then
            continue
        fi

        source_path="$(resolve_source "${soname}" || true)"
        if [[ -z "${source_path}" ]]; then
            continue
        fi

        if copy_runtime_candidate "${soname}" "${source_path}"; then
            copied_this_iter=$((copied_this_iter + 1))
            copied_count=$((copied_count + 1))
        fi
    done

    if [[ "${copied_this_iter}" -eq 0 ]]; then
        break
    fi
done

mapfile -t final_needed < <(collect_needed_sonames "${runtime_root}" | sort -u)
missing_count=0
missing_report="${RUNTIME_DEP_MISSING_REPORT:-}"
if [[ -n "${missing_report}" ]]; then
    : > "${missing_report}"
fi

for soname in "${final_needed[@]}"; do
    if is_ignored_soname "${soname}"; then
        continue
    fi
    if [[ -n "${provided_names[${soname}]:-}" ]]; then
        continue
    fi
    missing_count=$((missing_count + 1))
    if [[ -n "${missing_report}" ]]; then
        printf '%s\n' "${soname}" >> "${missing_report}"
    fi
done

required_missing=0

if [[ -n "${required_exec_raw}" ]]; then
    IFS=':' read -r -a required_execs <<<"${required_exec_raw}"
    for rel_path in "${required_execs[@]}"; do
        if [[ -z "${rel_path}" ]]; then
            continue
        fi
        if [[ ! -x "${runtime_root}/${rel_path}" ]]; then
            echo "Required executable missing after staging: ${rel_path}" >&2
            required_missing=$((required_missing + 1))
        fi
    done
fi

if [[ -n "${required_soname_raw}" ]]; then
    IFS=':' read -r -a required_sonames <<<"${required_soname_raw}"
    for soname in "${required_sonames[@]}"; do
        if [[ -z "${soname}" ]]; then
            continue
        fi
        if [[ -z "${provided_names[${soname}]:-}" ]]; then
            echo "Required runtime library missing after staging: ${soname}" >&2
            required_missing=$((required_missing + 1))
        fi
    done
fi

echo "Runtime dependency staging complete for ${target_arch}:"
echo "  copied_count=${copied_count}"
echo "  staged_executables=${staged_exec_count}"
echo "  staged_core_runtime_files=${staged_core_count}"
echo "  unresolved_needed=${missing_count}"
if [[ -n "${missing_report}" ]]; then
    echo "  missing_report=${missing_report}"
fi

if [[ "${required_missing}" -gt 0 ]]; then
    echo "Runtime dependency staging failed: required artifacts missing (${required_missing})." >&2
    exit 2
fi
