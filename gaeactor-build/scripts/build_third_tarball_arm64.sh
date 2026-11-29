#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

SOURCE_DIR="${SOURCE_DIR:-${REPO_ROOT}/3rd/lnx_arm64}"
OUT_FILE="${OUT_FILE:-${REPO_ROOT}/assets/3rd_linux_arm64_$(date +%Y%m%d).tar.gz}"
SKIP_AUDIT="${SKIP_AUDIT:-0}"

if [[ ! -d "${SOURCE_DIR}" ]]; then
    echo "Source directory not found: ${SOURCE_DIR}" >&2
    exit 1
fi

SOURCE_DIR="$(cd "${SOURCE_DIR}" && pwd -P)"

if [[ "${SOURCE_DIR}" != "${REPO_ROOT}/3rd/lnx" && "${SOURCE_DIR}" != "${REPO_ROOT}/3rd/lnx_arm64" ]]; then
    echo "SOURCE_DIR must be ${REPO_ROOT}/3rd/lnx or ${REPO_ROOT}/3rd/lnx_arm64 for canonical 3rd tarball layout." >&2
    exit 1
fi

work_dir="$(mktemp -d)"
cleanup() {
    rm -rf "${work_dir}"
}
trap cleanup EXIT

regular_keep="${work_dir}/regular_keep.list"
symlink_keep="${work_dir}/symlink_keep.list"
keep_all="${work_dir}/keep_all.list"
all_regular="${work_dir}/all_regular.list"
removed_regular="${work_dir}/removed_regular.list"

touch "${regular_keep}" "${symlink_keep}" "${all_regular}" "${removed_regular}"

tar_root="${REPO_ROOT}"
if [[ "${SOURCE_DIR}" == "${REPO_ROOT}/3rd/lnx_arm64" ]]; then
    staging_root="${work_dir}/staging"
    mkdir -p "${staging_root}/3rd"
    ln -s "${SOURCE_DIR}" "${staging_root}/3rd/lnx"
    tar_root="${staging_root}"
fi

declare -A removed_file_map=()
removed_elf_count=0
removed_archive_count=0
kept_regular_count=0
kept_symlink_count=0
dropped_dangling_symlink_count=0
dropped_to_removed_target_count=0

is_arm64_elf() {
    local file_path="$1"
    local desc
    desc="$(file -b "${file_path}" || true)"
    if [[ "${desc}" != *"ELF"* ]]; then
        return 1
    fi
    grep -Eq 'AArch64|ARM aarch64' <<<"${desc}"
}

is_arm64_archive() {
    local archive_path="$1"
    local member
    local tmp_obj

    tmp_obj="$(mktemp "${work_dir}/archive_obj.XXXXXX")"
    while IFS= read -r member; do
        if [[ -z "${member}" ]]; then
            continue
        fi
        if ! ar p "${archive_path}" "${member}" > "${tmp_obj}" 2>/dev/null; then
            rm -f "${tmp_obj}"
            return 1
        fi
        if ! is_arm64_elf "${tmp_obj}"; then
            rm -f "${tmp_obj}"
            return 1
        fi
    done < <(ar t "${archive_path}" 2>/dev/null || true)

    rm -f "${tmp_obj}"
    return 0
}

while IFS= read -r -d '' src_file; do
    rel_path="3rd/lnx/${src_file#${SOURCE_DIR}/}"
    if [[ "${src_file}" == *.a ]]; then
        if is_arm64_archive "${src_file}"; then
            continue
        fi
        removed_file_map["${src_file}"]=1
        printf '%s\n' "${rel_path}" >> "${removed_regular}"
        removed_archive_count=$((removed_archive_count + 1))
        continue
    fi

    if is_arm64_elf "${src_file}"; then
        continue
    fi

    desc="$(file -b "${src_file}" || true)"
    if [[ "${desc}" == *"ELF"* ]]; then
        removed_file_map["${src_file}"]=1
        printf '%s\n' "${rel_path}" >> "${removed_regular}"
        removed_elf_count=$((removed_elf_count + 1))
    fi
done < <(
    find "${SOURCE_DIR}" -type f \
        \( -name '*.so' -o -name '*.so.*' -o -name '*.o' -o -name '*.a' -o -perm -111 \) \
        -print0
)

find "${SOURCE_DIR}" -type f -printf '%P\n' | sed 's|^|3rd/lnx/|' > "${all_regular}"
if [[ -s "${removed_regular}" ]]; then
    grep -vxFf "${removed_regular}" "${all_regular}" > "${regular_keep}" || true
else
    cp -a "${all_regular}" "${regular_keep}"
fi
kept_regular_count="$(wc -l < "${regular_keep}")"

while IFS= read -r -d '' src_link; do
    rel_path="3rd/lnx/${src_link#${SOURCE_DIR}/}"
    resolved_target="$(readlink -f "${src_link}" || true)"
    if [[ -z "${resolved_target}" || ! -e "${resolved_target}" ]]; then
        dropped_dangling_symlink_count=$((dropped_dangling_symlink_count + 1))
        continue
    fi

    if [[ "${resolved_target}" == "${SOURCE_DIR}/"* && -n "${removed_file_map[${resolved_target}]:-}" ]]; then
        dropped_to_removed_target_count=$((dropped_to_removed_target_count + 1))
        continue
    fi

    printf '%s\n' "${rel_path}" >> "${symlink_keep}"
    kept_symlink_count=$((kept_symlink_count + 1))
done < <(find "${SOURCE_DIR}" -type l -print0)

cat "${regular_keep}" "${symlink_keep}" | sort -u > "${keep_all}"

mkdir -p "$(dirname "${OUT_FILE}")"
tar -zcf "${OUT_FILE}" -C "${tar_root}" --files-from "${keep_all}"

if [[ "${SKIP_AUDIT}" != "1" ]]; then
    extract_dir="${work_dir}/extract"
    mkdir -p "${extract_dir}"
    tar -zxf "${OUT_FILE}" -C "${extract_dir}"
    "${SCRIPT_DIR}/audit_elf_arch.sh" "${extract_dir}/3rd/lnx" arm64
fi

echo "Created ${OUT_FILE}"
echo "Regular files kept: ${kept_regular_count}"
echo "Symlinks kept: ${kept_symlink_count}"
echo "Non-arm64 ELF files removed: ${removed_elf_count}"
echo "Non-arm64 static archives removed: ${removed_archive_count}"
echo "Dangling symlinks dropped: ${dropped_dangling_symlink_count}"
echo "Symlinks to removed ELF dropped: ${dropped_to_removed_target_count}"
