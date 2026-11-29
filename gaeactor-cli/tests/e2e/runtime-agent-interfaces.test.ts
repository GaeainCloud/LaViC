import fs from "node:fs";
import http from "node:http";
import net from "node:net";
import os from "node:os";
import path from "node:path";

import { afterEach, describe, expect, it } from "vitest";
import WebSocket, { type RawData } from "ws";

import { buildApp } from "../../src/app.js";

function startFakeEnvService(socketPath: string) {
  try {
    fs.unlinkSync(socketPath);
  } catch {}

  const server = net.createServer((connection) => {
    connection.on("data", (chunk) => {
      for (const line of chunk.toString("utf8").trim().split("\n")) {
        if (!line) {
          continue;
        }

        const message = JSON.parse(line) as {
          id: string;
          method: string;
        };

        const result =
          message.method === "getOverview"
            ? {
                ok: true,
                weatherCustomAreaCount: 1,
                buildingFeatureCount: 0,
                buildingAreaCount: 0,
              }
            : { ok: true };

        connection.write(
          `${JSON.stringify({
            id: message.id,
            result,
          })}\n`,
        );
      }
    });
  });

  return new Promise<net.Server>((resolve, reject) => {
    server.once("error", reject);
    server.listen(socketPath, () => resolve(server));
  });
}

function startFakeHubServer(options?: {
  handleRequest?: (input: {
    method?: string;
    url?: string;
    body: Record<string, unknown>;
  }) => { statusCode?: number; body?: unknown } | undefined;
}) {
  let lastRequest:
    | {
        method?: string;
        url?: string;
        body: Record<string, unknown>;
      }
    | undefined;

  const server = http.createServer((request, response) => {
    let body = "";
    request.setEncoding("utf8");
    request.on("data", (chunk) => {
      body += chunk;
    });
    request.on("end", () => {
      lastRequest = {
        method: request.method,
        url: request.url,
        body: body ? (JSON.parse(body) as Record<string, unknown>) : {},
      };
      const customResponse = options?.handleRequest?.(lastRequest);
      if (customResponse) {
        response.writeHead(customResponse.statusCode ?? 200, {
          "content-type": "application/json",
        });
        response.end(JSON.stringify(customResponse.body ?? {}));
        return;
      }
      response.writeHead(200, { "content-type": "application/json" });
      response.end(JSON.stringify({ ok: true, echo: lastRequest?.body ?? {} }));
    });
  });

  return {
    listen() {
      return new Promise<{ server: http.Server; port: number }>((resolve, reject) => {
        server.once("error", reject);
        server.listen(0, "127.0.0.1", () => {
          const address = server.address();
          if (!address || typeof address === "string") {
            reject(new Error("failed to bind fake hub server"));
            return;
          }
          resolve({ server, port: address.port });
        });
      });
    },
    getLastRequest() {
      return lastRequest;
    },
  };
}

function startFakeCoreServer() {
  const requests: Array<{
    method?: string;
    url?: string;
    body: Record<string, unknown>;
  }> = [];

  const server = http.createServer((request, response) => {
    let body = "";
    request.setEncoding("utf8");
    request.on("data", (chunk) => {
      body += chunk;
    });
    request.on("end", () => {
      const currentRequest = {
        method: request.method,
        url: request.url,
        body: body ? (JSON.parse(body) as Record<string, unknown>) : {},
      };
      requests.push(currentRequest);

      let payload: unknown = { code: 200, message: "", data: {}, success: true };
      if (request.url === "/SensingAgentQueryRunning") {
        payload = {
          code: 200,
          message: "",
          data: JSON.stringify({
            sensingInfos: [
              {
                modsigaids: [
                  {
                    aidinfos: [
                      {
                        agnt_aid: "232536331249811458",
                        agnt_bid: "232536331249811457",
                        aidname: "blue-bunker-01",
                        aidtype: "bunker",
                        handleagentsId: ["232536331249811459"],
                        alon: 120.29028593485106,
                        alat: 23.271775093915934,
                        ahgt: 0,
                        blon: 119.88,
                        blat: 23.18,
                        bhgt: 5000,
                        distab: 71234.5,
                      },
                    ],
                  },
                ],
              },
            ],
          }),
          success: true,
        };
      } else if (request.url === "/TargetAgentQueryRunning") {
        payload = {
          code: 200,
          message: "",
          data: JSON.stringify({
            targetInfos: [
              {
                targetId: "232536331249811458",
                targetmodsighandles: [
                  {
                    modsighandle: {
                      handling_agnt_ids_hash_key: "handle-001",
                      iffcode: "red",
                      biffcode: "blue",
                    },
                  },
                ],
              },
            ],
          }),
          success: true,
        };
      } else if (request.url === "/setHandleAgents") {
        payload = {
          code: 200,
          message: "",
          data: { ok: true },
          success: true,
        };
      }

      response.writeHead(200, { "content-type": "application/json" });
      response.end(JSON.stringify(payload));
    });
  });

  return {
    listen() {
      return new Promise<{ server: http.Server; port: number }>((resolve, reject) => {
        server.once("error", reject);
        server.listen(0, "127.0.0.1", () => {
          const address = server.address();
          if (!address || typeof address === "string") {
            reject(new Error("failed to bind fake core server"));
            return;
          }
          resolve({ server, port: address.port });
        });
      });
    },
    getRequests() {
      return requests;
    },
  };
}

const cleanup: Array<() => Promise<void> | void> = [];

afterEach(async () => {
  while (cleanup.length > 0) {
    await cleanup.pop()?.();
  }
});

describe("runtime-agent interfaces", () => {
  it("supports schema lookup, batch dispatch, snapshot, audit, and ws events", async () => {
    const socketPath = path.join(
      os.tmpdir(),
      `gaeactor-cli-runtime-${process.pid}-${Date.now()}.sock`,
    );
    const auditFilePath = path.join(
      os.tmpdir(),
      `gaeactor-cli-runtime-audit-${process.pid}-${Date.now()}.ndjson`,
    );

    const fakeEnvServer = await startFakeEnvService(socketPath);
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeEnvServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );
    cleanup.push(() => {
      try {
        fs.unlinkSync(socketPath);
      } catch {}
      try {
        fs.unlinkSync(auditFilePath);
      } catch {}
      try {
        fs.unlinkSync(path.join(path.dirname(auditFilePath), "runtime-ticks.ndjson"));
      } catch {}
    });

    const { app } = buildApp({
      host: "127.0.0.1",
      port: 0,
      logLevel: "silent",
      auditFilePath,
      envSocketPath: socketPath,
      envRequestTimeoutMs: 2000,
      hubBaseUrl: undefined,
      hubTimeoutMs: 2000,
      coreTimeoutMs: 2000,
    });
    cleanup.push(() => app.close());

    await app.listen({ host: "127.0.0.1", port: 0 });
    const address = app.server.address();
    const port =
      typeof address === "object" && address ? address.port : undefined;
    expect(port).toBeTypeOf("number");

    const schemaResponse = await fetch(
      `http://127.0.0.1:${port}/runtime/schema/commands/environment.query.overview`,
    );
    expect(schemaResponse.status).toBe(200);
    const schemaBody = (await schemaResponse.json()) as {
      supported: boolean;
      requiredScopes: string[];
    };
    expect(schemaBody.supported).toBe(true);
    expect(schemaBody.requiredScopes).toContain("environment.read");

    const wsMessages: Array<{ type: string; payload: Record<string, unknown> }> =
      [];
    const ws = new WebSocket(`ws://127.0.0.1:${port}/runtime/events/sr_test`);
    cleanup.push(
      () =>
        new Promise<void>((resolve) => {
          ws.close();
          ws.once("close", () => resolve());
        }),
    );

    await new Promise<void>((resolve, reject) => {
      ws.once("open", () => resolve());
      ws.once("error", reject);
      ws.on("message", (message: RawData) => {
        wsMessages.push(JSON.parse(message.toString("utf8")));
      });
    });

    const batchResponse = await fetch(
      `http://127.0.0.1:${port}/runtime/dispatch/batch`,
      {
        method: "POST",
        headers: {
          "content-type": "application/json",
        },
        body: JSON.stringify({
          recordSig: "sr_test",
          sessionId: "cli_s_001",
          tickId: 1,
          commands: [
            {
              commandId: "cmd_1",
              actor: {
                actorId: "agent-1",
                actorType: "agent",
                roles: ["tactic"],
                scopes: ["environment.read"],
                sourceAdapter: "runtime-agent",
              },
              name: "environment.query.overview",
              version: "v1",
              execution: {
                dryRun: false,
              },
              payload: {},
            },
          ],
        }),
      },
    );
    expect(batchResponse.status).toBe(200);
    const batchBody = (await batchResponse.json()) as {
      results: Array<{ commandId: string; status: string }>;
    };
    expect(batchBody.results[0]).toMatchObject({
      commandId: "cmd_1",
      status: "APPLIED",
    });

    await new Promise((resolve) => setTimeout(resolve, 100));
    expect(wsMessages.some((message) => message.type === "command_ack")).toBe(true);

    const snapshotResponse = await fetch(
      `http://127.0.0.1:${port}/runtime/snapshot?recordSig=sr_test&view=compact`,
    );
    expect(snapshotResponse.status).toBe(200);
    const snapshotBody = (await snapshotResponse.json()) as {
      commandAcks: Array<{ commandId: string }>;
      health: { envSocket: boolean };
    };
    expect(snapshotBody.commandAcks[0]?.commandId).toBe("cmd_1");
    expect(snapshotBody.health.envSocket).toBe(true);

    const auditResponse = await fetch(
      `http://127.0.0.1:${port}/runtime/audit/tick`,
      {
        method: "POST",
        headers: {
          "content-type": "application/json",
        },
        body: JSON.stringify({
          recordSig: "sr_test",
          sessionId: "cli_s_001",
          tickId: 1,
          snapshotHash: "sha256:test",
          proposals: [],
          reviewDecision: {},
          dispatchResult: batchBody,
        }),
      },
    );
    expect(auditResponse.status).toBe(200);
    expect(
      fs
        .readFileSync(path.join(path.dirname(auditFilePath), "runtime-ticks.ndjson"), "utf8")
        .includes("\"recordSig\":\"sr_test\""),
    ).toBe(true);
  });

  it("maps runtime world action commands to PoiCmd with recordSig and params", async () => {
    const socketPath = path.join(
      os.tmpdir(),
      `gaeactor-cli-runtime-${process.pid}-${Date.now()}-poi.sock`,
    );
    const auditFilePath = path.join(
      os.tmpdir(),
      `gaeactor-cli-runtime-audit-${process.pid}-${Date.now()}-poi.ndjson`,
    );
    const fakeEnvServer = await startFakeEnvService(socketPath);
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeEnvServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );
    cleanup.push(() => {
      try {
        fs.unlinkSync(socketPath);
      } catch {}
      try {
        fs.unlinkSync(auditFilePath);
      } catch {}
    });

    const fakeHub = startFakeHubServer();
    const { server: fakeHubServer, port: hubPort } = await fakeHub.listen();
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeHubServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const { app } = buildApp({
      host: "127.0.0.1",
      port: 0,
      logLevel: "silent",
      auditFilePath,
      envSocketPath: socketPath,
      envRequestTimeoutMs: 2000,
      hubBaseUrl: `http://127.0.0.1:${hubPort}`,
      hubTimeoutMs: 2000,
      coreTimeoutMs: 2000,
    });
    cleanup.push(() => app.close());

    await app.listen({ host: "127.0.0.1", port: 0 });
    const address = app.server.address();
    const port =
      typeof address === "object" && address ? address.port : undefined;
    expect(port).toBeTypeOf("number");

    const batchResponse = await fetch(
      `http://127.0.0.1:${port}/runtime/dispatch/batch`,
      {
        method: "POST",
        headers: {
          "content-type": "application/json",
        },
        body: JSON.stringify({
          recordSig: "sr_test_runtime",
          sessionId: "cli_s_002",
          tickId: 2,
          commands: [
            {
              commandId: "cmd_heading",
              actor: {
                actorId: "red-runtime-agent",
                actorType: "agent",
                roles: ["tactic"],
                scopes: ["world.write"],
                sourceAdapter: "runtime-agent",
              },
              name: "world.entity.command.action",
              version: "v1",
              execution: {
                dryRun: false,
              },
              payload: {
                agent_id: "232524773871714305",
                action: "Heading",
                params: {
                  heading: 121,
                },
              },
            },
          ],
        }),
      },
    );

    expect(batchResponse.status).toBe(200);
    const batchBody = (await batchResponse.json()) as {
      results: Array<{ commandId: string; status: string }>;
    };
    expect(batchBody.results[0]).toMatchObject({
      commandId: "cmd_heading",
      status: "APPLIED",
    });

    expect(fakeHub.getLastRequest()).toMatchObject({
      method: "POST",
      url: "/PoiCmd",
      body: {
        recordSig: "sr_test_runtime",
        patternId: "test",
        agentId: "232524773871714305",
        parameters: [
          {
            axnKeyword: "Heading",
            axnVars: ['{"heading":121}'],
          },
        ],
      },
    });
  });

  it("hydrates runtime snapshot targets from SensingAgentQueryRunning", async () => {
    const socketPath = path.join(
      os.tmpdir(),
      `gaeactor-cli-runtime-${process.pid}-${Date.now()}-snapshot.sock`,
    );
    const auditFilePath = path.join(
      os.tmpdir(),
      `gaeactor-cli-runtime-audit-${process.pid}-${Date.now()}-snapshot.ndjson`,
    );
    const fakeEnvServer = await startFakeEnvService(socketPath);
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeEnvServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );
    cleanup.push(() => {
      try {
        fs.unlinkSync(socketPath);
      } catch {}
      try {
        fs.unlinkSync(auditFilePath);
      } catch {}
      try {
        fs.unlinkSync(path.join(path.dirname(auditFilePath), "runtime-ticks.ndjson"));
      } catch {}
    });

    const fakeHub = startFakeHubServer({
      handleRequest(input) {
        if (input.url === "/AgentLoadedInstances") {
          return {
            body: {
              agentsId: ["232536331249811457"],
            },
          };
        }
        if (input.url === "/AgentLoadedInfos") {
          return {
            body: {
              loadedagents: [{
                patternData: {
                  agentId: "232536331249811457",
                  agentInstId: "uav-observer-01",
                  agentEntityId: "dji-observer-01",
                },
                agentData: {
                  entitySignature: "uav-observer-01",
                  agentName: "Observer 01",
                  agentNameI18n: "巡查无人机 01",
                  agentKeyword: "observer_uav_01",
                  agentType: "Instagent",
                  axns: [{
                    axnKeyword: "NewHeading",
                    axnNameI18n: "飞向新航点",
                    vardefs: [{ varKeyword: "params", varType: "Location" }],
                  }],
                },
              }],
            },
          };
        }
        if (input.url === "/EventsPageQuery") {
          return {
            body: {
              timelines: [{
                timeEventAgentId: "232536331249811457",
                timeEvents: [
                  {
                    baseEventType: "AbsoluteTimeOutEvent",
                    timeEventId: "evt-empty-timeout",
                    timeEventPayloads: [],
                    axnsTimeOut: [],
                    timeEventDependencies: [],
                  },
                  {
                    baseEventType: "fire_source_detected",
                    timeEventId: "evt-fire-detected",
                    timeEventName: "Fire source detected",
                    timeEventStart: "12",
                    timeEventPayloads: [{
                      sourceAgentId: "232536331249811457",
                      fireSourceId: "fire-source-001",
                      targetId: "fire-source-001",
                      location: { lon: 119.91, lat: 30.71, hgt: 0 },
                    }],
                  },
                ],
              }],
            },
          };
        }
        return undefined;
      },
    });
    const { server: fakeHubServer, port: hubPort } = await fakeHub.listen();
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeHubServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const fakeCore = startFakeCoreServer();
    const { server: fakeCoreServer, port: corePort } = await fakeCore.listen();
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeCoreServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const { app } = buildApp({
      host: "127.0.0.1",
      port: 0,
      logLevel: "silent",
      auditFilePath,
      envSocketPath: socketPath,
      envRequestTimeoutMs: 2000,
      hubBaseUrl: `http://127.0.0.1:${hubPort}`,
      hubTimeoutMs: 2000,
      coreBaseUrl: `http://127.0.0.1:${corePort}`,
      coreTimeoutMs: 2000,
    });
    cleanup.push(() => app.close());

    await app.listen({ host: "127.0.0.1", port: 0 });
    const address = app.server.address();
    const port =
      typeof address === "object" && address ? address.port : undefined;
    expect(port).toBeTypeOf("number");

    const snapshotResponse = await fetch(
      `http://127.0.0.1:${port}/runtime/snapshot?recordSig=sr_strike_test&view=compact`,
    );
    expect(snapshotResponse.status).toBe(200);
    const snapshotBody = (await snapshotResponse.json()) as {
      platforms: Array<Record<string, unknown>>;
      targets: Array<Record<string, unknown>>;
      tracks: Array<Record<string, unknown>>;
      recentEvents: Array<Record<string, unknown>>;
    };

    expect(snapshotBody.platforms[0]).toMatchObject({
      agentId: "232536331249811457",
      agentInstId: "uav-observer-01",
      agentEntityId: "dji-observer-01",
      agentName: "Observer 01",
      agentNameI18n: "巡查无人机 01",
      agentKeyword: "observer_uav_01",
      agentType: "observer_uav_01",
      engineAgentType: "Instagent",
      actions: [expect.objectContaining({
        axnKeyword: "NewHeading",
        source: "AgentLoadedInfos.agentData.axns",
        poiCmd: false,
        dispatchKind: "agent_command",
      })],
    });

    expect(snapshotBody.targets[0]).toMatchObject({
      targetId: "232536331249811458",
      sourceAgentId: "232536331249811457",
      targetName: "blue-bunker-01",
      targetType: "bunker",
      handleAgentIds: ["232536331249811459"],
    });
    expect(snapshotBody.tracks[0]).toMatchObject({
      targetId: "232536331249811458",
      sourceAgentId: "232536331249811457",
      targetType: "bunker",
    });
    expect(
      snapshotBody.recentEvents.some(
        (event) =>
          event.eventType === "target_detected" &&
          event.targetType === "bunker",
      ),
    ).toBe(true);
    expect(snapshotBody.recentEvents).toContainEqual(expect.objectContaining({
      eventId: "evt-fire-detected",
      eventType: "fire_source_detected",
      type: "fire_source_detected",
      sourceAgentId: "232536331249811457",
      targetId: "fire-source-001",
      fireSourceId: "fire-source-001",
      location: { lon: 119.91, lat: 30.71, hgt: 0 },
    }));
    expect(snapshotBody.recentEvents.some(
      (event) => event.eventType === "event_summary" || event.eventId === "evt-empty-timeout",
    )).toBe(false);
  });

  it("maps ASSIGN_HANDLE_AGENTS to TargetAgentQueryRunning and setHandleAgents", async () => {
    const socketPath = path.join(
      os.tmpdir(),
      `gaeactor-cli-runtime-${process.pid}-${Date.now()}-assign.sock`,
    );
    const auditFilePath = path.join(
      os.tmpdir(),
      `gaeactor-cli-runtime-audit-${process.pid}-${Date.now()}-assign.ndjson`,
    );
    const fakeEnvServer = await startFakeEnvService(socketPath);
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeEnvServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );
    cleanup.push(() => {
      try {
        fs.unlinkSync(socketPath);
      } catch {}
      try {
        fs.unlinkSync(auditFilePath);
      } catch {}
    });

    const fakeCore = startFakeCoreServer();
    const { server: fakeCoreServer, port: corePort } = await fakeCore.listen();
    cleanup.push(
      () =>
        new Promise<void>((resolve, reject) => {
          fakeCoreServer.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const { app } = buildApp({
      host: "127.0.0.1",
      port: 0,
      logLevel: "silent",
      auditFilePath,
      envSocketPath: socketPath,
      envRequestTimeoutMs: 2000,
      hubBaseUrl: undefined,
      hubTimeoutMs: 2000,
      coreBaseUrl: `http://127.0.0.1:${corePort}`,
      coreTimeoutMs: 2000,
    });
    cleanup.push(() => app.close());

    await app.listen({ host: "127.0.0.1", port: 0 });
    const address = app.server.address();
    const port =
      typeof address === "object" && address ? address.port : undefined;
    expect(port).toBeTypeOf("number");

    const batchResponse = await fetch(
      `http://127.0.0.1:${port}/runtime/dispatch/batch`,
      {
        method: "POST",
        headers: {
          "content-type": "application/json",
        },
        body: JSON.stringify({
          recordSig: "sr_assign_test",
          sessionId: "cli_assign_001",
          tickId: 3,
          commands: [
            {
              commandId: "cmd_assign_missile",
              actor: {
                actorId: "red-strike-commander",
                actorType: "agent",
                roles: ["strike"],
                scopes: ["world.write"],
                sourceAdapter: "runtime-agent",
              },
              name: "world.entity.command.action",
              version: "v1",
              execution: {
                dryRun: false,
              },
              payload: {
                agent_id: "232536331249811457",
                action: "ASSIGN_HANDLE_AGENTS",
                params: {
                  targetId: "232536331249811458",
                  handleAgentIds: ["232536331249811459"],
                },
              },
            },
          ],
        }),
      },
    );

    expect(batchResponse.status).toBe(200);
    const batchBody = (await batchResponse.json()) as {
      results: Array<{ commandId: string; status: string }>;
    };
    expect(batchBody.results[0]).toMatchObject({
      commandId: "cmd_assign_missile",
      status: "APPLIED",
    });

    expect(fakeCore.getRequests()).toMatchObject([
      {
        method: "POST",
        url: "/TargetAgentQueryRunning",
        body: {
          targetsId: ["232536331249811458"],
          recordSig: "sr_assign_test",
        },
      },
      {
        method: "POST",
        url: "/setHandleAgents",
        body: {
          handleagentids: [
            {
              handleId: "handle-001",
              targetId: "232536331249811458",
              handleagentsId: ["232536331249811459"],
            },
          ],
          recordSig: "sr_assign_test",
        },
      },
    ]);
  });
});
