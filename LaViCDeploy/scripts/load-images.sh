#!/usr/bin/env bash
set -euo pipefail

if ! command -v docker >/dev/null 2>&1; then
  echo "docker is required but not found in PATH." >&2
  exit 1
fi

IMAGE_DIR="${1:-.}"

declare -A IMAGE_MAP=(
  ["mongo.tar"]="lavic-local/mongo:latest"
  ["nacos-server.tar"]="lavic-local/nacos-server:latest"
  ["minio.tar"]="lavic-local/minio:latest"
  ["neo4j.tar"]="lavic-local/neo4j:latest"
  ["lavic-gateway.tar"]="lavic-local/lavic-gateway:latest"
  ["lavic-user.tar"]="lavic-local/lavic-user:latest"
  ["lavic-core.tar"]="lavic-local/lavic-core:latest"
  ["lavic-web.tar"]="lavic-local/lavic-web:latest"
  ["gaeactor-hub.tar"]="lavic-local/gaeactor-hub:latest"
  ["tacview-bridge.tar"]="lavic-local/tacview-bridge:latest"
)

required_files=(
  mongo.tar
  nacos-server.tar
  minio.tar
  neo4j.tar
  lavic-gateway.tar
  lavic-user.tar
  lavic-core.tar
  lavic-web.tar
  gaeactor-hub.tar
  tacview-bridge.tar
)

for file in "${required_files[@]}"; do
  if [[ ! -f "${IMAGE_DIR}/${file}" ]]; then
    echo "Missing image tar: ${IMAGE_DIR}/${file}" >&2
    exit 1
  fi
done

load_and_tag() {
  local tar_file="$1"
  local target_tag="$2"
  local tar_path="${IMAGE_DIR}/${tar_file}"

  echo "Loading ${tar_path} ..."
  local output
  output="$(docker load -i "${tar_path}")"
  echo "${output}"

  local loaded_ref
  local loaded_id
  loaded_ref="$(printf '%s\n' "${output}" | awk -F': ' '/Loaded image: /{print $2}' | tail -n 1)"
  loaded_id="$(printf '%s\n' "${output}" | awk -F': ' '/Loaded image ID: /{print $2}' | tail -n 1)"

  if [[ -n "${loaded_ref}" ]]; then
    docker tag "${loaded_ref}" "${target_tag}"
  elif [[ -n "${loaded_id}" ]]; then
    docker tag "${loaded_id}" "${target_tag}"
  else
    echo "Failed to determine loaded image ref for ${tar_file}." >&2
    exit 1
  fi

  echo "Tagged ${target_tag}"
}

for file in "${required_files[@]}"; do
  load_and_tag "${file}" "${IMAGE_MAP[${file}]}"
done

echo "All image tar files were loaded and retagged successfully."
