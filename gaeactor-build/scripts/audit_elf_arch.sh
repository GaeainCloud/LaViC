#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 <target_dir> <amd64|arm64>" >&2
    exit 1
fi

target_dir="$1"
target_arch_raw="$2"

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
    echo "Unsupported target arch: ${target_arch_raw}. Use one of: amd64, arm64." >&2
    exit 1
fi

if [[ ! -d "${target_dir}" ]]; then
    echo "Target directory not found: ${target_dir}" >&2
    exit 1
fi

expected_pattern=""
if [[ "${target_arch}" == "amd64" ]]; then
    expected_pattern="x86-64|Advanced Micro Devices X86-64"
else
    expected_pattern="AArch64|ARM aarch64"
fi

has_file_tool=0
if command -v file >/dev/null 2>&1; then
    has_file_tool=1
fi

has_readelf_tool=0
if command -v readelf >/dev/null 2>&1; then
    has_readelf_tool=1
fi

if [[ "${has_file_tool}" != "1" && "${has_readelf_tool}" != "1" ]]; then
    echo "Neither 'file' nor 'readelf' is available for ELF architecture audit." >&2
    exit 1
fi

if [[ "${has_file_tool}" != "1" ]]; then
    echo "[WARN] 'file' command not found; falling back to readelf for ELF architecture audit."
fi

describe_elf() {
    local file_path="$1"
    local description
    local header
    local machine_line

    if [[ "${has_file_tool}" == "1" ]]; then
        description="$(file -b "${file_path}" || true)"
        if [[ "${description}" != *"ELF"* ]]; then
            return 1
        fi
        printf '%s\n' "${description}"
        return 0
    fi

    header="$(readelf -h "${file_path}" 2>/dev/null || true)"
    if [[ -z "${header}" ]]; then
        return 1
    fi

    machine_line="$(awk -F: '/^[[:space:]]*Machine:/ {gsub(/^[[:space:]]+/, "", $2); print $2; exit}' <<<"${header}")"
    if [[ -z "${machine_line}" ]]; then
        return 1
    fi

    printf 'ELF %s\n' "${machine_line}"
}

elf_count=0
bad_count=0
declare -a bad_files

if [[ "${has_file_tool}" == "1" ]]; then
    file_list="$(mktemp)"
    trap 'rm -f "${file_list}"' EXIT

    # Batch `file` over a manifest instead of spawning it once per path.
    # The third-party bundles contain a very large number of files, and the
    # per-file process model makes the audit effectively unusable for local
    # package builds.
    find "${target_dir}" -type f -print > "${file_list}"

    while IFS=$'\t' read -r file_path description; do
        if [[ -z "${file_path}" || -z "${description}" ]]; then
            continue
        fi
        if [[ "${description}" != *"ELF"* ]]; then
            continue
        fi

        elf_count=$((elf_count + 1))
        if ! grep -Eiq "${expected_pattern}" <<<"${description}"; then
            bad_count=$((bad_count + 1))
            bad_files+=("${file_path} :: ${description}")
        fi
    done < <(file -F $'\t' -f "${file_list}")
else
    while IFS= read -r -d '' file_path; do
        description="$(describe_elf "${file_path}" || true)"
        if [[ -z "${description}" ]]; then
            continue
        fi

        elf_count=$((elf_count + 1))
        if ! grep -Eiq "${expected_pattern}" <<<"${description}"; then
            bad_count=$((bad_count + 1))
            bad_files+=("${file_path} :: ${description}")
        fi
    done < <(find "${target_dir}" -type f -print0)
fi

if (( bad_count > 0 )); then
    echo "ELF architecture audit failed for ${target_dir} (expected ${target_arch})." >&2
    echo "Mismatched ELF files: ${bad_count}/${elf_count}" >&2
    printf '%s\n' "${bad_files[@]}" >&2
    exit 1
fi

echo "ELF architecture audit passed for ${target_dir}: ${elf_count} ELF file(s), all ${target_arch}."
