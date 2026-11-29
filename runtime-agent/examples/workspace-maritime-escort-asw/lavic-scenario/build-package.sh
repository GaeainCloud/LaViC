#!/usr/bin/env bash
set -euo pipefail
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)";repo_root="$(cd "${script_dir}/../../../.." && pwd)"
source_zip="${repo_root}/runtime-agent/examples/workspace-contested-air-sead/lavic-scenario/contested-air-sead-lavic-scenario.zip";json="${script_dir}/maritime-escort-asw-lavic-scenario.json";output="${script_dir}/maritime-escort-asw-lavic-scenario.zip";tmp="$(mktemp -d)";trap 'rm -rf "${tmp}"' EXIT
unzip -q "${source_zip}" 'assets/*' -d "${tmp}";cp "${json}" "${tmp}/maritime-escort-asw-lavic-scenario.json";(cd "${tmp}"&&zip -qr "${output}" maritime-escort-asw-lavic-scenario.json assets);echo "Built ${output}"
