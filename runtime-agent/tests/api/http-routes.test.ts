import path from "node:path";
import { tmpdir } from "node:os";
import { promises as fs } from "node:fs";

import http from "node:http";

import JSON5 from "json5";
import { afterEach, describe, expect, it } from "vitest";
import { WebSocketServer } from "ws";

import { ControlPlaneClient } from "../../src/control-plane/client.js";
import { createApp } from "../../src/app.js";

type PersistedRuntimeConfig = {
  llm: Record<string, unknown>;
  models: { defaults: Record<string, unknown> };
  customSection?: Record<string, unknown>;
};

describe("runtime-agent HTTP API", () => {
  const closers: Array<() => Promise<void>> = [];

  afterEach(async () => {
    await Promise.allSettled(closers.map((close) => close()));
    closers.length = 0;
  });

  it("loads a workspace and starts a session through the management API", async () => {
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
      if (request.url.startsWith("/runtime/snapshot")) {
        response.setHeader("content-type", "application/json");
        response.end(
          JSON.stringify({
            recordSig: "sr_api",
            sessionId: "cli_session_api",
            schemaVersion: "v1",
            snapshotRef: "snap_api_1",
            tickTime: Date.now() / 1000,
            simTime: 0,
            stepFreq: 1,
            platforms: [{ agentId: "api-test-platform-01", status: "ready" }],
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
      if (request.url !== "/runtime/events/sr_api") {
        socket.destroy();
        return;
      }
      wss.handleUpgrade(request, socket, head, (ws) => {
        ws.send(
          JSON.stringify({
            eventId: "evt_api_1",
            type: "health_change",
            recordSig: "sr_api",
            source: { subsystem: "mock" },
            payload: { ready: true },
          }),
        );
      });
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    closers.push(
      () =>
        new Promise<void>((resolve, reject) => {
          server.close((error) => {
            if (error) {
              reject(error);
              return;
            }
            resolve();
          });
        }),
    );

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const app = createApp({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        mode: "v1",
        hubManagerUrl: "http://127.0.0.1:19089",
        baseUrl: `http://127.0.0.1:${address.port}`,
        requestTimeoutMs: 1000,
        reconnectDelayMs: 250,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "mock-planner",
          reviewer: "mock-reviewer",
          extractor: "mock-extractor",
        },
      },
      llm: {
        provider: "mock",
        baseUrl: "https://api.openai.com/v1",
        apiKeyEnv: "OPENAI_API_KEY",
        temperature: 0.2,
      },
      logging: {
        level: "info",
        auditFilePath: path.join(tmpdir(), "runtime-agent-api.audit"),
      },
      workspaces: {
        root: path.join(process.cwd(), "examples"),
      },
    }, { controlPlane: new ControlPlaneClient({ baseUrl: `http://127.0.0.1:${address.port}`, requestTimeoutMs: 1000, reconnectDelayMs: 250 }) });
    closers.push(() => app.close());

    const loadResponse = await app.inject({
      method: "POST",
      url: "/api/runtime/scenarios/load",
      payload: {
        recordSig: "sr_api",
        workspacePath: path.join(process.cwd(), "examples", "workspace"),
      },
    });
    expect(loadResponse.statusCode).toBe(200);

    const startResponse = await app.inject({
      method: "POST",
      url: "/api/runtime/sessions/start",
      payload: {
        recordSig: "sr_api",
        workflow: "battle-loop.prose.md",
      },
    });
    expect(startResponse.statusCode).toBe(200);

    const stateResponse = await app.inject({
      method: "GET",
      url: "/api/runtime/sessions/sr_api/state",
    });
    expect(stateResponse.statusCode).toBe(200);
    expect(stateResponse.json().tickId).toBe(1);

    const tickListResponse = await app.inject({
      method: "GET",
      url: "/api/runtime/sessions/sr_api/ticks?limit=10",
    });
    expect(tickListResponse.statusCode).toBe(200);
    expect(tickListResponse.json().ticks[0].tickId).toBe(1);

    const tickResponse = await app.inject({
      method: "GET",
      url: "/api/runtime/sessions/sr_api/ticks/1",
    });
    expect(tickResponse.statusCode).toBe(200);
    expect(Array.isArray(tickResponse.json().dispatchResult.results)).toBe(true);

    const tracePageResponse = await app.inject({
      method: "GET",
      url: "/runtime/decision-trace",
    });
    expect(tracePageResponse.statusCode).toBe(200);
    expect(tracePageResponse.headers["content-type"]).toContain("text/html");
    expect(tracePageResponse.body).toContain("LaViC Agent Decision Trace");

    const ccResponse = await app.inject({
      method: "GET",
      url: "/runtime/command-center",
    });
    expect(ccResponse.statusCode).toBe(200);
    expect(ccResponse.headers["content-type"]).toContain("text/html");
    expect(ccResponse.body).toContain("Agent 决策与执行");
    expect(ccResponse.body).toContain('id="decisions"');
    expect(ccResponse.body).toContain('id="execution"');
    expect(ccResponse.body).toContain("缓存与 Token 用量");
    expect(ccResponse.body).not.toContain("模型思考过程</");
    const legacyResponse = await app.inject({ method: "GET", url: "/runtime/command-center/legacy" });
    expect(legacyResponse.statusCode).toBe(200);
    expect(legacyResponse.body).toContain("作战指挥室");

    const eventsResponse = await app.inject({
      method: "GET",
      url: "/api/runtime/sessions/sr_api/events?limit=10",
    });
    expect(eventsResponse.statusCode).toBe(200);
    expect(eventsResponse.json().events.length).toBeGreaterThan(0);

    // LLM config endpoints
    const configResponse = await app.inject({
      method: "GET",
      url: "/api/runtime/config",
    });
    expect(configResponse.statusCode).toBe(200);
    const cfg = configResponse.json();
    expect(cfg.provider).toBe("mock");
    expect(cfg.planner).toBe("mock-planner");
    expect(cfg.reviewer).toBe("mock-reviewer");
    expect(cfg.baseUrl).toBe("https://api.openai.com/v1");
    expect(cfg.temperature).toBe(0.2);
    expect(cfg.apiKeyConfigured).toBe(false);
    expect(cfg.apiKey).toBeUndefined();

    const configUpdateResponse = await app.inject({
      method: "PUT",
      url: "/api/runtime/config",
      payload: {
        provider: "openai-compatible",
        baseUrl: "https://llm.example.test/v1",
        apiKey: "sk-test-runtime-agent",
        planner: "gpt-4o",
        reviewer: "gpt-4o-mini",
        temperature: 0.5,
      },
    });
    expect(configUpdateResponse.statusCode).toBe(200);
    const updatedCfg = configUpdateResponse.json();
    expect(updatedCfg.provider).toBe("openai-compatible");
    expect(updatedCfg.planner).toBe("gpt-4o");
    expect(updatedCfg.reviewer).toBe("gpt-4o-mini");
    expect(updatedCfg.baseUrl).toBe("https://llm.example.test/v1");
    expect(updatedCfg.temperature).toBe(0.5);
    expect(updatedCfg.apiKeyConfigured).toBe(true);
    expect(updatedCfg.apiKeyMasked).toBe("sk-test***");
    expect(updatedCfg.apiKey).toBeUndefined();

    const configSecondUpdateResponse = await app.inject({
      method: "PUT",
      url: "/api/runtime/config",
      payload: {
        provider: "openai-compatible",
        baseUrl: "https://llm.example.test/v2",
        planner: "gpt-4.1",
        reviewer: "gpt-4.1-mini",
        temperature: 0.3,
      },
    });
    expect(configSecondUpdateResponse.statusCode).toBe(200);
    const secondUpdatedCfg = configSecondUpdateResponse.json();
    expect(secondUpdatedCfg.provider).toBe("openai-compatible");
    expect(secondUpdatedCfg.baseUrl).toBe("https://llm.example.test/v2");
    expect(secondUpdatedCfg.apiKeyConfigured).toBe(true);
    expect(secondUpdatedCfg.apiKeyMasked).toBe("sk-test***");

    // Control plane endpoints
    const cpGetResponse = await app.inject({
      method: "GET",
      url: "/api/runtime/control-plane",
    });
    expect(cpGetResponse.statusCode).toBe(200);
    const cpStatus = cpGetResponse.json();
    expect(cpStatus.mode).toBe("LaViC");
    expect(typeof cpStatus.baseUrl).toBe("string");
    expect(cpStatus.baseUrl).toContain("http");
    expect(typeof cpStatus.connected).toBe("boolean");
    expect(cpStatus.connected).toBe(true);

    // Status endpoint
    const statusResponse = await app.inject({
      method: "GET",
      url: "/api/runtime/status",
    });
    expect(statusResponse.statusCode).toBe(200);
    const status = statusResponse.json();
    expect(status.llm.provider).toBe("openai-compatible");
    expect(status.llm.planner).toBe("gpt-4.1");
    expect(status.scenarios.length).toBeGreaterThan(0);

    // Disabled V2 reconnect is rejected before replacing the active fixture connection.
    const cpPutResponse = await app.inject({
      method: "PUT",
      url: "/api/runtime/control-plane",
      payload: { baseUrl: `http://127.0.0.1:${address.port}`, mode: "v2" },
    });
    expect(cpPutResponse.statusCode).toBe(400);
    const cpReconnectResult = cpPutResponse.json();
    expect(JSON.stringify(cpReconnectResult)).toContain("CONTROL_PLANE_MODE_DISABLED");
  });

  it("detects a running v1 control plane from a proc-compatible snapshot", async () => {
    const procRoot = await fs.mkdtemp(path.join(tmpdir(), "runtime-agent-proc-"));
    await writeProc(procRoot, {
      pid: 2401,
      startTicks: 9000,
      args: [
        "./gaeactor-hub-manager",
        "static",
        "0.0.0.0",
        "19089",
        "19092",
        "19088",
        "31769",
        "31770",
      ],
    });
    await writeProc(procRoot, {
      pid: 2402,
      startTicks: 9100,
      args: [
        "./gaeactor-hub-manager",
        "sr_api_detect",
        "127.0.0.1",
        "30016",
        "30017",
        "30012",
        "30013",
        "30014",
      ],
    });

    const app = createApp({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        mode: "v1",
        hubManagerUrl: "http://127.0.0.1:19089",
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 250,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "mock-planner",
          reviewer: "mock-reviewer",
          extractor: "mock-extractor",
        },
      },
      llm: {
        provider: "mock",
        baseUrl: "https://api.openai.com/v1",
        apiKeyEnv: "OPENAI_API_KEY",
        temperature: 0.2,
      },
      logging: {
        level: "error",
        auditFilePath: path.join(procRoot, "audit.ndjson"),
      },
      workspaces: {
        root: procRoot,
      },
    });

    try {
      const response = await app.inject({
        method: "GET",
        url: `/api/runtime/control-plane/detect?procRoot=${encodeURIComponent(procRoot)}`,
      });

      expect(response.statusCode).toBe(200);
      expect(response.json()).toEqual({
        detected: true,
        mode: "v1",
        groupName: "sr_api_detect",
        pid: 2402,
        baseUrl: "http://127.0.0.1:30012",
        hubUrl: "http://127.0.0.1:30012",
        hubManagerUrl: "http://127.0.0.1:30016",
        wsUrl: "ws://127.0.0.1:30013",
        isStaticGroup: false,
      });
    } finally {
      await app.close();
      await fs.rm(procRoot, { recursive: true, force: true });
    }
  });

  it("persists LLM config updates to the runtime config file", async () => {
    const tempRoot = await fs.mkdtemp(path.join(tmpdir(), "runtime-agent-config-"));
    const configPath = path.join(tempRoot, "runtime-agent.config.json5");
    await fs.writeFile(
      configPath,
      `{
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          mode: "v1",
        hubManagerUrl: "http://127.0.0.1:19089",
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
          reconnectDelayMs: 250
        },
        runtime: {
          defaultTickHz: 1,
          snapshotCacheMs: 300,
          proposalTimeoutMs: 300,
          reviewTimeoutMs: 150
        },
        models: {
          defaults: {
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor"
          }
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2
        },
        logging: { level: "error", auditFilePath: "${path.join(tempRoot, "audit.ndjson")}" },
        workspaces: { root: "${tempRoot}" },
        customSection: { keep: true }
      }`,
      "utf8",
    );

    const app = createApp({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        mode: "v1",
        hubManagerUrl: "http://127.0.0.1:19089",
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 250,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "mock-planner",
          reviewer: "mock-reviewer",
          extractor: "mock-extractor",
        },
      },
      llm: {
        provider: "mock",
        baseUrl: "https://api.openai.com/v1",
        apiKeyEnv: "OPENAI_API_KEY",
        temperature: 0.2,
      },
      logging: {
        level: "error",
        auditFilePath: path.join(tempRoot, "audit.ndjson"),
      },
      workspaces: {
        root: tempRoot,
      },
    }, { configPath });

    try {
      const response = await app.inject({
        method: "PUT",
        url: "/api/runtime/config",
        payload: {
          provider: "openai-compatible",
          baseUrl: "https://llm.example.test/v1",
          apiKey: "sk-file-persist",
          planner: "gpt-4.1",
          reviewer: "gpt-4.1-mini",
          temperature: 0.45,
        },
      });
      expect(response.statusCode).toBe(200);

      const persisted = JSON5.parse(
        await fs.readFile(configPath, "utf8"),
      ) as PersistedRuntimeConfig;
      expect(persisted.llm).toMatchObject({
        provider: "openai-compatible",
        baseUrl: "https://llm.example.test/v1",
        apiKey: "sk-file-persist",
        apiKeyEnv: "OPENAI_API_KEY",
        temperature: 0.45,
      });
      expect(persisted.models.defaults).toMatchObject({
        planner: "gpt-4.1",
        reviewer: "gpt-4.1-mini",
        extractor: "mock-extractor",
      });
      expect(persisted.customSection).toEqual({ keep: true });

      const secondResponse = await app.inject({
        method: "PUT",
        url: "/api/runtime/config",
        payload: {
          provider: "openai-compatible",
          baseUrl: "https://llm.example.test/v2",
          planner: "gpt-5-mini",
          reviewer: "gpt-5-mini",
          temperature: 0.3,
        },
      });
      expect(secondResponse.statusCode).toBe(200);

      const secondPersisted = JSON5.parse(
        await fs.readFile(configPath, "utf8"),
      ) as PersistedRuntimeConfig;
      expect(secondPersisted.llm).toMatchObject({
        baseUrl: "https://llm.example.test/v2",
        apiKey: "sk-file-persist",
        temperature: 0.3,
      });
      expect(secondPersisted.models.defaults).toMatchObject({
        planner: "gpt-5-mini",
        reviewer: "gpt-5-mini",
        extractor: "mock-extractor",
      });
    } finally {
      await app.close();
      await fs.rm(tempRoot, { recursive: true, force: true });
    }
  });
});

async function writeProc(
  root: string,
  input: { pid: number; startTicks: number; args: string[] },
) {
  const dir = path.join(root, String(input.pid));
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(path.join(dir, "cmdline"), `${input.args.join("\0")}\0`);
  await fs.writeFile(path.join(dir, "stat"), statLine(input.pid, input.startTicks));
}

function statLine(pid: number, startTicks: number) {
  const fieldsAfterComm = [
    "S",
    "1",
    "1",
    "1",
    "0",
    "-1",
    "4194560",
    "0",
    "0",
    "0",
    "0",
    "0",
    "0",
    "0",
    "0",
    "20",
    "0",
    "1",
    "0",
    String(startTicks),
  ];
  return `${pid} (gaeactor-hub-manager) ${fieldsAfterComm.join(" ")}`;
}
