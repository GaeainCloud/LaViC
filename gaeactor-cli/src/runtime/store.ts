import fs from "node:fs";
import path from "node:path";

import type { CommandResultEnvelope } from "../schemas/result.js";
import type { RuntimeAuditTickRequest } from "../schemas/runtime.js";
import type { RuntimeStreamEvent } from "./event-bus.js";

export type StoredCommandAck = {
  commandId: string;
  status: string;
  handledBy: string;
  policy: {
    allowed: boolean;
    ruleId?: string;
  };
  commandName?: string;
  agentId?: string;
  action?: string;
  params?: Record<string, unknown>;
  errors: CommandResultEnvelope["errors"];
  timestamp: string;
};

type RuntimeStateStoreOptions = {
  runtimeAuditFilePath: string;
};

export class RuntimeStateStore {
  private readonly commandAcks = new Map<string, StoredCommandAck[]>();
  private readonly recentEvents = new Map<string, RuntimeStreamEvent[]>();
  private readonly tickAudits = new Map<string, Map<number, RuntimeAuditTickRequest>>();

  constructor(private readonly options: RuntimeStateStoreOptions) {
    fs.mkdirSync(path.dirname(options.runtimeAuditFilePath), { recursive: true });
  }

  appendCommandAck(recordSig: string, ack: StoredCommandAck): void {
    const current = this.commandAcks.get(recordSig) ?? [];
    current.push(ack);
    this.commandAcks.set(recordSig, current.slice(-50));
  }

  getCommandAcks(recordSig: string): StoredCommandAck[] {
    return [...(this.commandAcks.get(recordSig) ?? [])];
  }

  appendEvent(event: RuntimeStreamEvent): void {
    const current = this.recentEvents.get(event.recordSig) ?? [];
    current.push(event);
    this.recentEvents.set(event.recordSig, current.slice(-50));
  }

  getRecentEvents(recordSig: string): RuntimeStreamEvent[] {
    return [...(this.recentEvents.get(recordSig) ?? [])];
  }

  storeTickAudit(payload: RuntimeAuditTickRequest): void {
    const current = this.tickAudits.get(payload.recordSig) ?? new Map();
    current.set(payload.tickId, payload);
    this.tickAudits.set(payload.recordSig, current);
    fs.appendFileSync(
      this.options.runtimeAuditFilePath,
      `${JSON.stringify(payload)}\n`,
      "utf8",
    );
  }

  getTickAudit(
    recordSig: string,
    tickId: number,
  ): RuntimeAuditTickRequest | undefined {
    return this.tickAudits.get(recordSig)?.get(tickId);
  }
}
