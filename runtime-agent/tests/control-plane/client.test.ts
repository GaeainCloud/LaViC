import http from "node:http";

import { afterEach, describe, expect, it } from "vitest";
import WebSocket, { WebSocketServer } from "ws";

import { ControlPlaneClient } from "../../src/control-plane/client.js";
import { executorContractSchema } from "../../src/control-plane/agent-command.js";

describe("ControlPlaneClient", () => {
  const servers: http.Server[] = [];

  afterEach(async () => {
    await Promise.all(
      servers.map(
        (server) =>
          new Promise<void>((resolve, reject) => {
            server.close((error) => {
              if (error) {
                reject(error);
                return;
              }
              resolve();
            });
          }),
      ),
    );
    servers.length = 0;
  });

  it("accepts null dynamics fields for legacy PoiCmd bridge contracts", () => {
    const contract = executorContractSchema.parse({
      contractId: "contract.legacy.launch.v1",
      contractVersion: 1,
      executorId: "exec.legacy.launch",
      name: "Legacy launch",
      actionKeyword: "wTWpSCUl",
      dynKeyword: null,
      dynMode: null,
      dispatch: {
        kind: "legacy_poi_cmd",
        directCapable: false,
        legacyFallback: true,
      },
      invocation: {
        kind: "one_shot",
        idempotency: "non_idempotent",
        concurrency: "exclusive_per_agent",
        retryPolicy: {
          agentMayRetry: false,
          retryRequiresNewCommandId: true,
        },
      },
      paramSchema: {},
      paramMapping: { orderedParams: [] },
      riskLevel: "high",
      requiresApproval: true,
    });

    expect(contract.dynKeyword).toBeNull();
    expect(contract.dynMode).toBeNull();
    expect(contract.dispatch.kind).toBe("legacy_poi_cmd");
  });

  it("calls runtime HTTP endpoints and consumes the WS event stream", async () => {
    const wss = new WebSocketServer({ noServer: true });
    const server = http.createServer((request, response) => {
      if (!request.url) {
        response.statusCode = 404;
        response.end();
        return;
      }

      if (request.url.startsWith("/runtime/capabilities")) {
        response.setHeader("content-type", "application/json");
        response.end(JSON.stringify({ runtime: { snapshot: true } }));
        return;
      }
      if (request.url.startsWith("/runtime/schema/commands/")) {
        response.setHeader("content-type", "application/json");
        response.end(JSON.stringify({ name: "environment.query.overview", supported: true }));
        return;
      }
      if (request.url.startsWith("/runtime/snapshot")) {
        response.setHeader("content-type", "application/json");
        response.end(
          JSON.stringify({
            recordSig: "sr_test",
            sessionId: "cli_s_1",
            schemaVersion: "v1",
            snapshotRef: "snap_1",
            tickTime: Date.now() / 1000,
            simTime: 1,
            stepFreq: 1,
            platforms: [],
            tracks: [],
            targets: [],
            formations: [],
            resourceState: [],
            recentEvents: [],
            commandAcks: [],
            health: {
              gaeactor: "ready",
              envSocket: true,
            },
          }),
        );
        return;
      }
      if (request.method === "POST" && request.url === "/runtime/dispatch/batch") {
        let body = "";
        request.on("data", (chunk) => {
          body += chunk.toString();
        });
        request.on("end", () => {
          const parsed = JSON.parse(body) as { recordSig: string; tickId: number; commands: Array<{ commandId: string }> };
          response.setHeader("content-type", "application/json");
          response.end(
            JSON.stringify({
              recordSig: parsed.recordSig,
              tickId: parsed.tickId,
              results: parsed.commands.map((command) => ({
                commandId: command.commandId,
                status: "APPLIED",
                handledBy: "env.ipc",
                policy: { allowed: true },
                errors: [],
              })),
            }),
          );
        });
        return;
      }
      if (request.method === "POST" && request.url === "/runtime/audit/tick") {
        response.setHeader("content-type", "application/json");
        response.end(JSON.stringify({ status: "stored" }));
        return;
      }

      response.statusCode = 404;
      response.end();
    });

    server.on("upgrade", (request, socket, head) => {
      if (request.url !== "/runtime/events/sr_test") {
        socket.destroy();
        return;
      }

      wss.handleUpgrade(request, socket, head, (ws) => {
        ws.send(
          JSON.stringify({
            eventId: "evt_1",
            type: "command_ack",
            recordSig: "sr_test",
            source: {
              subsystem: "mock-control-plane",
            },
            payload: {
              commandId: "cmd_1",
            },
          }),
        );
      });
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected a TCP address");
    }

    const client = new ControlPlaneClient({
      baseUrl: `http://127.0.0.1:${address.port}`,
      requestTimeoutMs: 1000,
      reconnectDelayMs: 250,
    });

    const events: Array<{ eventId: string }> = [];
    const eventPromise = new Promise<void>((resolve) => {
      const subscription = client.subscribeEvents({
        recordSig: "sr_test",
        onEvent: (event) => {
          events.push({ eventId: event.eventId });
          subscription.close();
          resolve();
        },
      });
    });

    const capabilities = await client.getCapabilities();
    const schema = await client.getCommandSchema("environment.query.overview");
    const snapshot = await client.getSnapshot({ recordSig: "sr_test" });
    const dispatch = await client.dispatchBatch({
      recordSig: "sr_test",
      sessionId: "cli_s_1",
      tickId: 1,
      planId: "plan_1",
      commands: [
        {
          commandId: "cmd_1",
          actor: {
            actorId: "tester",
            actorType: "agent",
            roles: ["state"],
            scopes: ["environment.read"],
            sourceAdapter: "runtime-agent",
          },
          name: "environment.query.overview",
          version: "v1",
          execution: {
            dryRun: false,
            idempotencyKey: "key_1",
            priority: "normal",
          },
          payload: {},
        },
      ],
    });
    const audit = await client.auditTick({
      recordSig: "sr_test",
      sessionId: "cli_s_1",
      tickId: 1,
      proposals: [],
      reviewDecision: {},
      dispatchResult: {},
      commandResults: [],
      controlPlaneTrace: {
        backend: "mock",
      },
    });
    await eventPromise;

    expect(capabilities.runtime).toEqual({ snapshot: true });
    expect(schema.supported).toBe(true);
    expect(snapshot.recordSig).toBe("sr_test");
    expect(dispatch.results[0]?.status).toBe("APPLIED");
    expect(audit.status).toBe("stored");
    expect(events).toEqual([{ eventId: "evt_1" }]);
  });

  it("calls GAEA-823 executor catalog and AgentCommand endpoints", async () => {
    const requests: Array<{ method?: string; url?: string; body: Record<string, unknown> }> = [];
    const server = http.createServer((request, response) => {
      if (!request.url) {
        response.statusCode = 404;
        response.end();
        return;
      }

      const sendJson = (payload: unknown, statusCode = 200) => {
        response.statusCode = statusCode;
        response.setHeader("content-type", "application/json");
        response.end(JSON.stringify(payload));
      };

      if (request.method === "GET" && request.url.startsWith("/executors?")) {
        sendJson({
          catalogVersion: "test-catalog-v1",
          etag: "etag-test-001",
          view: "flat",
          executors: [
            {
              executorId: "exec.uavctbr.point_flight",
              name: "Point flight",
              agentId: "10001",
              agentType: "UAVCTBR",
              actionKeyword: "uavctbr_point_flight",
              availability: { available: true, reason: null },
              invocationKind: "repeatable",
              riskLevel: "medium",
              contractRef: "contract.uavctbr.point_flight.v1",
            },
          ],
        });
        return;
      }

      if (request.method === "GET" && request.url === "/executors/exec.uavctbr.point_flight/contract") {
        sendJson({
          contractId: "contract.uavctbr.point_flight.v1",
          contractVersion: 1,
          executorId: "exec.uavctbr.point_flight",
          name: "Point flight",
          actionKeyword: "uavctbr_point_flight",
          dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
          invocation: {
            kind: "repeatable",
            idempotency: "replace_latest",
            concurrency: "exclusive_per_agent",
            retryPolicy: {
              agentMayRetry: true,
              retryRequiresNewCommandId: false,
            },
          },
          paramSchema: {},
          paramMapping: { orderedParams: ["point_lon", "point_lat", "point_hgt"] },
          resourceBinding: { scope: "agent", resourceIds: ["agent:10001"] },
          preconditions: [],
          effects: [],
          successCriteria: {},
          riskLevel: "medium",
          requiresApproval: false,
          source: {},
        });
        return;
      }

      if (
        (request.method === "POST" && request.url === "/commands/validate") ||
        (request.method === "POST" && request.url === "/commands")
      ) {
        let body = "";
        request.on("data", (chunk) => {
          body += chunk.toString();
        });
        request.on("end", () => {
          const parsed = JSON.parse(body) as Record<string, unknown>;
          requests.push({ method: request.method, url: request.url, body: parsed });
          if (request.url === "/commands/validate") {
            sendJson({
              valid: true,
              commandId: parsed.commandId,
              contractId: "contract.uavctbr.point_flight.v1",
              normalizedParams: parsed.params,
              orderedParams: [120.1, 30.2, 80],
              dispatchPlan: {
                adapter: "AgentDirectAdapter",
                engineEndpoint: "/AgentCommand",
              },
              errors: [],
            });
            return;
          }
          sendJson({
            accepted: true,
            commandId: parsed.commandId,
            taskGoalId: parsed.taskGoalId,
            executorId: parsed.executorId,
            contractId: "contract.uavctbr.point_flight.v1",
            state: "dynamics_accepted",
            normalizedParams: parsed.params,
            orderedParams: [120.1, 30.2, 80],
            dispatchPlan: {
              adapter: "AgentDirectAdapter",
              engineEndpoint: "/AgentCommand",
            },
            errors: [],
          });
        });
        return;
      }

      if (request.method === "GET" && request.url === "/commands/cmd-001") {
        sendJson({
          accepted: true,
          commandId: "cmd-001",
          taskGoalId: "tg-001",
          executorId: "exec.uavctbr.point_flight",
          contractId: "contract.uavctbr.point_flight.v1",
          state: "dynamics_accepted",
          errors: [],
        });
        return;
      }

      if (request.method === "GET" && request.url === "/commands/cmd-001/events") {
        sendJson({
          commandId: "cmd-001",
          events: [
            {
              commandId: "cmd-001",
              taskGoalId: "tg-001",
              state: "dynamics_accepted",
              timestamp: "2026-08-10T00:00:00.000Z",
            },
          ],
        });
        return;
      }

      response.statusCode = 404;
      response.end();
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected a TCP address");
    }

    const client = new ControlPlaneClient({
      baseUrl: `http://127.0.0.1:${address.port}`,
      requestTimeoutMs: 1000,
      reconnectDelayMs: 250,
    });

    const command = {
      commandId: "cmd-001",
      taskGoalId: "tg-001",
      executorId: "exec.uavctbr.point_flight",
      contractId: "contract.uavctbr.point_flight.v1",
      params: {
        point_lon: 120.1,
        point_lat: 30.2,
        point_hgt: 80,
      },
      dryRun: false,
    };

    const catalog = await client.getExecutorCatalog({ scope: "available", view: "flat" });
    const contract = await client.getExecutorContract("exec.uavctbr.point_flight");
    const validation = await client.validateAgentCommand(command);
    const submitted = await client.submitAgentCommand(command);
    const status = await client.getAgentCommandStatus("cmd-001");
    const events = await client.getAgentCommandEvents("cmd-001");

    expect(catalog.executors?.[0]?.contractRef).toBe("contract.uavctbr.point_flight.v1");
    expect(contract.dispatch.kind).toBe("direct");
    expect(validation.valid).toBe(true);
    expect(validation.orderedParams).toEqual([120.1, 30.2, 80]);
    expect(submitted.state).toBe("dynamics_accepted");
    expect(status.accepted).toBe(true);
    expect(events).toEqual([
      expect.objectContaining({
        commandId: "cmd-001",
        state: "dynamics_accepted",
      }),
    ]);
    expect(requests.map((request) => request.url)).toEqual([
      "/commands/validate",
      "/commands",
    ]);
  });
});
