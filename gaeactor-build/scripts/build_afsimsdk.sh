#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

AFSIMSDK_SRC_DIR="${AFSIMSDK_SRC_DIR:-${REPO_ROOT}/3rd_src/afsimsdk}"
OUT_SDK_DIR="${OUT_SDK_DIR:-${REPO_ROOT}/3rd/lnx/afsim-2.9.0/sdk}"
BUILD_TYPE_RAW="${BUILD_TYPE:-Release}"
TARGET_ARCH_RAW="${TARGET_ARCH:-$(uname -m)}"
QMAKE_BIN="${QMAKE_BIN:-qmake}"
QMAKE_EXTRA_ARGS="${QMAKE_EXTRA_ARGS:-}"
PATCH_DYNAMIC_INSTALL="${AFSIMSDK_PATCH_DYNAMIC_INSTALL:-1}"
PATCH_ARM64_COMPAT="${AFSIMSDK_PATCH_ARM64_COMPAT:-1}"
PATCH_SUBDIR_DEPS="${AFSIMSDK_PATCH_SUBDIR_DEPS:-1}"
ARM64_QT_INCLUDE_FALLBACK="${AFSIMSDK_ARM64_QT_INCLUDE_FALLBACK:-1}"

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

normalize_build_type() {
    case "$1" in
        Release|release)
            printf '%s\n' "Release"
            ;;
        Debug|debug)
            printf '%s\n' "Debug"
            ;;
        *)
            return 1
            ;;
    esac
}

TARGET_ARCH="$(normalize_arch "${TARGET_ARCH_RAW}" || true)"
if [[ -z "${TARGET_ARCH}" ]]; then
    echo "Unsupported TARGET_ARCH=${TARGET_ARCH_RAW}. Use one of: amd64, arm64." >&2
    exit 1
fi

BUILD_TYPE="$(normalize_build_type "${BUILD_TYPE_RAW}" || true)"
if [[ -z "${BUILD_TYPE}" ]]; then
    echo "Unsupported BUILD_TYPE=${BUILD_TYPE_RAW}. Use one of: Release, Debug." >&2
    exit 1
fi

if [[ ! -d "${AFSIMSDK_SRC_DIR}" ]]; then
    echo "AFSIMSDK source directory not found: ${AFSIMSDK_SRC_DIR}" >&2
    exit 1
fi

AFSIMSDK_SRC_DIR="$(cd "${AFSIMSDK_SRC_DIR}" && pwd -P)"

if [[ "${OUT_SDK_DIR}" != /* ]]; then
    OUT_SDK_DIR="${REPO_ROOT}/${OUT_SDK_DIR}"
fi

if [[ ! -f "${AFSIMSDK_SRC_DIR}/AFSimSDK.pro" ]]; then
    echo "Missing AFSimSDK.pro in ${AFSIMSDK_SRC_DIR}" >&2
    exit 1
fi

DYNAMIC_INSTALL_PRI="${AFSIMSDK_DYNAMIC_INSTALL_PRI:-${AFSIMSDK_SRC_DIR}/projects/dynamic-lib-install.pri}"
AFSIMSDK_TOP_PRO="${AFSIMSDK_TOP_PRO:-${AFSIMSDK_SRC_DIR}/AFSimSDK.pro}"
GENIO_DEFS_HPP="${AFSIMSDK_GENIO_DEFS_HPP:-${AFSIMSDK_SRC_DIR}/afsGenIO/src/GenIODefs.hpp}"

if ! command -v "${QMAKE_BIN}" >/dev/null 2>&1; then
    echo "qmake not found (${QMAKE_BIN}). Build inside gaeactor-build base image or set QMAKE_BIN." >&2
    exit 1
fi

if ! command -v make >/dev/null 2>&1; then
    echo "make is required but not found in PATH." >&2
    exit 1
fi

HOST_ARCH_RAW="$(uname -m)"
HOST_ARCH="$(normalize_arch "${HOST_ARCH_RAW}" || true)"

qmake_spec=""
if [[ "${TARGET_ARCH}" == "arm64" && "${HOST_ARCH}" != "arm64" ]]; then
    qmake_spec="${QMAKE_SPEC_ARM64:-${QMAKE_SPEC:-}}"
    if [[ -z "${qmake_spec}" ]]; then
        echo "Cross-building AFSimSDK to arm64 requires QMAKE_SPEC_ARM64 (or QMAKE_SPEC)." >&2
        exit 1
    fi
fi

if [[ -n "${qmake_spec}" ]]; then
    echo "Using qmake spec: ${qmake_spec}"
fi

BUILD_DIR="${BUILD_DIR:-$(mktemp -d)}"
cleanup_build_dir=0
if [[ -z "${BUILD_DIR:-}" || "${BUILD_DIR}" == /tmp/* ]]; then
    cleanup_build_dir=1
fi

dynamic_install_backup=""
dynamic_install_patched=0
afsimsdk_pro_backup=""
afsimsdk_pro_patched=0
genio_defs_backup=""
genio_defs_patched=0

patch_dynamic_install_pri() {
    if [[ "${PATCH_DYNAMIC_INSTALL}" != "1" ]]; then
        return 0
    fi
    if [[ ! -f "${DYNAMIC_INSTALL_PRI}" ]]; then
        return 0
    fi

    dynamic_install_backup="${BUILD_DIR}/dynamic-lib-install.pri.bak"
    cp -a "${DYNAMIC_INSTALL_PRI}" "${dynamic_install_backup}"

    awk '
BEGIN {
    patched = 0
}
{
    line = $0
    if (index(line, "QMAKE_POST_LINK += $$quote(cp $${FILE} $${DESTDIR_") > 0 &&
        index(line, "|| cp $$OUT_PWD/lib$$1.so*") == 0) {
        dest_dir = ""
        if (match(line, /\$\$\{DESTDIR_[^}]+\}/)) {
            dest_dir = substr(line, RSTART, RLENGTH)
        }
        if (length(dest_dir) > 0) {
            replacement = " >/dev/null 2>\\&1 || cp $$OUT_PWD/lib$$1.so* " dest_dir " >/dev/null 2>\\&1 || true$$escape_expand(\\n\\t))"
            sub(/\$\$escape_expand\(\\n\\t\)\)/, replacement, line)
        }
        if (line != $0) {
            patched++
        }
    }
    print line
}
END {
    if (patched == 0) {
        exit 42
    }
}
' "${dynamic_install_backup}" > "${DYNAMIC_INSTALL_PRI}" || {
        cp -a "${dynamic_install_backup}" "${DYNAMIC_INSTALL_PRI}"
        echo "Failed to patch ${DYNAMIC_INSTALL_PRI} compatibility copy hooks." >&2
        return 1
    }

    dynamic_install_patched=1
    echo "Applied temporary compatibility patch to ${DYNAMIC_INSTALL_PRI}"
}

restore_dynamic_install_pri() {
    if [[ "${dynamic_install_patched}" == "1" && -f "${dynamic_install_backup}" ]]; then
        cp -a "${dynamic_install_backup}" "${DYNAMIC_INSTALL_PRI}"
    fi
}

patch_afsimsdk_subdir_deps() {
    if [[ "${PATCH_SUBDIR_DEPS}" != "1" || "${TARGET_ARCH}" != "arm64" ]]; then
        return 0
    fi
    if [[ ! -f "${AFSIMSDK_TOP_PRO}" ]]; then
        return 0
    fi

    local changed=0
    afsimsdk_pro_backup="${BUILD_DIR}/AFSimSDK.pro.bak"
    cp -a "${AFSIMSDK_TOP_PRO}" "${afsimsdk_pro_backup}"

    if ! grep -q '^afsBrawler\.depends[[:space:]]*=' "${AFSIMSDK_TOP_PRO}"; then
        printf '\nafsBrawler.depends = afsUtil\n' >> "${AFSIMSDK_TOP_PRO}"
        changed=1
    fi

    if ! grep -q '^afsWsfMil\.depends[[:space:]]*=' "${AFSIMSDK_TOP_PRO}"; then
        printf '%s\n' \
            'afsWsfMil.depends = afsUtil afsGenIO afsUtilScript afsDIS afsGeodata afsPacketIO afsTrackingFiliters afsWsfUtil afsWsfCore' \
            >> "${AFSIMSDK_TOP_PRO}"
        changed=1
    fi

    if [[ "${changed}" == "1" ]]; then
        afsimsdk_pro_patched=1
        echo "Applied temporary dependency patch to ${AFSIMSDK_TOP_PRO}"
    fi
}

restore_afsimsdk_subdir_deps() {
    if [[ "${afsimsdk_pro_patched}" == "1" && -f "${afsimsdk_pro_backup}" ]]; then
        cp -a "${afsimsdk_pro_backup}" "${AFSIMSDK_TOP_PRO}"
    fi
}

patch_genio_defs_for_arm64() {
    if [[ "${PATCH_ARM64_COMPAT}" != "1" || "${TARGET_ARCH}" != "arm64" ]]; then
        return 0
    fi
    if [[ ! -f "${GENIO_DEFS_HPP}" ]]; then
        return 0
    fi
    if grep -q 'defined(__aarch64__)' "${GENIO_DEFS_HPP}"; then
        return 0
    fi

    genio_defs_backup="${BUILD_DIR}/GenIODefs.hpp.bak"
    cp -a "${GENIO_DEFS_HPP}" "${genio_defs_backup}"

    awk '
BEGIN {
    inserted = 0
}
{
    if (!inserted && $0 ~ /^#elif defined\(__GNUC__\) && defined\(__arm__\)/) {
        print "#elif defined(__GNUC__) && defined(__aarch64__)"
        print "// This is for 64-bit ARM processor with GCC"
        print "#if !defined(GENIO_LIT_ENDIAN)"
        print "#define GENIO_LIT_ENDIAN"
        print "#endif"
        print ""
        print "#if !defined(GENIO_LONG64)"
        print "#define GENIO_LONG64"
        print "#endif"
        print ""
        print "#if !defined(GENIO_UINT64)"
        print "#define GENIO_UINT64 unsigned long long int"
        print "#endif"
        print ""
        print "#if !defined(GENIO_INT64)"
        print "#define GENIO_INT64 long long int"
        print "#endif"
        print ""
        inserted = 1
    }
    print
}
END {
    if (!inserted) {
        exit 42
    }
}
' "${genio_defs_backup}" > "${GENIO_DEFS_HPP}" || {
        cp -a "${genio_defs_backup}" "${GENIO_DEFS_HPP}"
        echo "Failed to patch ${GENIO_DEFS_HPP} for arm64." >&2
        return 1
    }

    genio_defs_patched=1
    echo "Applied temporary arm64 compatibility patch to ${GENIO_DEFS_HPP}"
}

restore_genio_defs_for_arm64() {
    if [[ "${genio_defs_patched}" == "1" && -f "${genio_defs_backup}" ]]; then
        cp -a "${genio_defs_backup}" "${GENIO_DEFS_HPP}"
    fi
}

cleanup() {
    restore_genio_defs_for_arm64
    restore_afsimsdk_subdir_deps
    restore_dynamic_install_pri
    if [[ "${cleanup_build_dir}" == "1" ]]; then
        rm -rf "${BUILD_DIR}"
    fi
}
trap cleanup EXIT

mkdir -p "${BUILD_DIR}"
patch_dynamic_install_pri
patch_afsimsdk_subdir_deps
patch_genio_defs_for_arm64

qmake_config_add=""
qmake_config_del=""
if [[ "${BUILD_TYPE}" == "Release" ]]; then
    qmake_config_add="release"
    qmake_config_del="debug"
else
    qmake_config_add="debug"
    qmake_config_del="release"
fi

qmake_cmd=("${QMAKE_BIN}")
if [[ -n "${qmake_spec}" ]]; then
    qmake_cmd+=("-spec" "${qmake_spec}")
fi
qmake_cmd+=(
    "${AFSIMSDK_SRC_DIR}/AFSimSDK.pro"
    "CONFIG+=${qmake_config_add}"
    "CONFIG-=${qmake_config_del}"
)

if [[ "${TARGET_ARCH}" == "arm64" && "${ARM64_QT_INCLUDE_FALLBACK}" == "1" && "${QMAKE_EXTRA_ARGS}" == *"QT="* ]]; then
    qmake_path="${QMAKE_BIN}"
    if [[ ! -x "${qmake_path}" ]]; then
        qmake_path="$(command -v "${QMAKE_BIN}" || true)"
    fi
    if [[ -n "${qmake_path}" ]]; then
        qt_prefix="$(cd "$(dirname "${qmake_path}")/.." && pwd -P)"
        if [[ -d "${qt_prefix}/include" ]]; then
            qmake_cmd+=("INCLUDEPATH+=${qt_prefix}/include")
        fi
        if [[ -d "${qt_prefix}/include/QtCore" ]]; then
            qmake_cmd+=("INCLUDEPATH+=${qt_prefix}/include/QtCore")
        fi
    fi
fi

if [[ -n "${QMAKE_EXTRA_ARGS}" ]]; then
    # shellcheck disable=SC2206
    qmake_extra=(${QMAKE_EXTRA_ARGS})
    qmake_cmd+=("${qmake_extra[@]}")
fi

pushd "${BUILD_DIR}" >/dev/null
"${qmake_cmd[@]}"
make -j "${BUILD_JOBS:-$(nproc)}"
popd >/dev/null

mapfile -t built_libs < <(
    find "${BUILD_DIR}" "${AFSIMSDK_SRC_DIR}/bin/lnx" \
        \( -type f -o -type l \) \
        \( -name 'libafs*.so' -o -name 'libafs*.so.*' \) \
        2>/dev/null | sort -u
)

if [[ "${#built_libs[@]}" -eq 0 ]]; then
    echo "No libafs*.so* outputs found after build." >&2
    exit 1
fi

expected_pattern="x86-64"
if [[ "${TARGET_ARCH}" == "arm64" ]]; then
    expected_pattern="AArch64|ARM aarch64"
fi

can_check_arch=1
if ! command -v file >/dev/null 2>&1; then
    can_check_arch=0
    echo "Warning: 'file' command not found; skipping AFSimSDK output architecture validation." >&2
fi

for lib_path in "${built_libs[@]}"; do
    if [[ -L "${lib_path}" ]]; then
        continue
    fi
    if [[ "${can_check_arch}" != "1" ]]; then
        continue
    fi
    desc="$(file -b "${lib_path}" || true)"
    if [[ "${desc}" == *"ELF"* ]] && ! grep -Eq "${expected_pattern}" <<<"${desc}"; then
        echo "Library arch mismatch for ${lib_path}: ${desc}" >&2
        exit 1
    fi
done

install_lib_dir="${OUT_SDK_DIR}/lib/${BUILD_TYPE}"
mkdir -p "${install_lib_dir}"

for lib_path in "${built_libs[@]}"; do
    cp -a "${lib_path}" "${install_lib_dir}/"
done

install_src_dir="${OUT_SDK_DIR}/src"
rm -rf "${install_src_dir}"
mkdir -p "${install_src_dir}"
cp -a "${AFSIMSDK_SRC_DIR}/." "${install_src_dir}/"
rm -rf "${install_src_dir}/.git" "${install_src_dir}/bin" "${install_src_dir}/lib_x64"

echo "AFSimSDK ${BUILD_TYPE} build staged to:"
echo "  ${install_lib_dir}"
echo "  ${install_src_dir}"
