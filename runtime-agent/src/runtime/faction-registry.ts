import { createHash } from "node:crypto";
import { z } from "zod";

export const factionDefinitionSchema = z.object({
  factionId: z.string().min(1),
  displayName: z.string().min(1),
  engineIffCodes: z.array(z.string().min(1)).min(1),
  relations: z.record(z.string(), z.enum(["hostile", "neutral", "allied"])).default({}),
}).strict();
export type FactionDefinition = z.infer<typeof factionDefinitionSchema>;
export const factionRunScopeSchema = z.object({
  recordSig: z.string().min(1),
  battleRunId: z.string().min(1),
  factionId: z.string().min(1),
  runtimeSessionId: z.string().min(1),
  controllerEpoch: z.number().int().positive(),
}).strict();
export type FactionRunScope = z.infer<typeof factionRunScopeSchema>;

export class FactionError extends Error {
  constructor(public readonly code: string, message: string) {
    super(`${code}: ${message}`);
  }
}

export function scopeKey(scope: Pick<FactionRunScope, "recordSig" | "battleRunId" | "factionId">): string {
  return JSON.stringify([scope.recordSig, scope.battleRunId, scope.factionId]);
}

/** The ownership index is trusted runtime state. Never expose it to a planning agent. */
export class FactionRegistry {
  readonly #factions = new Map<string, FactionDefinition>();
  readonly #iff = new Map<string, string>();
  #owners = new Map<string, string>();
  // Freeze ownership for this battle, including across temporary missing snapshots.
  #seenOwners = new Map<string, string>();
  #quarantined = new Set<string>();
  #revision = "uninitialized";
  #sealed = false;

  constructor(definitions: FactionDefinition[]) {
    if (!definitions.length) throw new FactionError("FACTION_REQUIRED", "at least one faction is required");
    for (const raw of definitions) {
      const faction = factionDefinitionSchema.parse(raw);
      if (this.#factions.has(faction.factionId)) throw new FactionError("FACTION_MAPPING_UNRESOLVED", "duplicate campSig");
      this.#factions.set(faction.factionId, faction);
      for (const code of faction.engineIffCodes) {
        if (this.#iff.has(code)) throw new FactionError("FACTION_MAPPING_UNRESOLVED", `ambiguous iffcode ${code}`);
        this.#iff.set(code, faction.factionId);
      }
    }
    for (const faction of this.#factions.values()) {
      for (const id of Object.keys(faction.relations)) {
        if (id === faction.factionId || !this.#factions.has(id)) {
          throw new FactionError("FACTION_MAPPING_UNRESOLVED", `invalid relation ${id}`);
        }
      }
    }
  }

  exportState() { return { sealed: this.#sealed, seenOwners: [...this.#seenOwners], quarantined: [...this.#quarantined] }; }
  restore(state: { sealed?: boolean; seenOwners: Array<[string, string]>; quarantined: string[] }) { this.#sealed = state.sealed ?? true; this.#seenOwners = new Map(state.seenOwners); this.#quarantined = new Set(state.quarantined); }
  definitions(): FactionDefinition[] { return structuredClone([...this.#factions.values()]); }
  has(factionId: string): boolean { return this.#factions.has(factionId); }
  revision(): string { return this.#revision; }
  owner(engineAgentId: string): string | undefined { return this.#owners.get(engineAgentId); }
  /** Read-only historical ownership for classifying a previously observed terminal target. */
  observedOwner(engineAgentId: string): string | undefined {
    return this.#owners.get(engineAgentId) ?? this.#seenOwners.get(engineAgentId);
  }
  resolveIff(code: unknown): string | undefined {
    return typeof code === "string" || typeof code === "number" || typeof code === "bigint"
      ? this.#iff.get(String(code)) : undefined;
  }

  /** Missing, conflicting or changed ownership always removes execution authority. */
  refresh(platforms: ReadonlyArray<Record<string, unknown>>): void {
    const owners = new Map<string, string>();
    const seen = new Set<string>();
    for (const platform of platforms) {
      const id = String(platform.agentId ?? platform.id ?? "");
      if (!id) continue;
      const terminal = ["removed", "destroyed", "disabled", "invalid", "dead"]
        .includes(String(platform.status ?? "").toLowerCase());
      const owner = this.resolveIff(platform.iffcode);
      const declared = platform.agentCamp ?? platform.campSig;
      if (seen.has(id) || (owner && declared !== undefined && declared !== owner)
        || (owner && this.#seenOwners.has(id) && this.#seenOwners.get(id) !== owner)) {
        this.#quarantined.add(id);
      }
      seen.add(id);
      if (owner && this.#sealed && !this.#seenOwners.has(id)) this.#quarantined.add(id);
      if (owner && !this.#quarantined.has(id)) {
        this.#seenOwners.set(id, owner);
        if (!terminal) owners.set(id, owner);
      }
    }
    for (const id of this.#quarantined) owners.delete(id);
    this.#owners = owners;
    if (owners.size) this.#sealed = true;
    this.#revision = createHash("sha256").update(JSON.stringify([...owners].sort())).digest("hex");
  }

  assertOwned(factionId: string, instanceIds: string[]): void {
    if (!this.has(factionId)) throw new FactionError("FACTION_REQUIRED", "unregistered faction");
    if (!instanceIds.length) throw new FactionError("FACTION_MAPPING_UNRESOLVED", "no controlled instance");
    for (const id of instanceIds) {
      const owner = this.owner(id);
      if (!owner) throw new FactionError("FACTION_MAPPING_UNRESOLVED", `unresolved instance ${id}`);
      if (owner !== factionId) throw new FactionError("CROSS_FACTION_CONTROL_DENIED", `instance ${id} is not controlled by this faction`);
    }
  }

  relation(viewer: string, observed: string | undefined): string {
    if (!observed) return "unknown";
    if (viewer === observed) return "friendly";
    const explicit = this.#factions.get(viewer)?.relations[observed];
    if (explicit) return explicit;
    // The legacy V1 integration models the common red/blue battle as two
    // opposing camps. Keep an explicit relation authoritative, while making
    // an omitted relation usable for automatically discovered two-camp runs.
    return this.#factions.size === 2 && this.#factions.has(observed) ? "hostile" : "neutral";
  }
}
