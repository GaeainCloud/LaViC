#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "${script_dir}/../../../.." && pwd)"
source_zip="${repo_root}/runtime-agent/examples/workspace-forest-fire/lavic-scenario/forest-fire-lavic-scenario.zip"
scenario_json="${script_dir}/multi-target-tot-lavic-scenario.json"
output_zip="${script_dir}/multi-target-tot-lavic-scenario.zip"
package_tmp="$(mktemp -d)"
trap 'rm -rf "${package_tmp}"' EXIT

if [[ ! -f "${source_zip}" ]]; then
  echo "Missing reusable asset package: ${source_zip}" >&2
  exit 1
fi

if [[ ! -f "${scenario_json}" ]]; then
  echo "Missing generated scenario JSON: ${scenario_json}" >&2
  exit 1
fi

unzip -q "${source_zip}" 'assets/*' -d "${package_tmp}"
cp "${scenario_json}" "${package_tmp}/multi-target-tot-lavic-scenario.json"
(
  cd "${package_tmp}"
  zip -qr "${output_zip}" multi-target-tot-lavic-scenario.json assets
)

echo "Built ${output_zip}"
