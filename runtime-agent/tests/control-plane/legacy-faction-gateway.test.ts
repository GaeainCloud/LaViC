import { describe, expect, it, vi } from "vitest";
import { LegacyFactionGateway } from "../../src/control-plane/legacy-faction-gateway.js";
import { FactionRegistry } from "../../src/runtime/faction-registry.js";
import { catalog, contract, definitions, gateway, scope, snapshot } from "../helpers/faction-fakes.js";

describe("original runtime faction boundary", () => {
  function setup() {
    const raw = snapshot();
    raw.platforms[0].runtimeActions = [{ keyword: "move", actionKey: "move" }];
    raw.recentEvents = [
      { eventId: "red-event", type: "detected", sourceAgentId: "r1", targetId: "seen" },
      { eventId: "friendly-event", type: "target_updated", sourceAgentId: "r1", targetId: "r1", identityStatus: "resolved" },
      { eventId: "blue-event", type: "detected", sourceAgentId: "b1", secret: "blue-secret" },
    ];
    raw.targets.push({ targetId: "r1", sourceAgentId: "r1", identityStatus: "resolved", targetName: "Friendly FT-7" });
    const registry = new FactionRegistry(definitions);
    registry.refresh(raw.platforms);
    const upstream = gateway();
    upstream.getSnapshot.mockResolvedValue(raw);
    upstream.getExecutorCatalog = vi.fn(async () => catalog());
    upstream.getExecutorContract = vi.fn(async (id: string) => contract(id.replace("move-", "")));
    const scoped = new LegacyFactionGateway(upstream, registry, scope, async () => raw);
    return { raw, registry, upstream, scoped };
  }

  it("passes only own platforms, observations and events into the original loop", async () => {
    const { scoped, raw } = setup();
    const view = await scoped.getSnapshot({ recordSig: scope.recordSig });
    expect(view.platforms.map(p => p.agentId)).toEqual(["r1"]);
    expect(view.platforms[0].runtimeActions).toBeDefined();
    expect(view.targets.map(t => t.targetId)).toEqual(["seen"]);
    expect(view.recentEvents.map(e => e.eventId)).toEqual(["red-event"]);
    expect(JSON.stringify(view)).not.toContain("blue-secret");
    expect(JSON.stringify(view)).not.toContain("hidden");
    expect(JSON.stringify(view)).not.toContain("secretTruth");
    raw.platforms[1].secretPlan = "another-blue-secret";
    expect((await scoped.getSnapshot({ recordSig: scope.recordSig })).snapshotHash).toBe(view.snapshotHash);
    const executors = await scoped.getExecutorCatalog();
    expect(executors.executors?.map(e => e.agentId)).toEqual(["r1"]);
  });

  it("rejects opposite-side command and runtime tuning before transport", async () => {
    const { scoped, upstream } = setup();
    await expect(scoped.getExecutorContract("move-b1")).rejects.toThrow("CROSS_FACTION_CONTROL_DENIED");
    await expect(scoped.configureAgentRuntime({ agentId: "b1", ncycles: 5 })).rejects.toThrow("CROSS_FACTION_CONTROL_DENIED");
    await expect(scoped.submitAgentCommand({ commandId: "bad", executorId: "move-b1", agentId: "b1", params: {}, dryRun: false })).rejects.toThrow("CROSS_FACTION_CONTROL_DENIED");
    expect(upstream.submitAgentCommand).not.toHaveBeenCalled();
  });

  it("admits a visible targetId for the target-resolved LaViC launch action", async () => {
    const { scoped, upstream } = setup();
    const launchContract = {
      ...contract("r1"),
      contractId: "contract-r1-launch",
      executorId: "exec.agent.r1.wTWpSCUl",
      name: "launch",
      actionKeyword: "wTWpSCUl",
      entityReferences: [],
    };
    upstream.getExecutorContract.mockResolvedValue(launchContract);
    const commandTemplate = {
      commandId: "launch-visible-target",
      taskGoalId: "strike-seen",
      executorId: launchContract.executorId,
      contractId: launchContract.contractId,
      agentId: "r1",
      params: { targetId: "seen", LaunchWpk: "route0" },
      dryRun: false,
    };
    const validateAgentCommand = vi.fn(async (command: typeof commandTemplate) => ({
      valid: true,
      commandId: command.commandId,
      contractId: launchContract.contractId,
      normalizedParams: {
        ...command.params,
        Location: ["1", "1", "0", "0", "1"],
      },
      orderedParams: [["1", "1", "0", "0", "1"], command.params.targetId],
      dispatchPlan: { adapter: "AgentDirectAdapter" as const, engineEndpoint: "/AgentCommand" },
      errors: [],
    }));
    Object.assign(upstream, { validateAgentCommand });
    const command = commandTemplate;

    await expect(scoped.validateAgentCommand(command)).resolves.toMatchObject({
      valid: true,
      normalizedParams: { targetId: "seen", Location: ["1", "1", "0", "0", "1"] },
    });
    expect(validateAgentCommand).toHaveBeenCalledWith(command, undefined);

    await expect(scoped.validateAgentCommand({
      ...command,
      commandId: "launch-hidden-target",
      params: { targetId: "hidden", LaunchWpk: "route0" },
    })).rejects.toThrow("ENTITY_NOT_VISIBLE");
    expect(validateAgentCommand).toHaveBeenCalledTimes(1);
  });

  it("filters shared WS events by source, failing closed on unknown source", async () => {
    const { scoped, upstream } = setup();
    const received: Array<{ eventId: string; payload: Record<string, unknown> }> = [];
    scoped.subscribeEvents({ recordSig: scope.recordSig, onEvent: event => received.push(event) });
    const onEvent = (upstream.subscribeEvents.mock.calls as unknown as Array<[{ onEvent: (event: any) => void }]>)[0]![0].onEvent;
    for (const [eventId, sourceAgentId, targetId] of [
      ["red", "r1", "b1"],
      ["friendly", "r1", "r1"],
      ["blue", "b1", "b1"],
      ["unknown", "", "b1"],
    ]) {
      onEvent({ eventId, recordSig: scope.recordSig, type: "detection", source: { subsystem: "engine" }, payload: {
        sourceAgentId, targetId, eventSequence: 7,
        targetName: "Blue Radar", targetRole: "fire_control_radar",
        semanticTags: ["BLUE", "PATRIOT_RADAR"], identityStatus: "resolved",
        identitySource: "observed_instance_metadata", secretTruth: "never-exposed",
        ewSuppressed: true, radarScanState: "sleep",
        suppressionSourceAgentId: "r1", effectState: "scan_inactive",
        effectSourceAgentId: "r1", effectReason: "electronic_suppression",
        effect: "scan_inactive", engineStatus: "running",
        position: { lon: 1, lat: 2, hidden: "never-exposed" },
      } });
    }
    expect(received.map(event => event.eventId)).toEqual(["red"]);
    expect(received[0]?.payload).toMatchObject({
      targetId: "b1", eventSequence: 7, targetRole: "fire_control_radar",
      identityStatus: "resolved", affiliation: "opposing",
      semanticTags: ["BLUE", "PATRIOT_RADAR"],
      ewSuppressed: true, radarScanState: "sleep",
      suppressionSourceAgentId: "r1", effectState: "scan_inactive",
      effectSourceAgentId: "r1", effectReason: "electronic_suppression",
      effect: "scan_inactive", engineStatus: "running",
    });
    expect(JSON.stringify(received)).not.toContain("never-exposed");
  });

  it("keeps terminal target affiliation after the engine removes it from active ownership", () => {
    const { raw, registry, upstream, scoped } = setup();
    registry.refresh(raw.platforms.filter((platform) => platform.agentId !== "b1"));
    const received: Array<{ eventId: string; payload: Record<string, unknown> }> = [];
    scoped.subscribeEvents({ recordSig: scope.recordSig, onEvent: event => received.push(event) });
    const onEvent = (upstream.subscribeEvents.mock.calls as unknown as Array<[{ onEvent: (event: any) => void }]>)[0]![0].onEvent;
    onEvent({
      eventId: "destroyed-b1",
      recordSig: scope.recordSig,
      type: "target_destroyed",
      source: { subsystem: "v1-agent-runtime-state" },
      payload: {
        sourceAgentId: "r1",
        targetId: "b1",
        identityStatus: "resolved",
        effectState: "destroyed",
        effectReason: "physical_hit",
      },
    });
    expect(received[0]?.payload).toMatchObject({
      targetId: "b1",
      affiliation: "opposing",
      effectState: "destroyed",
      effectReason: "physical_hit",
    });
  });
});
