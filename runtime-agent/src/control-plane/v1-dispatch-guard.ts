import type { AgentCommand, ExecutorContract } from "./agent-command.js";
import type { RuntimeSnapshot } from "../schemas/runtime.js";
import { FactionError, FactionRegistry, type FactionRunScope } from "../runtime/faction-registry.js";
import { isEngineResolvedTargetReference } from "../runtime/lavic-location-params.js";

type Reference = { path: string; kind: "controlled_resource" | "observed_entity" | "entity_local_resource" | "public_resource" };

/** Validate every reference before transport; the Hub must independently enforce the same scope. */
export function guardFactionCommand(input: {
  scope: FactionRunScope; registry: FactionRegistry; command: AgentCommand;
  contract: ExecutorContract; view: RuntimeSnapshot; expectedOwnershipRevision: string;
}): string[] {
  const { scope, registry, command, contract, view } = input;
  if (registry.revision() !== input.expectedOwnershipRevision) throw new FactionError("OWNERSHIP_REVISION_CONFLICT", "ownership changed");
  const actor = contract.agentId ?? contract.agentInstanceId;
  if (!actor || command.agentId !== actor || command.executorId !== contract.executorId) {
    throw new FactionError("CROSS_FACTION_CONTROL_DENIED", "executor and instance binding disagree");
  }
  registry.assertOwned(scope.factionId, [actor]);
  const controlled = new Set([actor]);
  for (const id of Array.isArray(contract.resourceBinding.resourceIds) ? contract.resourceBinding.resourceIds : []) {
    if (typeof id !== "string") throw new FactionError("ENTITY_REFERENCE_UNCLASSIFIED", "invalid resource binding");
    const boundId = id.startsWith("agent:") ? id.slice(6) : id;
    registry.assertOwned(scope.factionId, [boundId]); controlled.add(boundId);
  }
  const refs = parseReferences(contract.entityReferences);
  const observedIds = new Set([...view.targets, ...view.tracks].map((t) => String(t.targetId ?? t.entityId ?? t.id ?? "")));
  const classified = new Set<string>();
  for (const ref of refs) {
    for (const { path, value } of resolvePath(command.params, ref.path.split("."))) {
      classified.add(path);
      const ids = Array.isArray(value) ? value : [value];
      if (ids.some((id) => typeof id !== "string" || !id)) throw new FactionError("ENTITY_REFERENCE_UNCLASSIFIED", `invalid reference ${path}`);
      if (ref.kind === "controlled_resource") { registry.assertOwned(scope.factionId, ids as string[]); for (const id of ids as string[]) controlled.add(id); }
      else if (ref.kind === "observed_entity") {
        for (const id of ids as string[]) if (!observedIds.has(id) && registry.owner(id) !== scope.factionId) throw new FactionError("ENTITY_NOT_VISIBLE", path);
      } else {
        // Local/public resources need an explicit contract-provided allowlist, never a model assertion.
        const allowed = contract.referenceAllowlist as Record<string, unknown> | undefined;
        const values = allowed?.[ref.path];
        if (!Array.isArray(values) || ids.some((id) => !values.includes(id))) throw new FactionError("ENTITY_REFERENCE_UNCLASSIFIED", `unverified resource ${path}`);
      }
    }
  }
  // LaViC's target-resolved launch action accepts targetId as a runtime
  // semantic parameter even though older V1 contracts only declare Location.
  // Classify that one exact, action-bound parameter as an observed entity so
  // the faction guard still proves visibility before the adapter resolves the
  // target location. All other undeclared entity-like fields remain denied.
  for (const [path, value] of Object.entries(command.params)) {
    if (classified.has(path) || !isEngineResolvedTargetReference({
      entry: { engineAction: contract.actionKeyword },
      field: path,
    })) continue;
    const ids = Array.isArray(value) ? value : [value];
    if (ids.some((id) => typeof id !== "string" || !id)) {
      throw new FactionError("ENTITY_REFERENCE_UNCLASSIFIED", `invalid reference ${path}`);
    }
    for (const id of ids as string[]) {
      if (!observedIds.has(id)) {
        throw new FactionError("ENTITY_NOT_VISIBLE", path);
      }
    }
    classified.add(path);
  }
  const check = (value: unknown, path = "") => {
    if (!value || typeof value !== "object") return;
    for (const [key, child] of Object.entries(value)) {
      const full = path ? `${path}.${key}` : key;
      if (/(?:agent|actor|instance|target|resource|handle|parent|payload)(?:_?ids?)$/i.test(key) && !classified.has(full)) {
        throw new FactionError("ENTITY_REFERENCE_UNCLASSIFIED", full);
      }
      if (!classified.has(full)) check(child, full);
    }
  };
  check(command.params);
  return [...controlled];
}

function parseReferences(value: unknown): Reference[] {
  if (value === undefined || value === null) return [];
  if (!Array.isArray(value)) throw new FactionError("ENTITY_REFERENCE_UNCLASSIFIED", "invalid contract references");
  return value.map((item) => {
    if (!item || typeof item.path !== "string" || !/^[\w*]+(?:\.[\w*]+)*$/.test(item.path) ||
      !["controlled_resource", "observed_entity", "entity_local_resource", "public_resource"].includes(item.kind)) {
      throw new FactionError("ENTITY_REFERENCE_UNCLASSIFIED", "invalid contract reference path/kind");
    }
    return item as Reference;
  });
}

function resolvePath(value: unknown, parts: string[], path = ""): Array<{ path: string; value: unknown }> {
  if (!parts.length) return [{ path, value }];
  if (!value || typeof value !== "object") return [];
  const [head, ...rest] = parts;
  const entries = head === "*" ? Object.entries(value) : [[head, (value as Record<string, unknown>)[head]] as const];
  return entries.filter(([, v]) => v !== undefined).flatMap(([k, v]) => resolvePath(v, rest, path ? `${path}.${k}` : k));
}
