#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
scenarios=(
  "workspace-multi-target-tot"
  "workspace-contested-air-sead"
  "workspace-maritime-escort-asw"
  "workspace-joint-island-operation"
)

# Keep exported instance objects aligned with the strict Jackson DTO used by
# lavic_core. Unknown properties make the whole ZIP import fail before any
# scenario data is processed.
agent_instance_fields='[
  "agentKey", "agentDesc", "waypoints", "modelUrlSymbols", "instanceName",
  "asmParentPath", "agentId", "agentInstId", "agentOffsetKey", "agentKeyword",
  "asmKey", "agentName", "agentCamp", "agentNameI18n", "agentType",
  "modelUrlSlim", "modelUrlFat", "modelUrlPAK", "modelUrlMedium", "doctrines",
  "iffcode", "clusterCodes", "ncycles", "agentJetdsCodes", "instanceNodeType",
  "freelanceable", "freelanceableDynamics", "locatable", "locatableDynamics",
  "navigatable", "navigatableDynamics", "missionable", "missionableDynamics",
  "vardefs", "varpool", "model", "audit"
]'

for workspace in "${scenarios[@]}"; do
  workspace_dir="${repo_root}/runtime-agent/examples/${workspace}"
  scenario_dir="${workspace_dir}/lavic-scenario"
  echo "Validating ${workspace}"
  for required_file in runtime.json AGENTS.md soul.md user.md scenario.md tools.md memory.md; do
    if [[ ! -s "${workspace_dir}/${required_file}" ]]; then
      echo "Missing Runtime Agent workspace file: ${workspace_dir}/${required_file}" >&2
      exit 1
    fi
  done
  runtime_agent_count="$(jq '.agents | length' "${workspace_dir}/runtime.json")"
  workspace_agent_count="$(find "${workspace_dir}/.agents" -mindepth 2 -maxdepth 2 -type f -name agent.md | wc -l)"
  if [[ "${runtime_agent_count}" -ne "${workspace_agent_count}" ]]; then
    echo "Runtime Agent count mismatch in ${workspace}: runtime.json=${runtime_agent_count}, files=${workspace_agent_count}" >&2
    exit 1
  fi
  while IFS= read -r agent_id; do
    if [[ ! -s "${workspace_dir}/.agents/${agent_id}/agent.md" ]]; then
      echo "Missing Runtime Agent definition: ${workspace_dir}/.agents/${agent_id}/agent.md" >&2
      exit 1
    fi
  done < <(jq -r '.agents[]' "${workspace_dir}/runtime.json")
  if ! find "${workspace_dir}/plans" -maxdepth 1 -type f -name '*.md' -print -quit | rg -q .; then
    echo "Missing Runtime Agent plan in ${workspace_dir}/plans" >&2
    exit 1
  fi
  node "${scenario_dir}/generate-scenario.mjs"
  node "${scenario_dir}/validation/validate-scenario.mjs"
  scenario_json="$(find "${scenario_dir}" -maxdepth 1 -type f -name '*-lavic-scenario.json' -print -quit)"
  unknown_instance_fields="$(
    jq -r --argjson allowed "${agent_instance_fields}" \
      '[.[].agentInstances[] | keys[]] | unique - $allowed | join(",")' \
      "${scenario_json}"
  )"
  if [[ -n "${unknown_instance_fields}" ]]; then
    echo "Unsupported AgentInstance fields: ${unknown_instance_fields}" >&2
    exit 1
  fi
  bash "${scenario_dir}/build-package.sh"
  zip_file="$(find "${scenario_dir}" -maxdepth 1 -type f -name '*-lavic-scenario.zip' -print -quit)"
  unzip -tq "${zip_file}" >/dev/null
done

echo "All LaViC scenario suite checks passed"
