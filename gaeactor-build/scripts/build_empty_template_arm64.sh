#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

AMD64_EMPTY_TARBALL="${AMD64_EMPTY_TARBALL:-${REPO_ROOT}/assets/gaeactor_linux_amd64_empty.tar.gz}"
ARM_DEPLOY_DIR="${ARM_DEPLOY_DIR:-${REPO_ROOT}/deploy_bin/release/lnx}"
ARM_THIRD_DIR="${ARM_THIRD_DIR:-${REPO_ROOT}/3rd/lnx}"
ARM_UBUNTU_TAR="${ARM_UBUNTU_TAR:-}"
OUT_FILE="${OUT_FILE:-${REPO_ROOT}/assets/gaeactor_linux_arm64_empty.tar.gz}"
SKIP_ELF_AUDIT="${SKIP_ELF_AUDIT:-0}"

if [[ -z "${ARM_UBUNTU_TAR}" ]]; then
    echo "ARM_UBUNTU_TAR is required (path to arm64 ubuntu.tar)." >&2
    exit 1
fi

if [[ ! -f "${AMD64_EMPTY_TARBALL}" ]]; then
    echo "amd64 empty template tarball not found: ${AMD64_EMPTY_TARBALL}" >&2
    exit 1
fi

if [[ ! -d "${ARM_DEPLOY_DIR}" ]]; then
    echo "ARM deploy directory not found: ${ARM_DEPLOY_DIR}" >&2
    exit 1
fi

if [[ ! -f "${ARM_UBUNTU_TAR}" ]]; then
    echo "ARM ubuntu tarball not found: ${ARM_UBUNTU_TAR}" >&2
    exit 1
fi

work_dir="$(mktemp -d)"
cleanup() {
    rm -rf "${work_dir}"
}
trap cleanup EXIT

extract_dir="${work_dir}/extract"
mkdir -p "${extract_dir}"
tar -zxf "${AMD64_EMPTY_TARBALL}" -C "${extract_dir}"

template_root=""
template_name=""
root_layout=0

if [[ -d "${extract_dir}/gaeactor_linux" ]]; then
    template_root="${extract_dir}"
    template_name="."
    root_layout=1
else
    mapfile -t top_dirs < <(find "${extract_dir}" -mindepth 1 -maxdepth 1 -type d | sort)
    if [[ "${#top_dirs[@]}" -ne 1 ]]; then
        echo "Expected either root-layout template or one top-level template directory; found ${#top_dirs[@]}." >&2
        printf '%s\n' "${top_dirs[@]}" >&2
        exit 1
    fi
    template_root="${top_dirs[0]}"
    template_name="$(basename "${template_root}")"
    if [[ "${template_name}" == "gaeactor_linux_amd64" ]]; then
        mv "${template_root}" "${extract_dir}/gaeactor_linux_arm64"
        template_root="${extract_dir}/gaeactor_linux_arm64"
        template_name="gaeactor_linux_arm64"
    fi
fi

payload_dir="${template_root}/gaeactor_linux"
if [[ ! -d "${payload_dir}" ]]; then
    echo "Template payload directory not found: ${payload_dir}" >&2
    exit 1
fi

declare -A replacement_map=()

add_replacement_key() {
    local key="$1"
    local replacement_path="$2"
    if [[ -z "${replacement_map[${key}]:-}" ]]; then
        replacement_map["${key}"]="${replacement_path}"
    fi
}

add_replacement_aliases() {
    local replacement_path="$1"
    local base_name stem version_tail alias
    local -a version_parts=()

    base_name="$(basename "${replacement_path}")"
    add_replacement_key "${base_name}" "${replacement_path}"

    if [[ "${base_name}" != *.so.* ]]; then
        return 0
    fi

    stem="${base_name%%.so.*}.so"
    version_tail="${base_name#${stem}.}"
    IFS='.' read -r -a version_parts <<<"${version_tail}"

    alias="${stem}"
    for part in "${version_parts[@]}"; do
        alias="${alias}.${part}"
        add_replacement_key "${alias}" "${replacement_path}"
    done

    add_replacement_key "${stem}" "${replacement_path}"
}

is_arm64_elf() {
    local file_path="$1"
    local desc
    desc="$(file -b "${file_path}" || true)"
    if [[ "${desc}" != *"ELF"* ]]; then
        return 1
    fi
    grep -Eq 'AArch64|ARM aarch64' <<<"${desc}"
}

index_replacements() {
    local source_root="$1"
    if [[ ! -d "${source_root}" ]]; then
        return 0
    fi

    while IFS= read -r -d '' src_file; do
        if ! is_arm64_elf "${src_file}"; then
            continue
        fi
        add_replacement_aliases "${src_file}"
    done < <(
        find "${source_root}" \
            \( -type f -o -type l \) \
            \( -name '*.so' -o -name '*.so.*' -o -perm -111 \) \
            -print0
    )
}

resolve_replacement() {
    local base_name="$1"
    local stem version_tail candidate
    local -a version_parts=()
    local level

    if [[ -n "${replacement_map[${base_name}]:-}" ]]; then
        printf '%s\n' "${replacement_map[${base_name}]}"
        return 0
    fi

    if [[ "${base_name}" != *.so.* ]]; then
        return 1
    fi

    stem="${base_name%%.so.*}.so"
    version_tail="${base_name#${stem}.}"
    IFS='.' read -r -a version_parts <<<"${version_tail}"

    for (( level=${#version_parts[@]}-1; level>=1; level-- )); do
        candidate="${stem}"
        for (( i=0; i<level; i++ )); do
            candidate="${candidate}.${version_parts[$i]}"
        done
        if [[ -n "${replacement_map[${candidate}]:-}" ]]; then
            printf '%s\n' "${replacement_map[${candidate}]}"
            return 0
        fi
    done

    if [[ -n "${replacement_map[${stem}]:-}" ]]; then
        printf '%s\n' "${replacement_map[${stem}]}"
        return 0
    fi

    return 1
}

# Priority: deploy outputs first, then 3rd-party tree.
index_replacements "${ARM_DEPLOY_DIR}/bin"
index_replacements "${ARM_DEPLOY_DIR}/lib"
index_replacements "${ARM_THIRD_DIR}"

if [[ "${#replacement_map[@]}" -eq 0 ]]; then
    echo "No arm64 ELF replacements found from ${ARM_DEPLOY_DIR} or ${ARM_THIRD_DIR}." >&2
    exit 1
fi

overlay_tree_filtered() {
    local source_root="$1"
    local dest_root="$2"
    local src_file rel_path dest_file

    if [[ ! -d "${source_root}" ]]; then
        return 0
    fi

    while IFS= read -r -d '' src_file; do
        rel_path="${src_file#${source_root}/}"
        dest_file="${dest_root}/${rel_path}"

        if is_arm64_elf "${src_file}"; then
            mkdir -p "$(dirname "${dest_file}")"
            cp -a "${src_file}" "${dest_file}"
            continue
        fi

        desc="$(file -b "${src_file}" || true)"
        if [[ "${desc}" == *"ELF"* ]]; then
            continue
        fi

        mkdir -p "$(dirname "${dest_file}")"
        cp -a "${src_file}" "${dest_file}"
    done < <(find "${source_root}" -type f -print0)

    while IFS= read -r -d '' src_link; do
        rel_path="${src_link#${source_root}/}"
        dest_file="${dest_root}/${rel_path}"
        mkdir -p "$(dirname "${dest_file}")"
        cp -a "${src_link}" "${dest_file}" || true
    done < <(find "${source_root}" -type l -print0)
}

replaced_count=0
exact_replaced_count=0
fallback_replaced_count=0
removed_count=0
missing_count=0

while IFS= read -r -d '' payload_file; do
    desc="$(file -b "${payload_file}" || true)"
    if [[ "${desc}" != *"ELF"* ]]; then
        continue
    fi

    base_name="$(basename "${payload_file}")"
    replacement="${replacement_map[${base_name}]:-}"
    used_fallback=0
    if [[ -z "${replacement}" ]]; then
        replacement="$(resolve_replacement "${base_name}" || true)"
        if [[ -n "${replacement}" ]]; then
            used_fallback=1
        fi
    fi
    if [[ -n "${replacement}" ]]; then
        cp -f "${replacement}" "${payload_file}"
        replaced_count=$((replaced_count + 1))
        if [[ "${used_fallback}" == "1" ]]; then
            fallback_replaced_count=$((fallback_replaced_count + 1))
        else
            exact_replaced_count=$((exact_replaced_count + 1))
        fi
    else
        rm -f "${payload_file}"
        removed_count=$((removed_count + 1))
        missing_count=$((missing_count + 1))
    fi
done < <(find "${payload_dir}" -type f -print0)

# Remove dangling links left by deleted amd64 ELF targets.
while IFS= read -r -d '' dangling_link; do
    rm -f "${dangling_link}"
done < <(find "${payload_dir}" -xtype l -print0)

# Overlay fresh build outputs, but skip non-arm64 ELF files.
overlay_tree_filtered "${ARM_DEPLOY_DIR}/bin" "${payload_dir}"
overlay_tree_filtered "${ARM_DEPLOY_DIR}/lib" "${payload_dir}"

# Ensure AFSIM runtime libs are present from arm64 sources if available.
for afsim_dir in \
    "${ARM_THIRD_DIR}/afsim-2.9.0/sdk/lib/Release" \
    "${ARM_THIRD_DIR}/afsim-2.9.0/Release"; do
    if [[ -d "${afsim_dir}" ]]; then
        while IFS= read -r -d '' afsim_lib; do
            if ! is_arm64_elf "${afsim_lib}"; then
                continue
            fi
            cp -a "${afsim_lib}" "${payload_dir}/"
        done < <(find "${afsim_dir}" -type f -name 'libafs*.so*' -print0)

        while IFS= read -r -d '' afsim_link; do
            target_name="$(basename "$(readlink "${afsim_link}" || true)")"
            if [[ -n "${target_name}" && -e "${payload_dir}/${target_name}" ]]; then
                cp -a "${afsim_link}" "${payload_dir}/"
            fi
        done < <(find "${afsim_dir}" -type l -name 'libafs*.so*' -print0)
    fi
done

# Cleanup dangling links again after overlays.
while IFS= read -r -d '' dangling_link; do
    rm -f "${dangling_link}"
done < <(find "${payload_dir}" -xtype l -print0)

cp -f "${ARM_UBUNTU_TAR}" "${template_root}/ubuntu.tar"

for docker_file in "${template_root}"/Dockerfile* "${template_root}"/docker_build_*.h; do
    if [[ -f "${docker_file}" ]]; then
        sed -i 's/gaeactor_linux_amd64/gaeactor_linux_arm64/g' "${docker_file}"
    fi
done

if [[ "${SKIP_ELF_AUDIT}" != "1" ]]; then
    "${SCRIPT_DIR}/audit_elf_arch.sh" "${payload_dir}" arm64
fi

mkdir -p "$(dirname "${OUT_FILE}")"
if [[ "${root_layout}" == "1" ]]; then
    tar -zcf "${OUT_FILE}" -C "${extract_dir}" .
else
    tar -zcf "${OUT_FILE}" -C "${extract_dir}" "${template_name}"
fi

echo "Created ${OUT_FILE}"
echo "ELF replacements applied: ${replaced_count}"
echo "ELF replacements (exact basename): ${exact_replaced_count}"
echo "ELF replacements (version fallback): ${fallback_replaced_count}"
echo "ELF files removed without replacement: ${removed_count}"
if (( missing_count > 0 )); then
    echo "WARN: ${missing_count} ELF files were removed because no arm64 replacement was found." >&2
fi
