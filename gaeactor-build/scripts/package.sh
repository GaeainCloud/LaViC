#!/bin/bash
set -euo pipefail
ARM64_RUNTIME_CRT_DIR="crt"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
MONOREPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"

if [[ $# -ne 9 && $# -ne 10 ]]; then
    echo "Usage: $0 <Release|Debug> <branch_name> <major> <minor> <revision> <build> <deploy_bin_path> <empty_tarball> <output_dir> [target_arch]" >&2
    exit 1
fi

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

sanitize_artifact_token() {
    local value="$1"

    value="$(printf '%s' "${value}" | sed -E 's|[^A-Za-z0-9._-]|_|g')"
    value="$(printf '%s' "${value}" | sed -E 's|_+|_|g; s|^_+||; s|_+$||')"

    printf '%s\n' "${value}"
}

clean_original_data_dir() {
    local original_data_dir="$1"

    if [[ ! -d "${original_data_dir}" ]]; then
        return 0
    fi

    find "${original_data_dir}" -mindepth 1 ! -name "placeholder" -exec rm -rf {} +
    touch "${original_data_dir}/placeholder"
}

sync_gaeactor_runtime_cfg() {
    local runtime_dir="$1"
    local source_cfg_dir="${GAEACTOR_RUNTIME_CFG_SOURCE:-${MONOREPO_ROOT}/GaeactorEngineDynaModex/dyniel/gaeactor-hub/cfg/cfg}"

    if [[ ! -d "${source_cfg_dir}" ]]; then
        echo "Gaeactor runtime cfg source not found: ${source_cfg_dir}" >&2
        exit 1
    fi

    mkdir -p "${runtime_dir}/cfg"
    cp -r "${source_cfg_dir}/." "${runtime_dir}/cfg/"
}

write_runtime_kill_script() {
    local runtime_dir="$1"

    cat > "${runtime_dir}/kill_process1.sh" <<'EOF'
#!/bin/bash
set -euo pipefail

export LANG=en_US.UTF-8

group_name="${1:-}"
if [[ -z "${group_name}" ]]; then
    echo "Usage: $0 <group_name>" >&2
    exit 1
fi

declare -A selected_pids=()
self_pid="$$"
parent_pid="${PPID:-}"

should_skip_pid() {
    local pid="$1"
    local cmd="$2"

    [[ -z "${pid}" ]] && return 0
    [[ "${pid}" == "${self_pid}" ]] && return 0
    [[ -n "${parent_pid}" && "${pid}" == "${parent_pid}" ]] && return 0
    [[ "${cmd}" == *"kill_process1.sh"* ]] && return 0

    return 1
}

is_runtime_process() {
    local cmd="$1"

    case "${cmd}" in
        *"run_group_cmd.sh "*|*"gaeactor-hub-manager "*|*"gaeactor-hub "*|*"gaeactor-process-monitor "*|*"SensorClusterService "*|*"CommPhysicsLayerService "*|*"MPAR-Service "*|*"sar_runtime "*|*"gaeactor-record "*|*"gaeactor-environment-service "*|*"redis-server "*)
            return 0
            ;;
        *)
            return 1
            ;;
    esac
}

mark_pid() {
    local pid="$1"
    local cmd

    cmd="$(ps -p "${pid}" -o args= 2>/dev/null || true)"
    if [[ -z "${cmd}" ]]; then
        return 0
    fi
    if should_skip_pid "${pid}" "${cmd}"; then
        return 0
    fi

    selected_pids["${pid}"]=1
}

collect_descendants() {
    local pid="$1"
    local child

    while IFS= read -r child; do
        [[ -z "${child}" ]] && continue
        collect_descendants "${child}"
        mark_pid "${child}"
    done < <(pgrep -P "${pid}" 2>/dev/null || true)
}

while IFS= read -r pid; do
    [[ -z "${pid}" ]] && continue
    cmd="$(ps -p "${pid}" -o args= 2>/dev/null || true)"
    if should_skip_pid "${pid}" "${cmd}"; then
        continue
    fi
    if ! is_runtime_process "${cmd}"; then
        continue
    fi

    mark_pid "${pid}"
    if [[ "${cmd}" == *"run_group_cmd.sh "* ]]; then
        collect_descendants "${pid}"
    fi
done < <(pgrep -f -- "${group_name}" 2>/dev/null || true)

if [[ "${#selected_pids[@]}" -eq 0 ]]; then
    echo "No processes found for group_name=${group_name}."
    exit 0
fi

echo "Stopping processes for group_name=${group_name}..."
for pid in "${!selected_pids[@]}"; do
    proc_name="$(ps -p "${pid}" -o comm= 2>/dev/null || true)"
    echo "TERM ${pid} ${proc_name}"
    kill -TERM "${pid}" 2>/dev/null || true
done

/bin/sleep 1s

for pid in "${!selected_pids[@]}"; do
    if kill -0 "${pid}" 2>/dev/null; then
        proc_name="$(ps -p "${pid}" -o comm= 2>/dev/null || true)"
        echo "KILL ${pid} ${proc_name}"
        kill -KILL "${pid}" 2>/dev/null || true
    fi
done

echo "Stopped processes for group_name=${group_name}."
EOF
}

ensure_runtime_scripts_executable() {
    local runtime_dir="$1"

    local script
    for script in \
        deploy.sh \
        kill_process1.sh \
        run_group_cmd.sh \
        run_gaeactor_hub.sh \
        run_gaeactor_hub_cmd.sh \
        show_ver.sh
    do
        if [[ -f "${runtime_dir}/${script}" ]]; then
            chmod +x "${runtime_dir}/${script}"
        fi
    done
}

purge_arm64_template_runtime_libs() {
    local runtime_dir="$1"

    # The ARM empty template still carries stale eCAL runtime libs linked against
    # protobuf 3.12/libprotobuf.so.23. Remove that embedded runtime slice so the
    # package is repopulated from the refreshed ARM third-party payload.
    rm -f \
        "${runtime_dir}"/libecal_*.so \
        "${runtime_dir}"/libecal_*.so.* \
        "${runtime_dir}"/libecaltime-*.so \
        "${runtime_dir}"/libecaltime-*.so.* \
        "${runtime_dir}"/libprotobuf.so \
        "${runtime_dir}"/libprotobuf.so.* \
        "${runtime_dir}"/libprotobuf-lite.so \
        "${runtime_dir}"/libprotobuf-lite.so.* \
        "${runtime_dir}"/libprotoc.so \
        "${runtime_dir}"/libprotoc.so.*
}

patch_arm64_startup_scripts() {
    local runtime_dir="$1"

    if [[ -f "${runtime_dir}/run_group_cmd.sh" ]]; then
        cat > "${runtime_dir}/run_group_cmd.sh" <<'EOF'
#!/bin/bash
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CRTDIR="${SCRIPT_DIR}"
RTDIR="${CRTDIR}/__ARM64_RUNTIME_CRT_DIR__"
RTLOADER="${CRTDIR}/ld-linux-aarch64.so.1"
group_name=${1}
local_ip=${2}
gaeactor_hub_http_port=${3}
gaeactor_hub_websocket_port=${4}
gaeactor_hub_heartbeat_port=${5}
gaeactor_hub_manager_review_websocket_port=${6}

gaeactor_hub_manager_http_port=${7}
gaeactor_hub_manager_websocket_port=${8}
gaeactor_process_monitor_http_port=${9}

redis_ip=${10}
redis_port=${11}
redis_pwd="${12:-${REDIS_PASSWORD:?Set REDIS_PASSWORD or pass the Redis password}}"
export REDIS_PASSWORD="$redis_pwd"
export GAEACTOR_ENV_SERVICE_NAME="gaeactor-env-svc-${group_name}"
# Each Hub and its Manager share one guard file; independent groups never share it.
if [[ -n "${GAEACTOR_RUNTIME_ADMIN_TOKEN:-}" ]]; then
    if [[ ${#GAEACTOR_RUNTIME_ADMIN_TOKEN} -lt 32 || ! "$group_name" =~ ^[a-zA-Z0-9_.-]+$ ]]; then
        echo "Invalid runtime guard credential length or group name" >&2
        exit 1
    fi
    guard_dir="${GAEACTOR_RUNTIME_GUARD_DIR:-${CRTDIR}/runtime-control}"
    (umask 077; mkdir -p "$guard_dir") || exit 1
    export GAEACTOR_RUNTIME_GUARD_FILE="${guard_dir}/${group_name}.json"
    umask 077
fi
START_MPAR_SAR_SERVICES="${START_MPAR_SAR_SERVICES:-0}"
export START_MPAR_SAR_SERVICES

run_with_runtime() {
    unset LD_PRELOAD LD_AUDIT

    if [[ ! -x "${RTLOADER}" ]]; then
        if [[ -x "${RTDIR}/ld-linux-aarch64.so.1" ]]; then
            cp -f "${RTDIR}/ld-linux-aarch64.so.1" "${RTLOADER}" && chmod 755 "${RTLOADER}"
        fi
    fi

    if [[ ! -x "${RTLOADER}" ]]; then
        echo "Missing ARM runtime loader: ${RTLOADER}" >&2
        return 127
    fi

    LD_LIBRARY_PATH="${RTDIR}:${CRTDIR}:${LD_LIBRARY_PATH}" "${RTLOADER}" --library-path "${RTDIR}:${CRTDIR}" "$@"
}

echo ' group_name ' ${group_name}
echo ' local_ip ' ${local_ip}
echo ' gaeactor_hub_http_port ' ${gaeactor_hub_http_port}
echo ' gaeactor_hub_websocket_port ' ${gaeactor_hub_websocket_port}
echo ' gaeactor_hub_heartbeat_port ' ${gaeactor_hub_heartbeat_port}
echo ' gaeactor_hub_manager_review_websocket_port ' ${gaeactor_hub_manager_review_websocket_port}

echo ' gaeactor_hub_manager_http_port ' ${gaeactor_hub_manager_http_port}
echo ' gaeactor_hub_manager_websocket_port ' ${gaeactor_hub_manager_websocket_port}
echo ' gaeactor_process_monitor_http_port ' ${gaeactor_process_monitor_http_port}

echo ' redis_ip ' ${redis_ip}
echo ' redis_port ' ${redis_port}
echo ' redis authentication configured'
echo ' START_MPAR_SAR_SERVICES ' ${START_MPAR_SAR_SERVICES}

if (echo >"/dev/tcp/${redis_ip}/${redis_port}") >/dev/null 2>&1; then
    echo "redis_server already listening on ${redis_ip}:${redis_port}"
else
    echo 'start redis_server 'sh
    cd "$CRTDIR/redis-7.2.4/bin"
    rm -f dump.rdb appendonly.aof
    rm -rf appendonlydir
    find . -maxdepth 1 -type f -name 'temp-*.rdb' -delete
    run_with_runtime ./redis-server --bind "${redis_ip}" --port "${redis_port}" --requirepass "${redis_pwd}" &
    cd "$CRTDIR"
    /bin/sleep 1s
fi
echo 'start gaeactor-hub-manager'
run_with_runtime ./gaeactor-hub-manager "${group_name}" "${local_ip}" "${gaeactor_hub_manager_http_port}" "${gaeactor_hub_manager_websocket_port}" "${gaeactor_hub_http_port}" "${gaeactor_hub_websocket_port}" "${gaeactor_hub_heartbeat_port}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

/bin/sleep 1s
echo 'start gaeactor-hub'
run_with_runtime ./gaeactor-hub "${group_name}" "${local_ip}" "${gaeactor_hub_http_port}" "${gaeactor_hub_websocket_port}" "${gaeactor_hub_heartbeat_port}" "${gaeactor_hub_manager_websocket_port}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

if [[ "${START_MPAR_SAR_SERVICES:-0}" == "1" ]]; then
    echo 'start MPAR-Service'
    run_with_runtime ./MPAR-Service "${group_name}" &

    echo 'start sar_runtime'
    run_with_runtime ./sar_runtime "${group_name}" &
else
    echo 'skip MPAR-Service and sar_runtime (START_MPAR_SAR_SERVICES!=1)'
fi

echo 'start gaeactor-process-monitor'
run_with_runtime ./gaeactor-process-monitor "${group_name}" "${local_ip}" "${gaeactor_process_monitor_http_port}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

echo 'start SensorClusterService'
run_with_runtime ./SensorClusterService "${group_name}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

echo 'start CommPhysicsLayerService'
run_with_runtime ./CommPhysicsLayerService "${group_name}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

echo 'start gaeactor-environment-service'
mkdir -p "${CRTDIR}/logs"
run_with_runtime ./gaeactor-environment-service "${group_name}" >> "${CRTDIR}/logs/gaeactor_environment_service_${group_name}.log" 2>&1
EOF
        sed -i "s|__ARM64_RUNTIME_CRT_DIR__|${ARM64_RUNTIME_CRT_DIR}|g" "${runtime_dir}/run_group_cmd.sh"
        chmod +x "${runtime_dir}/run_group_cmd.sh"
    fi

    if [[ -f "${runtime_dir}/run_gaeactor_hub_cmd.sh" ]]; then
        cat > "${runtime_dir}/run_gaeactor_hub_cmd.sh" <<'EOF'
#!/bin/bash
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CRTDIR="${SCRIPT_DIR}"
RTDIR="${CRTDIR}/__ARM64_RUNTIME_CRT_DIR__"
RTLOADER="${CRTDIR}/ld-linux-aarch64.so.1"
group_name=${1}
local_ip=${2}
gaeactor_hub_http_port=${3}
gaeactor_hub_websocket_port=${4}
gaeactor_hub_heartbeat_port=${5}

gaeactor_hub_manager_http_port=${6}
gaeactor_hub_manager_websocket_port=${7}

redis_ip=${8}
redis_port=${9}
redis_pwd="${10:-${REDIS_PASSWORD:?Set REDIS_PASSWORD or pass the Redis password}}"
export REDIS_PASSWORD="$redis_pwd"

run_with_runtime() {
    unset LD_PRELOAD LD_AUDIT

    if [[ ! -x "${RTLOADER}" ]]; then
        if [[ -x "${RTDIR}/ld-linux-aarch64.so.1" ]]; then
            cp -f "${RTDIR}/ld-linux-aarch64.so.1" "${RTLOADER}" && chmod 755 "${RTLOADER}"
        fi
    fi

    if [[ ! -x "${RTLOADER}" ]]; then
        echo "Missing ARM runtime loader: ${RTLOADER}" >&2
        return 127
    fi

    LD_LIBRARY_PATH="${RTDIR}:${CRTDIR}:${LD_LIBRARY_PATH}" "${RTLOADER}" --library-path "${RTDIR}:${CRTDIR}" "$@"
}

echo ' group_name ' ${group_name}
echo ' local_ip ' ${local_ip}
echo ' gaeactor_hub_http_port ' ${gaeactor_hub_http_port}
echo ' gaeactor_hub_websocket_port ' ${gaeactor_hub_websocket_port}
echo ' gaeactor_hub_heartbeat_port ' ${gaeactor_hub_heartbeat_port}

echo ' gaeactor_hub_manager_http_port ' ${gaeactor_hub_manager_http_port}
echo ' gaeactor_hub_manager_websocket_port ' ${gaeactor_hub_manager_websocket_port}

echo ' redis_ip ' ${redis_ip}
echo ' redis_port ' ${redis_port}
echo ' redis authentication configured'

if (echo >"/dev/tcp/${redis_ip}/${redis_port}") >/dev/null 2>&1; then
    echo "redis_server already listening on ${redis_ip}:${redis_port}"
else
    echo 'start redis_server 'sh
    cd "$CRTDIR/redis-7.2.4/bin"
    rm -f dump.rdb appendonly.aof
    rm -rf appendonlydir
    find . -maxdepth 1 -type f -name 'temp-*.rdb' -delete
    run_with_runtime ./redis-server --bind "${redis_ip}" --port "${redis_port}" --requirepass "${redis_pwd}" &
    cd "$CRTDIR"
    /bin/sleep 2s
fi
echo 'start gaeactor-hub-manager'
run_with_runtime ./gaeactor-hub-manager "${group_name}" "${local_ip}" "${gaeactor_hub_manager_http_port}" "${gaeactor_hub_manager_websocket_port}" "${redis_ip}" "${redis_port}" "${redis_pwd}"
EOF
        sed -i "s|__ARM64_RUNTIME_CRT_DIR__|${ARM64_RUNTIME_CRT_DIR}|g" "${runtime_dir}/run_gaeactor_hub_cmd.sh"
        chmod +x "${runtime_dir}/run_gaeactor_hub_cmd.sh"
    fi
}

patch_amd64_startup_scripts() {
    local runtime_dir="$1"

    if [[ -f "${runtime_dir}/run_group_cmd.sh" ]]; then
        cat > "${runtime_dir}/run_group_cmd.sh" <<'EOF'
#!/bin/bash
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CRTDIR="${SCRIPT_DIR}"
group_name=${1}
local_ip=${2}
gaeactor_hub_http_port=${3}
gaeactor_hub_websocket_port=${4}
gaeactor_hub_heartbeat_port=${5}
gaeactor_hub_manager_review_websocket_port=${6}

gaeactor_hub_manager_http_port=${7}
gaeactor_hub_manager_websocket_port=${8}
gaeactor_process_monitor_http_port=${9}

redis_ip=${10}
redis_port=${11}
redis_pwd="${12:-${REDIS_PASSWORD:?Set REDIS_PASSWORD or pass the Redis password}}"
export REDIS_PASSWORD="$redis_pwd"
export GAEACTOR_ENV_SERVICE_NAME="gaeactor-env-svc-${group_name}"
# Each Hub and its Manager share one guard file; independent groups never share it.
if [[ -n "${GAEACTOR_RUNTIME_ADMIN_TOKEN:-}" ]]; then
    if [[ ${#GAEACTOR_RUNTIME_ADMIN_TOKEN} -lt 32 || ! "$group_name" =~ ^[a-zA-Z0-9_.-]+$ ]]; then
        echo "Invalid runtime guard credential length or group name" >&2
        exit 1
    fi
    guard_dir="${GAEACTOR_RUNTIME_GUARD_DIR:-${CRTDIR}/runtime-control}"
    (umask 077; mkdir -p "$guard_dir") || exit 1
    export GAEACTOR_RUNTIME_GUARD_FILE="${guard_dir}/${group_name}.json"
    umask 077
fi
START_MPAR_SAR_SERVICES="${START_MPAR_SAR_SERVICES:-0}"
export START_MPAR_SAR_SERVICES

run_with_runtime() {
    unset LD_PRELOAD LD_AUDIT
    export LD_LIBRARY_PATH="${CRTDIR}/lib:${CRTDIR}:${LD_LIBRARY_PATH:-}"
    "$@"
}

echo ' group_name ' ${group_name}
echo ' local_ip ' ${local_ip}
echo ' gaeactor_hub_http_port ' ${gaeactor_hub_http_port}
echo ' gaeactor_hub_websocket_port ' ${gaeactor_hub_websocket_port}
echo ' gaeactor_hub_heartbeat_port ' ${gaeactor_hub_heartbeat_port}
echo ' gaeactor_hub_manager_review_websocket_port ' ${gaeactor_hub_manager_review_websocket_port}

echo ' gaeactor_hub_manager_http_port ' ${gaeactor_hub_manager_http_port}
echo ' gaeactor_hub_manager_websocket_port ' ${gaeactor_hub_manager_websocket_port}
echo ' gaeactor_process_monitor_http_port ' ${gaeactor_process_monitor_http_port}

echo ' redis_ip ' ${redis_ip}
echo ' redis_port ' ${redis_port}
echo ' redis authentication configured'
echo ' START_MPAR_SAR_SERVICES ' ${START_MPAR_SAR_SERVICES}

if (echo >"/dev/tcp/${redis_ip}/${redis_port}") >/dev/null 2>&1; then
    echo "redis_server already listening on ${redis_ip}:${redis_port}"
else
    echo 'start redis_server 'sh
    cd "$CRTDIR/redis-7.2.4/bin"
    rm -f dump.rdb appendonly.aof
    rm -rf appendonlydir
    find . -maxdepth 1 -type f -name 'temp-*.rdb' -delete
    run_with_runtime ./redis-server --bind "${redis_ip}" --port "${redis_port}" --requirepass "${redis_pwd}" &
    cd "$CRTDIR"
    /bin/sleep 1s
fi
echo 'start gaeactor-hub-manager'
run_with_runtime ./gaeactor-hub-manager "${group_name}" "${local_ip}" "${gaeactor_hub_manager_http_port}" "${gaeactor_hub_manager_websocket_port}" "${gaeactor_hub_http_port}" "${gaeactor_hub_websocket_port}" "${gaeactor_hub_heartbeat_port}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

/bin/sleep 1s
echo 'start gaeactor-hub'
run_with_runtime ./gaeactor-hub "${group_name}" "${local_ip}" "${gaeactor_hub_http_port}" "${gaeactor_hub_websocket_port}" "${gaeactor_hub_heartbeat_port}" "${gaeactor_hub_manager_websocket_port}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

if [[ "${START_MPAR_SAR_SERVICES:-0}" == "1" ]]; then
    echo 'start MPAR-Service'
    run_with_runtime ./MPAR-Service "${group_name}" &

    echo 'start sar_runtime'
    run_with_runtime ./sar_runtime "${group_name}" &
else
    echo 'skip MPAR-Service and sar_runtime (START_MPAR_SAR_SERVICES!=1)'
fi

echo 'start gaeactor-process-monitor'
run_with_runtime ./gaeactor-process-monitor "${group_name}" "${local_ip}" "${gaeactor_process_monitor_http_port}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

echo 'start SensorClusterService'
run_with_runtime ./SensorClusterService "${group_name}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

echo 'start CommPhysicsLayerService'
run_with_runtime ./CommPhysicsLayerService "${group_name}" "${redis_ip}" "${redis_port}" "${redis_pwd}" &

echo 'start gaeactor-environment-service'
mkdir -p "${CRTDIR}/logs"
run_with_runtime ./gaeactor-environment-service "${group_name}" >> "${CRTDIR}/logs/gaeactor_environment_service_${group_name}.log" 2>&1
EOF
        chmod +x "${runtime_dir}/run_group_cmd.sh"
    fi

    if [[ -f "${runtime_dir}/run_gaeactor_hub_cmd.sh" ]]; then
        cat > "${runtime_dir}/run_gaeactor_hub_cmd.sh" <<'EOF'
#!/bin/bash
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CRTDIR="${SCRIPT_DIR}"
group_name=${1}
local_ip=${2}
gaeactor_hub_http_port=${3}
gaeactor_hub_websocket_port=${4}
gaeactor_hub_heartbeat_port=${5}

gaeactor_hub_manager_http_port=${6}
gaeactor_hub_manager_websocket_port=${7}

redis_ip=${8}
redis_port=${9}
redis_pwd="${10:-${REDIS_PASSWORD:?Set REDIS_PASSWORD or pass the Redis password}}"
export REDIS_PASSWORD="$redis_pwd"

run_with_runtime() {
    unset LD_PRELOAD LD_AUDIT
    export LD_LIBRARY_PATH="${CRTDIR}/lib:${CRTDIR}:${LD_LIBRARY_PATH:-}"
    "$@"
}

echo ' group_name ' ${group_name}
echo ' local_ip ' ${local_ip}
echo ' gaeactor_hub_http_port ' ${gaeactor_hub_http_port}
echo ' gaeactor_hub_websocket_port ' ${gaeactor_hub_websocket_port}
echo ' gaeactor_hub_heartbeat_port ' ${gaeactor_hub_heartbeat_port}

echo ' gaeactor_hub_manager_http_port ' ${gaeactor_hub_manager_http_port}
echo ' gaeactor_hub_manager_websocket_port ' ${gaeactor_hub_manager_websocket_port}

echo ' redis_ip ' ${redis_ip}
echo ' redis_port ' ${redis_port}
echo ' redis authentication configured'

if (echo >"/dev/tcp/${redis_ip}/${redis_port}") >/dev/null 2>&1; then
    echo "redis_server already listening on ${redis_ip}:${redis_port}"
else
    echo 'start redis_server 'sh
    cd "$CRTDIR/redis-7.2.4/bin"
    rm -f dump.rdb appendonly.aof
    rm -rf appendonlydir
    find . -maxdepth 1 -type f -name 'temp-*.rdb' -delete
    run_with_runtime ./redis-server --bind "${redis_ip}" --port "${redis_port}" --requirepass "${redis_pwd}" &
    cd "$CRTDIR"
    /bin/sleep 2s
fi
echo 'start gaeactor-hub-manager'
run_with_runtime ./gaeactor-hub-manager "${group_name}" "${local_ip}" "${gaeactor_hub_manager_http_port}" "${gaeactor_hub_manager_websocket_port}" "${redis_ip}" "${redis_port}" "${redis_pwd}"
EOF
        chmod +x "${runtime_dir}/run_gaeactor_hub_cmd.sh"
    fi
}

purge_runtime_root_files() {
    local runtime_dir="$1"
    shift
    local file_name

    for file_name in "$@"; do
        rm -f "${runtime_dir}/${file_name}" "${runtime_dir}/lib/${file_name}"
    done
}

validate_amd64_runtime_package() {
    local runtime_dir="$1"
    local runtime_lib_dir="${runtime_dir}/lib"
    local binary_path=""
    local rel_path=""
    local ldd_output=""
    local line=""
    local banned_name=""
    local -a banned_runtime_files=(
        ld-linux-x86-64.so.2
        libc.so.6
        libpthread.so.0
        libm.so.6
        libdl.so.2
        libresolv.so.2
        librt.so.1
        libutil.so.1
    )
    local -a required_binaries=(
        gaeactor-hub-manager
        gaeactor-hub
        gaeactor-process-monitor
        gaeactor-record
        redis-7.2.4/bin/redis-server
    )

    if ! command -v ldd >/dev/null 2>&1; then
        echo "ldd is required for amd64 runtime validation." >&2
        exit 1
    fi

    for banned_name in "${banned_runtime_files[@]}"; do
        if [[ -e "${runtime_dir}/${banned_name}" || -e "${runtime_lib_dir}/${banned_name}" ]]; then
            echo "Bundled amd64 glibc-family runtime file is not allowed: ${banned_name}" >&2
            exit 1
        fi
    done

    for rel_path in "${required_binaries[@]}"; do
        binary_path="${runtime_dir}/${rel_path}"
        if [[ ! -x "${binary_path}" ]]; then
            echo "Missing amd64 runtime binary for validation: ${rel_path}" >&2
            exit 1
        fi

        ldd_output="$(LD_LIBRARY_PATH="${runtime_lib_dir}:${runtime_dir}:${LD_LIBRARY_PATH:-}" ldd "${binary_path}" 2>&1 || true)"
        if grep -Eq 'not found' <<<"${ldd_output}"; then
            echo "amd64 runtime validation found unresolved dependencies for ${rel_path}:" >&2
            printf '%s\n' "${ldd_output}" >&2
            exit 1
        fi

        while IFS= read -r line; do
            for banned_name in "${banned_runtime_files[@]}"; do
                if [[ "${line}" == *"${banned_name}"* ]] && [[ "${line}" == *"${runtime_dir}"* ]]; then
                    echo "amd64 runtime validation detected ${banned_name} resolving from packaged runtime for ${rel_path}." >&2
                    printf '%s\n' "${line}" >&2
                    exit 1
                fi
            done
        done <<<"${ldd_output}"
    done
}

build_type="$1"
branch_name="$2"
ver_major="$3"
ver_minor="$4"
ver_revision="$5"
ver_build="$6"
deploy_bin_path="$7"
empty_tarball="$8"
output_dir="$9"
target_arch_raw="${10:-${TARGET_ARCH:-amd64}}"
target_arch="$(normalize_arch "${target_arch_raw}" || true)"
if [[ -z "${target_arch}" ]]; then
    echo "Unsupported target arch: ${target_arch_raw}. Use one of: amd64, arm64" >&2
    exit 1
fi

platform="linux_${target_arch}"

build_kind="release"
if [[ "${build_type}" == "Debug" ]]; then
    build_kind="debug"
fi

version_suffix="${branch_name}"
if [[ "${branch_name}" == release_* ]]; then
    version_suffix="${branch_name#release_}"
fi
version_suffix="$(sanitize_artifact_token "${version_suffix}")"
if [[ -z "${version_suffix}" ]]; then
    echo "Failed to derive a safe artifact suffix from branch name: ${branch_name}" >&2
    exit 1
fi

artifact_name_arch="gaeactor_${build_kind}_${version_suffix}_${platform}.tar.gz"
artifact_name_legacy="gaeactor_${build_kind}_${version_suffix}.tar.gz"
version_file="${VERSION_FILE:-deploy/VERSION}"

work_dir=$(mktemp -d)
base_dir="${work_dir}/gaeactor_${platform}"
mkdir -p "${base_dir}"

if [[ ! -f "${empty_tarball}" ]]; then
    echo "Empty template tarball not found: ${empty_tarball}" >&2
    exit 1
fi

tar -zxf "${empty_tarball}" -C "${base_dir}"
package_root="${base_dir}"
if [[ -d "${base_dir}/gaeactor_${platform}/gaeactor_linux" ]]; then
    package_root="${base_dir}/gaeactor_${platform}"
elif [[ "${target_arch}" == "amd64" && -d "${base_dir}/gaeactor_linux_amd64/gaeactor_linux" ]]; then
    package_root="${base_dir}/gaeactor_linux_amd64"
fi

mkdir -p "${package_root}/gaeactor_linux"

cp -r "${deploy_bin_path}/lnx/bin"/* "${package_root}/gaeactor_linux/"
cp -r "${deploy_bin_path}/lnx/lib"/* "${package_root}/gaeactor_linux/"
source_cfg_dir="${MONOREPO_ROOT}/GaeactorEngineDynaModex/dyniel/gaeactor-hub/cfg/cfg"
if [[ -d "${source_cfg_dir}" ]]; then
    mkdir -p "${package_root}/gaeactor_linux/cfg"
    for cfg_file in settingsconfig.json advancedsettings.json runningmode.json lavic_desktopcfg.json; do
        if [[ -f "${source_cfg_dir}/${cfg_file}" ]]; then
            cp "${source_cfg_dir}/${cfg_file}" "${package_root}/gaeactor_linux/cfg/${cfg_file}"
        fi
    done
fi
if [[ ! -f "${version_file}" ]]; then
    echo "Version file not found: ${version_file}" >&2
    exit 1
fi
cp "${version_file}" "${package_root}/gaeactor_linux/VERSION"
cp deploy/show_ver.sh "${package_root}/gaeactor_linux/"
cp deploy/ecal.ini "${package_root}/gaeactor_linux/"
cp deploy/ecaltime.ini "${package_root}/gaeactor_linux/"
sync_gaeactor_runtime_cfg "${package_root}/gaeactor_linux"
write_runtime_kill_script "${package_root}/gaeactor_linux"
ensure_runtime_scripts_executable "${package_root}/gaeactor_linux"

mkdir -p "${output_dir}"

runtime_third_path="${RUNTIME_DEP_THIRD_PATH:-${THIRD_PATH:-}}"
runtime_missing_report="${RUNTIME_DEP_MISSING_REPORT:-${output_dir}/.generated/runtime-missing-package-${build_kind}-${target_arch}.txt}"
runtime_required_execs_default="redis-7.2.4/bin/redis-server:redis-7.2.4/bin/redis-cli:redis-7.2.4/bin/redis-benchmark:redis-7.2.4/bin/redis-check-rdb:redis-7.2.4/bin/redis-check-aof"
runtime_required_sonames_default=""
runtime_ignored_sonames_default=""
runtime_required_execs=""
runtime_required_sonames=""
runtime_ignored_sonames=""
mkdir -p "$(dirname "${runtime_missing_report}")"

case "${target_arch}" in
    arm64)
        purge_arm64_template_runtime_libs "${package_root}/gaeactor_linux"
        runtime_required_sonames_default="libarmadillo.so.10:libgdal.so.30:libblas.so.3:liblapack.so.3:libarpack.so.2:libgfortran.so.5:libecal_ecaltime_pb.so.5"
        runtime_required_execs="${ARM64_RUNTIME_REQUIRED_EXECUTABLES:-${runtime_required_execs_default}}"
        runtime_required_sonames="${ARM64_RUNTIME_REQUIRED_SONAMES:-${runtime_required_sonames_default}}"

        rm -rf \
            "${package_root}/gaeactor_linux/${ARM64_RUNTIME_CRT_DIR}" \
            "${package_root}/gaeactor_linux/.crt" \
            "${package_root}/gaeactor_linux/crt"
        rm -f \
            "${package_root}/gaeactor_linux/ld-linux-aarch64.so.1" \
            "${package_root}/gaeactor_linux/libc.so.6" \
            "${package_root}/gaeactor_linux/libm.so.6" \
            "${package_root}/gaeactor_linux/libpthread.so.0" \
            "${package_root}/gaeactor_linux/librt.so.1" \
            "${package_root}/gaeactor_linux/libdl.so.2"

        patch_arm64_startup_scripts "${package_root}/gaeactor_linux"
        ARM64_RUNTIME_CRT_DIR="${ARM64_RUNTIME_CRT_DIR}" \
        RUNTIME_DEP_MISSING_REPORT="${runtime_missing_report}" \
        RUNTIME_DEP_REQUIRED_EXECUTABLES="${runtime_required_execs}" \
        RUNTIME_DEP_REQUIRED_SONAMES="${runtime_required_sonames}" \
            bash "${REPO_ROOT}/scripts/stage_runtime_deps.sh" "${package_root}/gaeactor_linux" "${target_arch}" "${runtime_third_path}"

        if [[ -d "${package_root}/gaeactor_linux/${ARM64_RUNTIME_CRT_DIR}" ]]; then
            if [[ ! -x "${package_root}/gaeactor_linux/${ARM64_RUNTIME_CRT_DIR}/ld-linux-aarch64.so.1" ]]; then
                echo "Missing staged ARM runtime loader under ${ARM64_RUNTIME_CRT_DIR}" >&2
                exit 1
            fi

            ln -sfn ../cfg "${package_root}/gaeactor_linux/${ARM64_RUNTIME_CRT_DIR}/cfg"
            ln -sfn ../data "${package_root}/gaeactor_linux/${ARM64_RUNTIME_CRT_DIR}/data"
            for runtime_alias in crt .crt; do
                if [[ "${runtime_alias}" == "${ARM64_RUNTIME_CRT_DIR}" ]]; then
                    continue
                fi
                ln -sfn "${ARM64_RUNTIME_CRT_DIR}" "${package_root}/gaeactor_linux/${runtime_alias}"
            done

            if [[ -f "${package_root}/gaeactor_linux/libhiredis.so.1.1.0" ]]; then
                ln -sfn libhiredis.so.1.1.0 "${package_root}/gaeactor_linux/libhiredis.so"
                ln -sfn libhiredis.so.1.1.0 "${package_root}/gaeactor_linux/libhiredis.so.0.14"
            fi

            rm -f \
                "${package_root}/gaeactor_linux/ld-linux-aarch64.so.1" \
                "${package_root}/gaeactor_linux/libc.so.6" \
                "${package_root}/gaeactor_linux/libm.so.6" \
                "${package_root}/gaeactor_linux/libpthread.so.0" \
                "${package_root}/gaeactor_linux/librt.so.1" \
                "${package_root}/gaeactor_linux/libdl.so.2"
        fi
        ;;
    amd64)
        runtime_required_sonames_default="libafsBrawler.so.1:libafsWsfMil.so.1:libhv.so:libgfortran.so.5:libquadmath.so.0:libpcre.so.3"
        runtime_ignored_sonames_default="ld-linux-x86-64.so.2:libc.so.6:libpthread.so.0:libm.so.6:libdl.so.2:libresolv.so.2:librt.so.1:libutil.so.1"
        runtime_required_execs="${AMD64_RUNTIME_REQUIRED_EXECUTABLES:-${runtime_required_execs_default}}"
        runtime_required_sonames="${AMD64_RUNTIME_REQUIRED_SONAMES:-${runtime_required_sonames_default}}"
        runtime_ignored_sonames="${AMD64_RUNTIME_IGNORED_SONAMES:-${runtime_ignored_sonames_default}}"
        purge_runtime_root_files "${package_root}/gaeactor_linux" \
            ld-linux-x86-64.so.2 \
            libc.so.6 \
            libpthread.so.0 \
            libm.so.6 \
            libdl.so.2 \
            libresolv.so.2 \
            librt.so.1 \
            libutil.so.1
        patch_amd64_startup_scripts "${package_root}/gaeactor_linux"
        RUNTIME_DEP_MISSING_REPORT="${runtime_missing_report}" \
        RUNTIME_DEP_REQUIRED_EXECUTABLES="${runtime_required_execs}" \
        RUNTIME_DEP_REQUIRED_SONAMES="${runtime_required_sonames}" \
        RUNTIME_DEP_IGNORED_SONAMES="${runtime_ignored_sonames}" \
            bash "${REPO_ROOT}/scripts/stage_runtime_deps.sh" "${package_root}/gaeactor_linux" "${target_arch}" "${runtime_third_path}"
        validate_amd64_runtime_package "${package_root}/gaeactor_linux"
        ;;
esac

if [[ -d "${package_root}/gaeactor_linux/redis-7.2.4/bin" ]]; then
    rm -f "${package_root}/gaeactor_linux/redis-7.2.4/bin/dump.rdb"
    rm -f "${package_root}/gaeactor_linux/redis-7.2.4/bin/appendonly.aof"
    rm -rf "${package_root}/gaeactor_linux/redis-7.2.4/bin/appendonlydir"
    find "${package_root}/gaeactor_linux/redis-7.2.4/bin" -maxdepth 1 -type f -name 'temp-*.rdb' -delete
fi

clean_original_data_dir "${package_root}/gaeactor_linux/OriginalData"

tar -zcf "${output_dir}/${artifact_name_arch}" -C "$(dirname "${package_root}")" "$(basename "${package_root}")"
if [[ "${target_arch}" == "amd64" ]]; then
    cp -f "${output_dir}/${artifact_name_arch}" "${output_dir}/${artifact_name_legacy}"
fi

rm -rf "${work_dir}"

echo "Created ${output_dir}/${artifact_name_arch}"
if [[ "${target_arch}" == "amd64" ]]; then
    echo "Created ${output_dir}/${artifact_name_legacy}"
fi
