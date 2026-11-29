import { afterEach, describe, expect, it, vi } from "vitest";

import {
  CommandGate,
  STRIKE_COMMAND_RETRY_TTL_MS,
  type RuntimeCommandLedgerEntry,
} from "../../src/runtime/command-gate.js";
import type { ControlPlaneCommand, ReviewDecision } from "../../src/schemas/runtime.js";

function strikeCommand(commandId: string): ControlPlaneCommand {
  return {
    commandId,
    actor: {
      actorId: "fast-strike-executor",
      actorType: "agent",
      roles: ["runtime_fast_executor"],
      scopes: ["world.write"],
      sourceAdapter: "runtime-agent",
    },
    name: "world.entity.command.action",
    version: "v1",
    execution: { dryRun: false, idempotencyKey: commandId, priority: "high" },
    payload: {
      agent_id: "red-missile-01",
      action: "wTWpSCUl",
      params: {
        targetId: "blue-bunker-01",
        LaunchWpk: "route0",
        Location: { lon: 120.29, lat: 23.27, hgt: 0 },
      },
    },
  };
}

function review(command: ControlPlaneCommand): ReviewDecision {
  return {
    tickId: 1,
    approvedActions: [],
    approvedCommands: [command],
    rejectedActions: [],
    notes: ["approved"],
  };
}

describe("CommandGate", () => {
  afterEach(() => {
    vi.useRealTimers();
  });

  it("allows strike retry after the short v1 launch confirmation window", () => {
    vi.useFakeTimers();
    vi.setSystemTime(new Date("2026-01-01T00:00:00.000Z"));

    const gate = new CommandGate();
    const ledger = new Map<string, RuntimeCommandLedgerEntry>();
    const keyMap = new Map<string, string>();

    const first = gate.apply({
      ledger,
      keyMap,
      reviewDecision: review(strikeCommand("cmd_strike_1")),
      tickId: 1,
    });
    expect(first.approvedCommands).toHaveLength(1);

    gate.updateFromDispatch({
      ledger,
      keyMap,
      results: [{ commandId: "cmd_strike_1", status: "accepted" }],
    });

    vi.setSystemTime(Date.now() + STRIKE_COMMAND_RETRY_TTL_MS - 1000);
    const suppressed = gate.apply({
      ledger,
      keyMap,
      reviewDecision: review(strikeCommand("cmd_strike_2")),
      tickId: 2,
    });
    expect(suppressed.approvedCommands).toHaveLength(0);
    expect(suppressed.notes).toEqual(
      expect.arrayContaining([expect.stringContaining("suppressed 1 duplicate")]),
    );

    vi.setSystemTime(Date.now() + 2000);
    const retried = gate.apply({
      ledger,
      keyMap,
      reviewDecision: review(strikeCommand("cmd_strike_3")),
      tickId: 3,
    });
    expect(retried.approvedCommands).toHaveLength(1);
  });
});
