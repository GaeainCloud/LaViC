import http from "node:http";
import { afterEach, describe, expect, it } from "vitest";

import { SimulationGatewayClient } from "../../src/control-plane/simulation-gateway.js";

describe("SimulationGatewayClient", () => {
  const servers: http.Server[] = [];
  afterEach(async () => Promise.all(servers.splice(0).map((server) => new Promise<void>((resolve) => server.close(() => resolve())))));

  it("negotiates v1 and fails active capabilities closed", async () => {
    const paths: string[] = [];
    const server = http.createServer((request, response) => {
      paths.push(request.url ?? "");
      response.setHeader("content-type", "application/json");
      if (request.url?.startsWith("/v1/handshake")) return response.end(JSON.stringify({
        protocolVersion: "1.0", engineInstanceId: "engine-1", engineRunId: "run-1", runFingerprint: "record-1",
        battleValid: true, simulationTime: 12,
        capabilities: {
          strictLiveObservation: { supported: true }, factionGuard: { supported: true }, controllerEpoch: { supported: true },
          atomicReservation: { supported: true }, durableCommands: { supported: true }, authoritativeStatus: { supported: true },
          retireIfAbsent: { supported: false }, eventReplay: { supported: true }, settleOrEquivalent: { supported: true },
        },
      }));
      if (request.url === "/v1/health/live") return response.end(JSON.stringify({ live: true }));
      response.writeHead(404); response.end(JSON.stringify({ code: "COMMAND_NOT_FOUND", message: "missing" }));
    });
    servers.push(server);
    await new Promise<void>((resolve) => server.listen(0, "127.0.0.1", () => resolve()));
    const address = server.address(); if (!address || typeof address === "string") throw new Error("listen failed");
    const client = new SimulationGatewayClient({ baseUrl: `http://127.0.0.1:${address.port}`, requestTimeoutMs: 1000, reconnectDelayMs: 10, mode: "v1" });

    expect(await client.healthCheck()).toEqual({ ok: true });
    const capabilities = await client.getRuntimeCapabilities();
    expect(capabilities.engineBootId).toBe("engine-1");
    expect(capabilities.persistentCommands).toBe(false);
    expect(paths.some((path) => path.startsWith("/v1/handshake?versions=1.0"))).toBe(true);
  });

  it("preserves command-not-found as reconciliation evidence", async () => {
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.method === "POST" && request.url === "/v1/runs/run-1/control/inspect") {
        return response.end(JSON.stringify({ bindings: {} }));
      }
      response.writeHead(404); response.end(JSON.stringify({ code: "COMMAND_NOT_FOUND", message: "engine has no record",
        retryable: false, nextStep: "retire-if-absent", traceId: "trace-1", commandId: "cmd-1" }));
    });
    servers.push(server);
    await new Promise<void>((resolve) => server.listen(0, "127.0.0.1", () => resolve()));
    const address = server.address(); if (!address || typeof address === "string") throw new Error("listen failed");
    const client = new SimulationGatewayClient({ baseUrl: `http://127.0.0.1:${address.port}`, requestTimeoutMs: 1000, reconnectDelayMs: 10 });
    await client.runtimeControl({ op: "inspect", battleRunId: "run-1" }, "credential");

    const status = await client.getAgentCommandStatus("cmd-1", "credential");
    expect(status.accepted).toBe(false);
    expect(status.errors[0]?.code).toBe("command_not_found");
  });
});
