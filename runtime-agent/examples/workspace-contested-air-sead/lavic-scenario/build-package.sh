#!/usr/bin/env bash
set -euo pipefail
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "${script_dir}/../../../.." && pwd)"
source_zip="${repo_root}/runtime-agent/examples/workspace-multi-target-tot/lavic-scenario/multi-target-tot-lavic-scenario.zip"
scenario_json="${script_dir}/contested-air-sead-lavic-scenario.json"
output_zip="${script_dir}/contested-air-sead-lavic-scenario.zip"
package_tmp="$(mktemp -d)"; trap 'rm -rf "${package_tmp}"' EXIT
unzip -q "${source_zip}" 'assets/*' -d "${package_tmp}"
cp "${scenario_json}" "${package_tmp}/contested-air-sead-lavic-scenario.json"
(cd "${package_tmp}" && zip -qr "${output_zip}" contested-air-sead-lavic-scenario.json assets)
echo "Built ${output_zip}"
