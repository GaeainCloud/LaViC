import { createHash } from "node:crypto";
import type {
  ControlPlaneCommand,
  ReviewDecision,
} from "../schemas/runtime.js";

// ---------------------------------------------------------------------------
// Ledger types
// ---------------------------------------------------------------------------

export type RuntimeCommandLedgerEntry = {
  key: string;
  commandId: string;
  action: string;
  agentId?: string;
  targetId?: string;
  status: "pending" | "accepted" | "rejected";
  firstTickId: number;
  lastTickId: number;
  firstSeenMs: number;
  lastSeenMs: number;
  expiresAtMs: number;
  resultStatus?: string;
};

export type RuntimeCommandIdentity = {
  key: string;
  action: string;
  agentId?: string;
  targetId?: string;
  ttlMs: number;
};

export type CommandLedgerEntry = {
  commandId: string;
  agentId?: string;
  targetId: string;
  action: string;
  status: string;
  tickId: number;
  params: Record<string, unknown>;
};

// ---------------------------------------------------------------------------
// Dedup rule configuration (injected, not hardcoded)
// ---------------------------------------------------------------------------

export type DedupKeyType = "strike" | "target" | "flight" | "generic";

export interface CommandDedupRule {
  /** Action name to match (or "*" for fallback) */
  action: string;
  /** How to construct the dedup key */
  keyType: DedupKeyType;
  /** Dedup window in milliseconds */
  ttlMs: number;
  /** For "strike" keys: hash field paths to fallback on (e.g. ["params.Location"]) */
  hashFields?: string[];
}

export const STRIKE_COMMAND_RETRY_TTL_MS = 10 * 1000;

export const DEFAULT_DEDUP_RULES: CommandDedupRule[] = [
  {
    action: "wTWpSCUl",
    keyType: "strike",
    ttlMs: STRIKE_COMMAND_RETRY_TTL_MS,
    hashFields: ["params.Location", "params"],
  },
  { action: "ASSIGN_HANDLE_AGENTS", keyType: "target", ttlMs: 2 * 60 * 1000 },
  { action: "Heading", keyType: "flight", ttlMs: 30 * 1000 },
  { action: "Height", keyType: "flight", ttlMs: 30 * 1000 },
  { action: "Speed", keyType: "flight", ttlMs: 30 * 1000 },
  { action: "*", keyType: "generic", ttlMs: 30 * 1000 },
];

// ---------------------------------------------------------------------------
// Status classification (injected, not hardcoded)
// ---------------------------------------------------------------------------

export const DEFAULT_SUCCESS_STATUSES = ["accepted", "applied", "ok", "success", "succeeded"];
export const DEFAULT_PENDING_STATUSES = ["pending", "queued", "inflight", "running", "processing"];

// ---------------------------------------------------------------------------
// CommandGate
// ---------------------------------------------------------------------------

export class CommandGate {
  #rules: CommandDedupRule[];
  #successStatuses: string[];
  #pendingStatuses: string[];

  constructor(input?: {
    dedupRules?: CommandDedupRule[];
    successStatuses?: string[];
    pendingStatuses?: string[];
  }) {
    this.#rules = input?.dedupRules ?? DEFAULT_DEDUP_RULES;
    this.#successStatuses = input?.successStatuses ?? DEFAULT_SUCCESS_STATUSES;
    this.#pendingStatuses = input?.pendingStatuses ?? DEFAULT_PENDING_STATUSES;
  }

  /** Apply dedup to a review decision's approved commands. */
  apply(input: {
    ledger: Map<string, RuntimeCommandLedgerEntry>;
    keyMap: Map<string, string>;
    reviewDecision: ReviewDecision;
    tickId: number;
    onSuppress?: (suppressed: Array<Record<string, unknown>>) => void;
  }): ReviewDecision {
    const now = Date.now();
    this.prune(input.ledger, input.keyMap, now);

    const approvedCommands: ControlPlaneCommand[] = [];
    const suppressed: Array<Record<string, unknown>> = [];

    for (const command of input.reviewDecision.approvedCommands) {
      const identity = this.identity(command);
      if (!identity) {
        approvedCommands.push(command);
        continue;
      }

      const existing = input.ledger.get(identity.key);
      if (
        existing &&
        existing.expiresAtMs > now &&
        existing.status !== "rejected"
      ) {
        existing.lastTickId = input.tickId;
        existing.lastSeenMs = now;
        suppressed.push({
          commandId: command.commandId,
          action: identity.action,
          agentId: identity.agentId,
          targetId: identity.targetId,
          existingCommandId: existing.commandId,
          firstTickId: existing.firstTickId,
          status: existing.status,
          ttlRemainingMs: existing.expiresAtMs - now,
        });
        continue;
      }

      approvedCommands.push(command);
      const entry: RuntimeCommandLedgerEntry = {
        key: identity.key,
        commandId: command.commandId,
        action: identity.action,
        agentId: identity.agentId,
        targetId: identity.targetId,
        status: "pending",
        firstTickId: input.tickId,
        lastTickId: input.tickId,
        firstSeenMs: now,
        lastSeenMs: now,
        expiresAtMs: now + identity.ttlMs,
      };
      input.ledger.set(identity.key, entry);
      input.keyMap.set(command.commandId, identity.key);
    }

    if (suppressed.length > 0 && input.onSuppress) {
      input.onSuppress(suppressed);
    }

    if (suppressed.length === 0) {
      return input.reviewDecision;
    }

    return {
      ...input.reviewDecision,
      approvedCommands,
      notes: [
        ...input.reviewDecision.notes,
        `runtime command gate suppressed ${suppressed.length} duplicate command(s).`,
      ],
    };
  }

  /** Update ledger entries from dispatch results. */
  updateFromDispatch(input: {
    ledger: Map<string, RuntimeCommandLedgerEntry>;
    keyMap: Map<string, string>;
    results: Array<{ commandId: string; status: string }>;
  }): void {
    const now = Date.now();
    for (const result of input.results) {
      const key = input.keyMap.get(result.commandId);
      if (!key) continue;
      const entry = input.ledger.get(key);
      if (!entry) continue;

      const status = String(result.status ?? "");
      entry.resultStatus = status;
      entry.lastSeenMs = now;
      if (this.isSuccess(status)) {
        entry.status = "accepted";
      } else if (this.isPending(status)) {
        entry.status = "pending";
      } else {
        entry.status = "rejected";
        entry.expiresAtMs = now + 5000;
      }
    }
    this.prune(input.ledger, input.keyMap, now);
  }

  /** Derive execution memory entries for fast decision. */
  executionMemory(
    ledger: Map<string, RuntimeCommandLedgerEntry>,
  ): CommandLedgerEntry[] {
    const now = Date.now();
    return Array.from(ledger.values())
      .filter((entry) => entry.expiresAtMs > now && entry.status !== "rejected")
      .map((entry) => ({
        commandId: entry.commandId,
        agentId: entry.agentId,
        targetId: entry.targetId ?? entry.action,
        action: entry.action,
        status: entry.status,
        tickId: entry.lastTickId,
        params: entry.targetId ? { targetId: entry.targetId } : {},
      }));
  }

  // --- identity extraction (rule-driven, not hardcoded) ---

  identity(command: ControlPlaneCommand): RuntimeCommandIdentity | null {
    const payload = this.#objectRecord(command.payload);
    const action = typeof payload.action === "string" ? payload.action : undefined;
    if (!action) return null;

    const agentId =
      typeof payload.agent_id === "string" ? payload.agent_id : undefined;
    const params = this.#objectRecord(payload.params);
    const targetId =
      typeof params.targetId === "string"
        ? params.targetId
        : typeof payload.targetId === "string"
          ? payload.targetId
          : undefined;

    // Find matching rule (first explicit action match, then fallback)
    let rule = this.#rules.find((r) => r.action === action);
    if (!rule) rule = this.#rules.find((r) => r.action === "*");
    if (!rule) return null;

    const key = this.#buildDedupKey(rule.keyType, action, agentId, targetId, params, rule.hashFields);
    return { key, action, agentId, targetId, ttlMs: rule.ttlMs };
  }

  // --- ledger maintenance ---

  prune(
    ledger: Map<string, RuntimeCommandLedgerEntry>,
    keyMap: Map<string, string>,
    now: number,
  ): void {
    for (const [key, entry] of ledger) {
      if (entry.expiresAtMs <= now) {
        ledger.delete(key);
      }
    }
    for (const [commandId, key] of keyMap) {
      if (!ledger.has(key)) {
        keyMap.delete(commandId);
      }
    }
  }

  // --- status helpers ---

  isSuccess(status: string): boolean {
    return this.#successStatuses.includes(status.toLowerCase());
  }

  isPending(status: string): boolean {
    return this.#pendingStatuses.includes(status.toLowerCase());
  }

  // --- private ---

  #buildDedupKey(
    keyType: DedupKeyType,
    action: string,
    agentId: string | undefined,
    targetId: string | undefined,
    params: Record<string, unknown>,
    hashFields?: string[],
  ): string {
    switch (keyType) {
      case "strike": {
        const token = targetId ?? this.#hashField(params, hashFields);
        return `strike:${token}`;
      }
      case "target": {
        return targetId ? `assign:${targetId}` : `target:${action}:${agentId ?? "unknown"}`;
      }
      case "flight": {
        return agentId
          ? `flight:${agentId}:${action}:${this.#hash(params)}`
          : `flight:unknown:${action}:0`;
      }
      case "generic": {
        return targetId
          ? `target-command:${action}:${agentId ?? "unknown"}:${targetId}`
          : `generic:${action}:${agentId ?? "unknown"}`;
      }
    }
  }

  #hashField(
    params: Record<string, unknown>,
    hashFields?: string[],
  ): string {
    if (!hashFields) return this.#hash(params);
    for (const field of hashFields) {
      const parts = field.split(".");
      let value: unknown = params;
      for (const part of parts) {
        if (value && typeof value === "object") {
          value = (value as Record<string, unknown>)[part];
        } else {
          value = undefined;
          break;
        }
      }
      if (value !== undefined) {
        return this.#hash(value);
      }
    }
    return this.#hash(params);
  }

  #hash(value: unknown): string {
    return createHash("sha1")
      .update(JSON.stringify(value ?? null))
      .digest("hex")
      .slice(0, 16);
  }

  #objectRecord(value: unknown): Record<string, unknown> {
    if (value && typeof value === "object" && !Array.isArray(value)) {
      return value as Record<string, unknown>;
    }
    return {};
  }
}
