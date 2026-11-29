import http from "node:http";
import os from "node:os";
import path from "node:path";
import fs from "node:fs";

import { afterEach, describe, expect, it } from "vitest";

import { buildApp } from "../../src/app.js";

type CapturedRequest = {
  method?: string;
  url?: string;
  body: Record<string, unknown>;
};

function startFakeHubServer() {
  const requests: CapturedRequest[] = [];
  const server = http.createServer((request, response) => {
    let body = "";
    request.setEncoding("utf8");
    request.on("data", (chunk) => {
      body += chunk;
    });
    request.on("end", () => {
      const captured = {
        method: request.method,
        url: request.url,
        body: body ? JSON.parse(body) as Record<string, unknown> : {},
      };
      requests.push(captured);

      if (
        request.method === "GET" &&
        (request.url === "/AgentExecutors/exec.agent.20001.wTWpSCUl/contract" ||
          request.url === "/AgentExecutors/exec.agent.20002.wTWpSCUl/contract")
      ) {
        const targetAware = request.url.includes("20002");
        const agentId = targetAware ? "20002" : "20001";
        response.writeHead(200, { "content-type": "application/json" });
        response.end(JSON.stringify({
          contractId: `contract.agent.${agentId}.wTWpSCUl.v1`,
          contractDigest: `sha256:${targetAware ? "target-aware" : "target-resolved"}`,
          contractVersion: 1,
          executorId: `exec.agent.${agentId}.wTWpSCUl`,
          name: "Launch",
          agentId,
          actionKeyword: "wTWpSCUl",
          dynKeyword: null,
          dynMode: null,
          dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
          invocation: {
            kind: "repeatable",
            idempotency: "replace_latest",
            concurrency: "exclusive_per_agent",
            cooldownMs: 0,
            maxInvocations: null,
            requiresCompletionBeforeNext: false,
            retryPolicy: { agentMayRetry: true, retryRequiresNewCommandId: false },
          },
          requestSchema: {
            type: "object",
            additionalProperties: false,
            required: ["targetId", "LaunchWpk"],
            properties: {
              targetId: { type: "string" },
              Location: { type: "array", items: { type: "string" }, lavicType: "Location" },
              LaunchWpk: { type: "string" },
            },
          },
          executionSchema: {
            type: "object",
            additionalProperties: false,
            required: targetAware
              ? ["targetId", "LaunchWpk", "Location"]
              : ["Location", "LaunchWpk"],
            properties: {
              ...(targetAware ? { targetId: { type: "string" } } : {}),
              Location: { type: "array", items: { type: "string" }, lavicType: "Location" },
              LaunchWpk: { type: "string" },
            },
          },
          paramSchema: {
            type: "object",
            additionalProperties: false,
            required: ["targetId", "LaunchWpk"],
            properties: {
              targetId: { type: "string" },
              Location: { type: "array", items: { type: "string" }, lavicType: "Location" },
              LaunchWpk: { type: "string" },
            },
          },
          resolvers: [{ source: "targetId", kind: "live_agent_location", target: "Location" }],
          paramMapping: {
            normalizedFields: targetAware
              ? ["targetId", "LaunchWpk", "Location"]
              : ["Location", "LaunchWpk"],
            orderedParams: targetAware
              ? ["targetId", "LaunchWpk", "Location"]
              : ["Location", "LaunchWpk"],
          },
          resourceBinding: {
            scope: "agent",
            resourceIds: [`agent:${agentId}`],
            lockPolicy: "exclusive",
          },
          preconditions: ["agent.alive == true"],
          effects: [],
          successCriteria: { events: ["action_completed:wTWpSCUl"] },
          riskLevel: "low",
          requiresApproval: false,
          source: {},
        }));
        return;
      }

      if (request.method === "POST" && request.url === "/AgentCommand/validate") {
        const submittedParams = captured.body.params as Record<string, unknown>;
        const targetResolvedLaunch =
          captured.body.executorId === "exec.agent.20001.wTWpSCUl" ||
          captured.body.executorId === "exec.agent.20002.wTWpSCUl";
        const targetAware = captured.body.executorId === "exec.agent.20002.wTWpSCUl";
        const params = targetResolvedLaunch
          ? {
              ...(targetAware ? { targetId: submittedParams.targetId } : {}),
              Location: ["120.929125", "24.820175", "9.5", "0", "481"],
              LaunchWpk: submittedParams.LaunchWpk,
            }
          : submittedParams;
        const direct = captured.body.executorId !== "exec.legacy.launch";
        response.writeHead(200, { "content-type": "application/json" });
        response.end(JSON.stringify({
          valid: true,
          commandId: captured.body.commandId,
          contractId: captured.body.contractId,
          contractDigest: captured.body.contractDigest,
          requestParams: submittedParams,
          resolvedParams: targetResolvedLaunch ? {
            ...submittedParams,
            Location: params.Location,
          } : submittedParams,
          executionParams: params,
          normalizedParams: params,
          orderedParams: targetResolvedLaunch
            ? targetAware
              ? [params.targetId, params.LaunchWpk, params.Location]
              : [params.Location, params.LaunchWpk]
            : direct
            ? [params.point_lon, params.point_lat, params.point_hgt]
            : [params.targetId, params.LaunchWpk, params.Location],
          dispatchPlan: {
            adapter: direct ? "AgentDirectAdapter" : "LegacyPoiCmdAdapter",
            engineEndpoint: direct ? "/AgentCommand" : "/PoiCmd",
          },
          errors: [],
        }));
        return;
      }

      if (request.method === "POST" && request.url === "/AgentCommand") {
        response.writeHead(200, { "content-type": "application/json" });
        if (captured.body.commandId === "cmd-direct-failed") {
          response.end(JSON.stringify({
            accepted: false,
            commandId: "cmd-direct-failed",
            executorId: "exec.uavctbr.point_flight",
            contractId: "contract.uavctbr.point_flight.v1",
            state: "failed",
            message: "command dispatch failed",
            errors: [{
              code: "engine_rejected",
              message: "agent 10001 is unavailable",
              path: [],
              details: null,
            }],
          }));
          return;
        }
        response.end(JSON.stringify({ state: "dynamics_accepted" }));
        return;
      }

      if (request.method === "GET" && request.url === "/AgentCommand/cmd-direct-002") {
        response.writeHead(200, { "content-type": "application/json" });
        response.end(JSON.stringify({
          accepted: true,
          commandId: "cmd-direct-002",
          taskGoalId: "tg-direct-002",
          executorId: "exec.uavctbr.point_flight",
          contractId: "contract.uavctbr.point_flight.v1",
          state: "succeeded",
          errors: [],
        }));
        return;
      }

      if (request.method === "GET" && request.url === "/AgentCommand/cmd-direct-002/events") {
        response.writeHead(200, { "content-type": "application/json" });
        response.end(JSON.stringify({
          commandId: "cmd-direct-002",
          events: [{
            commandId: "cmd-direct-002",
            taskGoalId: "tg-direct-002",
            state: "succeeded",
            timestamp: "2026-08-14T00:00:00.000Z",
            reason: "mode_changed",
            error: null,
          }],
        }));
        return;
      }

      if (request.method === "POST" && request.url === "/PoiCmd") {
        response.writeHead(200, { "content-type": "application/json" });
        response.end(JSON.stringify({ axnStatus: "ok" }));
        return;
      }

      response.writeHead(404, { "content-type": "application/json" });
      response.end(JSON.stringify({ error: "not_found" }));
    });
  });

  return {
    requests,
    listen() {
      return new Promise<{ server: http.Server; port: number }>((resolve, reject) => {
        server.once("error", reject);
        server.listen(0, "127.0.0.1", () => {
          const address = server.address();
          if (!address || typeof address === "string") {
            reject(new Error("failed to bind fake hub"));
            return;
          }
          resolve({ server, port: address.port });
        });
      });
    },
  };
}

const cleanup: Array<() => Promise<void> | void> = [];

afterEach(async () => {
  while (cleanup.length > 0) {
    await cleanup.pop()?.();
  }
});

describe("GAEA-823 AgentCommand protocol", () => {
  it("exposes catalog, validates direct commands, forwards /AgentCommand, and tracks status/events", async () => {
    const fakeHub = startFakeHubServer();
    const { server, port } = await fakeHub.listen();
    cleanup.push(() => new Promise<void>((resolve, reject) => {
      server.close((error) => error ? reject(error) : resolve());
    }));

    const auditFilePath = path.join(
      os.tmpdir(),
      `gaeactor-agent-command-audit-${process.pid}-${Date.now()}.ndjson`,
    );
    cleanup.push(() => {
      try {
        fs.unlinkSync(auditFilePath);
      } catch {}
    });

    const { app } = buildApp({
      host: "127.0.0.1",
      port: 0,
      logLevel: "silent",
      auditFilePath,
      envSocketPath: path.join(os.tmpdir(), `unused-env-${process.pid}.sock`),
      envRequestTimeoutMs: 100,
      hubBaseUrl: `http://127.0.0.1:${port}`,
      hubTimeoutMs: 1000,
      coreTimeoutMs: 1000,
    });
    cleanup.push(() => app.close());

    const catalogResponse = await app.inject({
      method: "GET",
      url: "/executors?scope=available&view=flat",
    });
    expect(catalogResponse.statusCode).toBe(200);
    const catalog = catalogResponse.json();
    expect(catalog.executors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          executorId: "exec.uavctbr.point_flight",
          invocationKind: "repeatable",
          contractRef: "contract.uavctbr.point_flight.v1",
        }),
        expect.objectContaining({
          executorId: "exec.legacy.mixed_params",
          invocationKind: "script_only",
        }),
      ]),
    );

    const validationResponse = await app.inject({
      method: "POST",
      url: "/commands/validate",
      payload: {
        commandId: "cmd-direct-001",
        taskGoalId: "tg-direct-001",
        executorId: "exec.uavctbr.point_flight",
        contractId: "contract.uavctbr.point_flight.v1",
        params: {
          point_lon: 120.1,
          point_lat: 30.2,
          point_hgt: 80,
        },
        dryRun: true,
      },
    });
    expect(validationResponse.statusCode).toBe(200);
    expect(validationResponse.json()).toMatchObject({
      valid: true,
      commandId: "cmd-direct-001",
      normalizedParams: {
        point_lon: 120.1,
        point_lat: 30.2,
        point_hgt: 80,
      },
      orderedParams: [120.1, 30.2, 80],
      dispatchPlan: {
        adapter: "AgentDirectAdapter",
        engineEndpoint: "/AgentCommand",
      },
      errors: [],
    });
    expect(fakeHub.requests).toEqual(expect.arrayContaining([
      expect.objectContaining({
        method: "POST",
        url: "/AgentCommand/validate",
        body: expect.objectContaining({
          commandId: "cmd-direct-001",
          contractId: "contract.uavctbr.point_flight.v1",
        }),
      }),
    ]));

    const targetAwareValidation = await app.inject({
      method: "POST",
      url: "/commands/validate",
      payload: {
        commandId: "cmd-target-aware-launch",
        taskGoalId: "tg-target-aware-launch",
        executorId: "exec.agent.20002.wTWpSCUl",
        params: { targetId: "30001", LaunchWpk: "route0" },
      },
    });
    expect(targetAwareValidation.statusCode).toBe(200);
    expect(targetAwareValidation.json()).toMatchObject({
      valid: true,
      normalizedParams: {
        targetId: "30001",
        Location: ["120.929125", "24.820175", "9.5", "0", "481"],
        LaunchWpk: "route0",
      },
      orderedParams: [
        "30001",
        "route0",
        ["120.929125", "24.820175", "9.5", "0", "481"],
      ],
    });

    const staleContractValidation = await app.inject({
      method: "POST",
      url: "/commands/validate",
      payload: {
        commandId: "cmd-stale-contract",
        executorId: "exec.agent.20002.wTWpSCUl",
        contractDigest: "sha256:stale",
        params: { targetId: "30001", LaunchWpk: "route0" },
      },
    });
    expect(staleContractValidation.json()).toMatchObject({
      valid: false,
      contractDigest: "sha256:target-aware",
      errors: [expect.objectContaining({ code: "contract_stale" })],
    });

    const invalidResponse = await app.inject({
      method: "POST",
      url: "/commands/validate",
      payload: {
        commandId: "cmd-direct-extra",
        executorId: "exec.uavctbr.point_flight",
        params: {
          point_lon: 120.1,
          point_lat: 30.2,
          point_hgt: 80,
          axnVars: [],
        },
      },
    });
    expect(invalidResponse.statusCode).toBe(200);
    const invalid = invalidResponse.json();
    expect(invalid.valid).toBe(false);
    expect(invalid.errors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          code: "parameter_unknown",
          path: ["axnVars"],
        }),
      ]),
    );

    const targetResolvedValidation = await app.inject({
      method: "POST",
      url: "/commands/validate",
      payload: {
        commandId: "cmd-target-resolved-launch",
        taskGoalId: "tg-target-resolved-launch",
        executorId: "exec.agent.20001.wTWpSCUl",
        params: { targetId: "30001", LaunchWpk: "route0" },
      },
    });
    expect(targetResolvedValidation.statusCode).toBe(200);
    expect(targetResolvedValidation.json()).toMatchObject({
      valid: true,
      normalizedParams: {
        Location: ["120.929125", "24.820175", "9.5", "0", "481"],
        LaunchWpk: "route0",
      },
      orderedParams: [
        ["120.929125", "24.820175", "9.5", "0", "481"],
        "route0",
      ],
      dispatchPlan: {
        adapter: "AgentDirectAdapter",
        engineEndpoint: "/AgentCommand",
      },
      errors: [],
    });
    expect(fakeHub.requests).toEqual(expect.arrayContaining([
      expect.objectContaining({
        method: "POST",
        url: "/AgentCommand/validate",
        body: expect.objectContaining({
          commandId: "cmd-target-resolved-launch",
          params: { targetId: "30001", LaunchWpk: "route0" },
        }),
      }),
    ]));

    const invalidTargetResolvedValidation = await app.inject({
      method: "POST",
      url: "/commands/validate",
      payload: {
        commandId: "cmd-target-resolved-launch-extra",
        executorId: "exec.agent.20001.wTWpSCUl",
        params: { targetId: "30001", LaunchWpk: "route0", unexpected: true },
      },
    });
    expect(invalidTargetResolvedValidation.json()).toMatchObject({
      valid: false,
      errors: [expect.objectContaining({ code: "parameter_unknown", path: ["unexpected"] })],
    });

    const submitResponse = await app.inject({
      method: "POST",
      url: "/commands",
      payload: {
        commandId: "cmd-direct-002",
        taskGoalId: "tg-direct-002",
        executorId: "exec.uavctbr.point_flight",
        params: {
          point_lon: 120.1,
          point_lat: 30.2,
          point_hgt: 80,
        },
      },
    });
    expect(submitResponse.statusCode).toBe(200);
    expect(submitResponse.json()).toMatchObject({
      accepted: true,
      commandId: "cmd-direct-002",
      state: "dynamics_accepted",
    });

    const directPost = fakeHub.requests.find((request) =>
      request.method === "POST" && request.url === "/AgentCommand",
    );
    expect(directPost?.body).toMatchObject({
      commandId: "cmd-direct-002",
      executorId: "exec.uavctbr.point_flight",
      contractId: "contract.uavctbr.point_flight.v1",
      params: {
        point_lon: 120.1,
        point_lat: 30.2,
        point_hgt: 80,
      },
    });
    expect(directPost?.body).not.toHaveProperty("orderedParams");

    const targetAwareSubmit = await app.inject({
      method: "POST",
      url: "/commands",
      payload: {
        commandId: "cmd-target-aware-submit",
        taskGoalId: "tg-target-aware-submit",
        executorId: "exec.agent.20002.wTWpSCUl",
        params: { targetId: "30001", LaunchWpk: "route0" },
      },
    });
    expect(targetAwareSubmit.statusCode).toBe(200);
    expect(targetAwareSubmit.json()).toMatchObject({ accepted: true });
    const targetAwarePost = fakeHub.requests.find((request) =>
      request.method === "POST" &&
      request.url === "/AgentCommand" &&
      request.body.commandId === "cmd-target-aware-submit"
    );
    expect(targetAwarePost?.body).toMatchObject({
      contractDigest: "sha256:target-aware",
      params: { targetId: "30001", LaunchWpk: "route0" },
    });
    expect(targetAwarePost?.body).not.toHaveProperty("orderedParams");
    expect(targetAwarePost?.body.params).not.toHaveProperty("Location");

    const failedSubmit = await app.inject({
      method: "POST",
      url: "/commands",
      payload: {
        commandId: "cmd-direct-failed",
        executorId: "exec.uavctbr.point_flight",
        params: {
          point_lon: 120.1,
          point_lat: 30.2,
          point_hgt: 80,
        },
      },
    });
    expect(failedSubmit.statusCode).toBe(200);
    expect(failedSubmit.json()).toMatchObject({
      accepted: false,
      commandId: "cmd-direct-failed",
      state: "failed",
      message: "command dispatch failed",
      errors: [{
        code: "engine_rejected",
        message: "agent 10001 is unavailable",
        details: null,
      }],
    });

    const statusResponse = await app.inject({
      method: "GET",
      url: "/commands/cmd-direct-002",
    });
    expect(statusResponse.statusCode).toBe(200);
    expect(statusResponse.json().state).toBe("succeeded");

    const eventsResponse = await app.inject({
      method: "GET",
      url: "/commands/cmd-direct-002/events",
    });
    expect(eventsResponse.statusCode).toBe(200);
    expect(eventsResponse.json().events).toEqual([
      expect.objectContaining({
        state: "succeeded",
        reason: "mode_changed",
        error: null,
      }),
    ]);
  });

  it("bridges script-only canonical commands to stable /PoiCmd axnVars and deduplicates commandId", async () => {
    const fakeHub = startFakeHubServer();
    const { server, port } = await fakeHub.listen();
    cleanup.push(() => new Promise<void>((resolve, reject) => {
      server.close((error) => error ? reject(error) : resolve());
    }));

    const { app } = buildApp({
      host: "127.0.0.1",
      port: 0,
      logLevel: "silent",
      auditFilePath: path.join(os.tmpdir(), `gaeactor-agent-command-legacy-${process.pid}.ndjson`),
      envSocketPath: path.join(os.tmpdir(), `unused-env-${process.pid}.sock`),
      envRequestTimeoutMs: 100,
      hubBaseUrl: `http://127.0.0.1:${port}`,
      hubTimeoutMs: 1000,
      coreTimeoutMs: 1000,
    });
    cleanup.push(() => app.close());

    const missingApproval = await app.inject({
      method: "POST",
      url: "/commands/validate",
      payload: {
        commandId: "cmd-legacy-launch-no-approval",
        executorId: "exec.legacy.launch",
        params: {
          targetId: "fire-001",
          LaunchWpk: "route0",
          Location: { lon: 119.92, lat: 30.73, hgt: 200 },
        },
      },
    });
    expect(missingApproval.json()).toMatchObject({
      valid: false,
      errors: [expect.objectContaining({ code: "approval_required" })],
    });

    const submitPayload = {
      commandId: "cmd-legacy-launch-001",
      taskGoalId: "tg-legacy-launch-001",
      executorId: "exec.legacy.launch",
      agentId: "plane-1",
      approval: { approved: true, approvedBy: "operator" },
      params: {
        targetId: "fire-001",
        LaunchWpk: "route0",
        Location: {
          lon: 119.92,
          lat: 30.73,
          hgt: 200,
        },
      },
    };

    const firstSubmit = await app.inject({
      method: "POST",
      url: "/commands",
      payload: submitPayload,
    });
    expect(firstSubmit.statusCode).toBe(200);
    expect(firstSubmit.json()).toMatchObject({
      accepted: true,
      commandId: "cmd-legacy-launch-001",
      state: "dynamics_accepted",
      dispatchPlan: {
        adapter: "LegacyPoiCmdAdapter",
        engineEndpoint: "/PoiCmd",
      },
    });

    const secondSubmit = await app.inject({
      method: "POST",
      url: "/commands",
      payload: submitPayload,
    });
    expect(secondSubmit.statusCode).toBe(200);
    expect(secondSubmit.json()).toEqual(firstSubmit.json());

    const poiPosts = fakeHub.requests.filter((request) =>
      request.method === "POST" && request.url === "/PoiCmd",
    );
    expect(poiPosts).toHaveLength(1);
    expect(poiPosts[0]?.body).toEqual({
      agentId: "plane-1",
      parameters: [
        {
          axnKeyword: "wTWpSCUl",
          axnVars: [
            "{\"targetId\":\"fire-001\",\"LaunchWpk\":\"route0\",\"Location\":[\"119.92\",\"30.73\",\"200\",\"0\",\"0\"]}",
          ],
        },
      ],
    });
  });
});
