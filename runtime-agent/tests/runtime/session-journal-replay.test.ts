import { describe, expect, it } from "vitest";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { readFileSync } from "node:fs";
import {
  SessionJournal,
} from "../../src/runtime/session-journal.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const fixturesDir = path.resolve(__dirname, "..", "fixtures", "taskgoal", "journal");

function loadFixture(name: string): string {
  return readFileSync(path.join(fixturesDir, name), "utf8");
}

describe("session-journal-replay", () => {
  // RP-01: Full replay
  it("RP-01: replays complete NDJSON and recovers all valid events", () => {
    const ndjson = loadFixture("taskgoal-session.ndjson");
    const result = SessionJournal.replayFromNdjson(ndjson);

    expect(result.events.length).toBe(6);
    expect(result.warnings.length).toBe(0);
    expect(result.droppedEvents).toBe(0);

    // Verify event types
    const eventTypes = result.events.map((e) => e.type);
    expect(eventTypes).toContain("session.started");
    expect(eventTypes).toContain("world.tick.synced");
    expect(eventTypes).toContain("executor.catalog.refreshed");
    expect(eventTypes).toContain("agent.run.started");
    expect(eventTypes).toContain("agent.run.completed");
  });

  // RP-02: Query causal chain
  it("RP-02: can trace agent runs from replayed events", () => {
    const ndjson = loadFixture("taskgoal-session.ndjson");
    const result = SessionJournal.replayFromNdjson(ndjson);

    const agentRunEvents = result.events.filter(
      (e) => e.type === "agent.run.started" || e.type === "agent.run.completed",
    );
    expect(agentRunEvents.length).toBeGreaterThanOrEqual(2);

    // Find a specific run
    const started = result.events.find(
      (e) => e.type === "agent.run.started",
    );
    expect(started).toBeDefined();
    if (started && started.type === "agent.run.started") {
      expect(started.record.agentId).toBe("agent-001");
      expect(started.record.authorityLevel).toBe("frontline");
    }
  });

  // RP-03: Replay empty journal
  it("RP-03: replay of empty NDJSON returns no events", () => {
    const result = SessionJournal.replayFromNdjson("");
    expect(result.events.length).toBe(0);
    expect(result.droppedEvents).toBe(0);
  });

  // RP-04: Corrupted line is skipped
  it("RP-04: corrupted JSON line is skipped with warning", () => {
    const ndjson = loadFixture("taskgoal-session-corrupted.ndjson");
    const result = SessionJournal.replayFromNdjson(ndjson);

    // Should skip the bad lines but recover valid ones
    expect(result.warnings.length).toBeGreaterThan(0);
    expect(result.droppedEvents).toBeGreaterThanOrEqual(2);

    // Valid events still recovered
    const sessionStarted = result.events.find((e) => e.type === "session.started");
    expect(sessionStarted).toBeDefined();

    const tickEvents = result.events.filter((e) => e.type === "world.tick.synced");
    expect(tickEvents.length).toBe(2);
  });

  // RP-05: Duplicate events
  it("RP-05: replay handles duplicate events (accepts all)", () => {
    const journal = new SessionJournal();
    journal.append({ type: "session.started", sessionId: "dup-test", recordSig: "sig", at: "now" });
    journal.append({ type: "world.tick.synced", tickId: 1, worldSnapshotHash: "snap-001" });
    journal.append({ type: "world.tick.synced", tickId: 1, worldSnapshotHash: "snap-001" });
    // Duplicate tick event — replay accepts both

    const ndjson = journal.toNdjson();
    const result = SessionJournal.replayFromNdjson(ndjson);
    expect(result.events.length).toBe(3);
  });

  // Round-trip: write -> replay
  it("round-trip: journal -> NDJSON -> replay produces same events", () => {
    const journal = new SessionJournal();
    journal.append({ type: "session.started", sessionId: "rt", recordSig: "sig", at: "now" });
    journal.append({ type: "world.tick.synced", tickId: 1, worldSnapshotHash: "s1" });
    journal.append({ type: "executor.catalog.refreshed", tickId: 1, catalogVersion: "cv1" });
    journal.append({
      type: "task_goal.state.changed",
      before: undefined,
      after: {
        taskGoalId: "tg-001",
        parentGlobalGoalId: "g-001",
        ownerAgentId: "a-001",
        authorityLevel: "frontline",
        state: "validating",
        objective: "Test",
        executorId: "exec-001",
        executorParams: {},
        preconditions: {},
        successCriteria: {},
        dependsOn: [],
        priority: 50,
        trigger: { type: "immediate" },
        createdAtTick: 1,
        updatedAtTick: 1,
        sourceAgentRunId: "r-001",
        revision: 0,
      },
      reason: "created",
    });

    const ndjson = journal.toNdjson();
    const result = SessionJournal.replayFromNdjson(ndjson);

    expect(result.events.length).toBe(4);
    expect(result.droppedEvents).toBe(0);

    // Verify event types match
    const types = result.events.map((e) => e.type);
    expect(types).toEqual([
      "session.started",
      "world.tick.synced",
      "executor.catalog.refreshed",
      "task_goal.state.changed",
    ]);
  });

  it("TEL-21/TEL-22: round-trips temporal evidence ledger updates", () => {
    const journal = new SessionJournal();
    journal.append({
      type: "temporal_evidence.updated",
      taskGoalId: "tg-observe",
      commandId: "cmd-observe",
      reason: "collecting temporal evidence",
      state: {
        ledgerKey: "tg-observe|rule|observer-001|target-001",
        taskGoalId: "tg-observe",
        ruleId: "rule",
        sourceId: "observer-001",
        targetId: "target-001",
        status: "collecting",
        validEventCount: 1,
        distinctEvidenceTicks: [10],
        evidenceRefs: ["evt-10"],
        seenFeedbackIds: ["evt-10"],
        firstEvidenceTick: 10,
        lastEvidenceTick: 10,
        lastObservedAtTick: 3,
        lastLocation: { lon: 119.9, lat: 30.7 },
        resetCount: 0,
        updatedAtTick: 3,
        version: 1,
      },
    });

    const replay = SessionJournal.replayFromNdjson(journal.toNdjson());
    expect(replay.droppedEvents).toBe(0);
    expect(replay.events[0]).toMatchObject({
      type: "temporal_evidence.updated",
      state: {
        sourceId: "observer-001",
        targetId: "target-001",
        evidenceRefs: ["evt-10"],
      },
    });
  });
});
