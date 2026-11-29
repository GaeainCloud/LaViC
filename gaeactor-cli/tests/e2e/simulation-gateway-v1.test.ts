import http from "node:http";
import os from "node:os";
import path from "node:path";
import { afterEach, describe, expect, it } from "vitest";

import { buildApp } from "../../src/app.js";

describe("SimulationGateway v1", () => {
  const close: Array<() => Promise<void>> = [];
  afterEach(async () => { while (close.length) await close.pop()?.(); });

  it("serves an engine-authoritative active flow without legacy dispatch", async () => {
    const captured: Array<{ url: string; authorization?: string; body: Record<string, unknown> }> = [];
    const contract = {
      contractId: "contract.move.v1", contractDigest: "sha256:move", contractVersion: 1,
      executorId: "exec.move", name: "Move", agentId: "actor-1", actionKeyword: "MOVE", runtimeSafe: true,
      dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
      invocation: { kind: "repeatable", idempotency: "stable_command_id", concurrency: "exclusive_per_agent", cooldownMs: 0,
        maxInvocations: null, requiresCompletionBeforeNext: false,
        retryPolicy: { agentMayRetry: true, retryRequiresNewCommandId: false } },
      paramSchema: { type: "object", additionalProperties: false, required: ["speed"], properties: { speed: { type: "number" } } },
      paramMapping: { orderedParams: ["speed"] }, resourceBinding: { scope: "agent", resourceIds: ["agent:actor-1"], lockPolicy: "exclusive" },
      preconditions: [], effects: [], successCriteria: {}, riskLevel: "low", requiresApproval: false, source: { type: "engine" },
    };
    const engine = http.createServer((request, response) => {
      let text = ""; request.on("data", (chunk) => { text += chunk; }); request.on("end", () => {
        const body = text ? JSON.parse(text) as Record<string, unknown> : {};
        captured.push({ url: request.url ?? "", authorization: request.headers.authorization, body });
        response.setHeader("content-type", "application/json");
        if (request.url === "/RuntimeCapabilities") return response.end(JSON.stringify({ data: {
          engineBootId: "engine-1", recordSig: "record-1", battleRunId: "run-1", battleValid: true, simulationTime: 42,
          strictLiveObservation: true, factionGuard: true, controllerEpoch: true, atomicCommandReservation: true,
          persistentCommands: true, authoritativeStatus: true, retireIfAbsent: true, eventReplay: true, settleOrEquivalent: true,
        } }));
        if (request.url === "/RuntimeControl") {
          const control = body.data as Record<string, unknown> | undefined;
          if (control?.op === "retire_if_absent") return response.end(JSON.stringify({ data: { retired: true } }));
          if (control?.op === "settle") return response.end(JSON.stringify({ data: { resolved: true } }));
          return response.end(JSON.stringify({ data: { controllerEpoch: 3,
            credential: "side-credential-000000000000", runtimeSessionId: "session-1", battleRunId: "run-1", bindings: {} } }));
        }
        if (request.url === "/AgentLoadedInstances") return response.end(JSON.stringify({ agentsId: ["actor-1", "hidden-blue"], patternAgents: [
          { agentId: "actor-1", iffcode: "red" }, { agentId: "hidden-blue", iffcode: "blue" },
        ] }));
        if (request.url === "/AgentLoadedInfos") return response.end(JSON.stringify({ loadedagents: [] }));
        if (request.url === "/AgentRuntimeState") return response.end(JSON.stringify({ agents: [
          { agentId: "actor-1", position: { lon: 1, lat: 2, alt: 3 } },
          { agentId: "hidden-blue", position: { lon: 4, lat: 5, alt: 6 } },
        ] }));
        if (request.url === "/RuntimeObservation") return response.end(JSON.stringify({ data: {
          factionId: "red", ownedAgentIds: ["actor-1"], visibleEntityIds: ["actor-1"],
          agents: [{ agentId: "actor-1", iffcode: "red", position: { lon: 1, lat: 2, alt: 3 }, entityRevision: "rev-1" }],
          simulationTime: 42, engineBootId: "engine-1", battleRunId: "run-1",
        } }));
        if (request.url?.startsWith("/AgentExecutors?")) return response.end(JSON.stringify({ catalogVersion: "1", etag: "1", view: "flat",
          executors: [{ executorId: "exec.move", name: "Move", agentId: "actor-1", actionKeyword: "MOVE",
            availability: { available: true, reason: null }, invocationKind: "repeatable", riskLevel: "low",
            contractRef: "contract.move.v1", contractDigest: "sha256:move", runtimeSafe: true }] }));
        if (request.url === "/AgentExecutors/exec.move/contract") return response.end(JSON.stringify(contract));
        if (request.url === "/AgentCommand/validate") return response.end(JSON.stringify({ valid: true, commandId: "cmd-1",
          contractId: "contract.move.v1", contractDigest: "sha256:move", normalizedParams: { speed: 5 }, orderedParams: [5],
          dispatchPlan: { adapter: "AgentDirectAdapter", engineEndpoint: "/AgentCommand" }, errors: [] }));
        if (request.url === "/AgentCommand" && request.method === "POST") return response.end(JSON.stringify({ accepted: true,
          commandId: "cmd-1", executorId: "exec.move", state: "dynamics_accepted", errors: [] }));
        if (request.url === "/AgentCommand/cmd-1") return response.end(JSON.stringify({ accepted: true,
          commandId: "cmd-1", executorId: "exec.move", state: "running", errors: [] }));
        if (request.url === "/AgentCommand/cmd-1/events") return response.end(JSON.stringify({ events: [] }));
        if (request.url?.startsWith("/RuntimeEvents?")) return response.end(JSON.stringify({ data: { events: [], nextCursor: "0", simulationTime: 42,
          engineBootId: "engine-1" } }));
        response.writeHead(404); response.end(JSON.stringify({ code: "not_found" }));
      });
    });
    await new Promise<void>((resolve) => engine.listen(0, "127.0.0.1", () => resolve()));
    close.push(() => new Promise<void>((resolve) => engine.close(() => resolve())));
    const address = engine.address(); if (!address || typeof address === "string") throw new Error("listen failed");
    const { app } = buildApp({ host: "127.0.0.1", port: 0, logLevel: "silent",
      auditFilePath: path.join(os.tmpdir(), `gateway-v1-${process.pid}.ndjson`), envSocketPath: "/tmp/not-used",
      envRequestTimeoutMs: 100, hubBaseUrl: `http://127.0.0.1:${address.port}`, hubTimeoutMs: 1000,
      coreTimeoutMs: 100, simulationGatewayContextSecret: "persistent-test-context-secret-32chars" });
    close.push(async () => { await app.close(); });

    const handshake = (await app.inject({ url: "/v1/handshake?versions=1.0" })).json();
    expect(handshake.readyForActive).toBe(true);
    const bind = (await app.inject({ method: "POST", url: "/v1/runs/run-1/bind", headers: { authorization: "Bearer admin" }, payload: {
      protocolVersion: "1.0", sideId: "red", runFingerprint: "record-1", mode: "active", factions: [{ factionId: "red" }], traceId: "t-bind",
    } })).json();
    expect(bind.engineInstanceId).toBe("engine-1");
    const observation = (await app.inject({ url: "/v1/runs/run-1/observation?sideId=red&runFingerprint=record-1&maxAgeMs=5000",
      headers: { authorization: "Bearer side-token" } })).json();
    expect(observation.observedAtSimTime).toBe(42);
    expect(observation.contextRef).toContain(".");
    expect(observation.observation.platforms.map((item: Record<string, unknown>) => item.agentId)).toEqual(["actor-1"]);
    expect(observation.observation.commandAcks).toEqual([]);
    expect(captured.find((entry) => entry.url === "/RuntimeObservation")?.authorization).toBe("Bearer side-token");
    const command = {
      protocolVersion: "1.0", sideId: "red", commandId: "cmd-1", engineInstanceId: "engine-1",
      observationVersion: observation.observationVersion, controllerEpoch: 3, contextRef: observation.contextRef,
      actorId: "actor-1", actionId: "exec.move", contractId: "contract.move.v1", contractDigest: "sha256:move", params: { speed: 5 },
      runFingerprint: "record-1", controllerSessionId: "session-1", missionGoalId: "mission-1",
      taskGoalId: "task-1", taskGoalRevision: 2, invocationId: "invocation-1", ownershipRevision: "owners-1",
      expectedEntityRevisions: { "actor-1": "rev-1" }, validUntilWallTime: new Date(Date.now() + 60_000).toISOString(),
      deadlineSimTime: 50, traceId: "t-command",
    };
    const submitted = (await app.inject({ method: "POST", url: "/v1/runs/run-1/commands",
      headers: { authorization: "Bearer side-token" }, payload: command })).json();
    expect(submitted.authoritative).toBe(true);
    const engineSubmit = captured.find((entry) => entry.url === "/AgentCommand" && entry.body.commandId === "cmd-1");
    expect(engineSubmit?.authorization).toBe("Bearer side-token");
    expect((engineSubmit?.body.runtimeContext as Record<string, unknown>)?.factionId).toBe("red");
    expect((engineSubmit?.body.runtimeContext as Record<string, unknown>)?.runtimeSessionId).toBe("session-1");
    expect((engineSubmit?.body.runtimeContext as Record<string, unknown>)?.missionGoalId).toBe("mission-1");
    expect((engineSubmit?.body.runtimeContext as Record<string, unknown>)?.ownershipRevision).toBe("owners-1");
    const { engineInstanceId: _engineInstanceId, observationVersion: _observationVersion,
      contextRef: _contextRef, deadlineSimTime: _deadlineSimTime, ...portableCommand } = command;
    const retired = (await app.inject({ method: "POST", url: "/v1/runs/run-1/commands/cmd-1/retire-if-absent",
      headers: { authorization: "Bearer side-token" }, payload: { protocolVersion: "1.0", sideId: "red",
        controllerEpoch: 3, traceId: "t-retire", command: portableCommand } })).json();
    expect(retired.retired).toBe(true);
    const engineRetire = captured.find((entry) => entry.url === "/RuntimeControl" &&
      (entry.body.data as Record<string, unknown> | undefined)?.op === "retire_if_absent");
    const retiredNative = ((engineRetire?.body.data as Record<string, unknown>)?.command as Record<string, unknown>);
    expect(engineRetire?.authorization).toBe("Bearer side-token");
    expect(retiredNative).toEqual(engineSubmit?.body);
    const settled = (await app.inject({ method: "POST", url: "/v1/runs/run-1/commands/cmd-1/settle",
      headers: { authorization: "Bearer side-token" }, payload: { protocolVersion: "1.0", sideId: "red",
        controllerEpoch: 3, traceId: "t-settle", evidenceRefs: ["effect:1"] } })).json();
    expect(settled.resolved).toBe(true);
    expect(captured.some((entry) => entry.url === "/RuntimeControl" &&
      (entry.body.data as Record<string, unknown> | undefined)?.op === "settle")).toBe(true);
    expect(captured.some((entry) => entry.url === "/PoiCmd")).toBe(false);
  });
});
