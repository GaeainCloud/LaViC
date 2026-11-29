import http from "node:http";

import { afterEach, describe, expect, it } from "vitest";

import { OpenAiCompatibleLlmProvider } from "../../src/llm/provider.js";
import type { RuntimeAgentConfig } from "../../src/schemas/runtime.js";

describe("OpenAiCompatibleLlmProvider", () => {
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

  it("maps an agent task to an OpenAI-compatible chat completion call", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      let body = "";
      request.on("data", (chunk) => {
        body += chunk.toString();
      });
      request.on("end", () => {
        const parsed = JSON.parse(body) as { model: string };
        response.setHeader("content-type", "application/json");
        response.end(
          JSON.stringify({
            choices: [
              {
                message: {
                  content: JSON.stringify({
                    proposalId: "proposal_provider_1",
                    agentId: "forest-fire-incident-commander",
                    tickId: 1,
                    type: "command",
                    confidence: 0.8,
                    rationale: `provider called model ${parsed.model}`,
                    actions: [],
                    commands: [],
                    artifacts: [],
                    consumes: ["snapshot"],
                  }),
                },
              },
            ],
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
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "gpt-5-mini",
          reviewer: "gpt-5-mini",
          extractor: "gpt-5-mini",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "forest-fire-incident-commander",
        kind: "dispatcher",
        role: "incident_commander",
        tickHz: 1,
        priority: 95,
        capabilities: ["command.fire_response"],
        inputs: ["proposal.resource_assignment"],
        outputs: ["proposal.dispatch_order"],
        reviewChain: ["forest-fire-safety-reviewer"],
        policyPacks: ["forest-fire-command"],
        dispatchableActions: [],
        allowedCommands: [
          "world.entity.command.action",
          "environment.query.overview",
        ],
        requiredScopes: ["world.write", "environment.read"],
        blackboardView: {
          include: ["platforms", "recentEvents"],
          exclude: [],
        },
        soul: "保守型森林防火协作体。",
        user: "无人机发现火源后派灭火飞机执行灭火任务。",
        tools: "允许 world.entity.command.action。",
        memory: "同一火源不要重复派机。",
        prompt: "你负责批准并下发灭火飞机执行森林防火任务。",
        sourcePath: "/tmp/forest-fire-incident-commander.md",
      },
      scenario: {
        recordSig: "sr_provider_test",
        workspacePath: "/tmp/workspace-forest-fire",
        runtime: {
          recordSig: "sr_provider_test",
          tickHz: 1,
          phases: ["observe"],
          agents: ["forest-fire-incident-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "森林防火优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "森林防火",
          memory: "同一火源不要重复派机。",
          user: "无人机发现火源后派灭火飞机执行灭火任务。",
        },
        agents: [],
        workflows: [],
        plans: [
          {
            name: "forest-fire-suppression.md",
            sourcePath: "/tmp/forest-fire-suppression.md",
            body: "forest fire domain test",
            data: {
              domainRuntime: {
                profile: "forest-fire",
              },
            },
          },
        ],
      },
      snapshot: {
        recordSig: "sr_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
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
        },
      },
      tickId: 1,
      previousTicks: [],
      upstreamProposals: [],
    });

    expect(proposal).toMatchObject({
      proposalId: "proposal_provider_1",
      agentId: "forest-fire-incident-commander",
    });
  });

  it("dedupes LaViC fire detections and exposes named firefighting aircraft in derived context", async () => {
    let capturedBody = "";
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      request.on("data", (chunk) => {
        capturedBody += chunk.toString();
      });
      request.on("end", () => {
        response.setHeader("content-type", "application/json");
        response.end(
          JSON.stringify({
            choices: [
              {
                message: {
                  content: JSON.stringify({
                    proposalId: "proposal_fire_context_1",
                    agentId: "fire-suppression-planner",
                    tickId: 7,
                    type: "command",
                    confidence: 0.7,
                    rationale: "context captured",
                    actions: [],
                    commands: [],
                    artifacts: [],
                    consumes: ["snapshot"],
                  }),
                },
              },
            ],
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
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "gpt-5-mini",
          reviewer: "gpt-5-mini",
          extractor: "gpt-5-mini",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "fire-suppression-planner",
        kind: "custom",
        role: "air_attack_planner",
        tickHz: 1,
        priority: 90,
        capabilities: ["proposal.air_attack_plan"],
        inputs: ["proposal.fire_detection"],
        outputs: ["proposal.air_attack_plan"],
        reviewChain: [],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: [],
        requiredScopes: ["environment.read"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "森林防火协同体。",
        user: "两处火源需要分配灭火飞机。",
        tools: "",
        memory: "同一飞机不能在同一轮重复分配。",
        prompt: "你负责为已确认火源生成灭火计划。",
        sourcePath: "/tmp/fire-suppression-planner.md",
      },
      scenario: {
        recordSig: "sr_lavic_fire_provider_test",
        workspacePath: "/tmp/workspace-forest-fire",
        runtime: {
          recordSig: "sr_lavic_fire_provider_test",
          tickHz: 1,
          phases: ["observe", "plan"],
          agents: ["fire-suppression-planner"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "",
          soul: "",
          tools: "",
          scenario: "森林防火",
          memory: "",
          user: "",
        },
        agents: [],
        workflows: [],
        plans: [
          {
            name: "forest-fire-suppression.md",
            sourcePath: "/tmp/forest-fire-suppression.md",
            body: "forest fire domain test",
            data: {
              domainRuntime: {
                profile: "forest-fire",
              },
            },
          },
        ],
      },
      snapshot: {
        recordSig: "sr_lavic_fire_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_fire_7",
        tickTime: Date.now() / 1000,
        simTime: 21,
        stepFreq: 1,
        platforms: [
          {
            agentId: "233169447719174196",
            id: "233169447719174196",
            agentInstId: "airtanker-01",
            agentName: "运-5灭火飞机 01",
            status: "ready",
            payloadRemaining: 1,
          },
          {
            agentId: "233169447719174198",
            id: "233169447719174198",
            agentInstId: "airtanker-02",
            agentName: "运-5灭火飞机 02",
            status: "ready",
            payloadRemaining: 1,
          },
          {
            agentId: "233169447719174205",
            id: "233169447719174205",
            agentInstId: "uav-01",
            agentName: "大疆巡查无人机 01",
            status: "ready",
          },
        ],
        tracks: [],
        targets: [
          {
            targetId: "233169447719174210",
            type: "fire_source",
            targetName: "德清森林火源 001",
            location: { lon: 119.992, lat: 30.789, hgt: 200 },
            requiredBombs: 2,
          },
          {
            targetId: "233169447719174208",
            type: "fire_source",
            targetName: "德清森林火源 002",
            location: { lon: 119.875, lat: 30.6928, hgt: 200 },
            requiredBombs: 2,
          },
        ],
        formations: [],
        resourceState: [],
        recentEvents: [
          {
            eventId: "evt_fire_001_update",
            type: "target_updated",
            sourceAgentId: "233169447719174205",
            targetId: "233169447719174210",
            location: { lon: 119.992, lat: 30.789, hgt: 200 },
          },
          {
            eventId: "evt_fire_001_duplicate",
            type: "target_updated",
            sourceAgentId: "233169447719174205",
            entityId: "233169447719174210",
            position: { lon: 119.992, lat: 30.789, hgt: 200 },
          },
          {
            eventId: "evt_fire_002_payload",
            type: "target_detected",
            payload: {
              sourceAgentId: "233169447719174205",
              targetId: "233169447719174208",
              location: { lon: 119.875, lat: 30.6928, hgt: 200 },
            },
          },
        ],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 7,
      previousTicks: [],
      upstreamProposals: [],
    });

    const requestPayload = JSON.parse(capturedBody) as {
      messages: Array<{ role: string; content: string }>;
    };
    const user = JSON.parse(
      requestPayload.messages.find((message) => message.role === "user")?.content ?? "{}",
    ) as {
      derivedContext?: {
        fireDetections?: Array<{ fireSourceId: string }>;
        availableAircraft?: Array<{ agentId: string }>;
      };
    };

    expect(user.derivedContext?.fireDetections?.map((detection) => detection.fireSourceId)).toEqual([
      "233169447719174210",
      "233169447719174208",
    ]);
    expect(user.derivedContext?.availableAircraft?.map((aircraft) => aircraft.agentId)).toEqual([
      "233169447719174196",
      "233169447719174198",
    ]);
  });

  it("recovers malformed minimax-style json with a stray object delimiter", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content:
                  '<think>planner scratchpad</think>\n\n' +
                  '{"proposalId":"prop_strike_1","agentId":"red-strike-commander","tickId":2,' +
                  '"type":"strike_command","confidence":0.95,"rationale":"target detected",' +
                  '"actions":["飞控剖面保持"],"commands":[' +
                  '{"name":"world.entity.command.action","payload":{"agent_id":"232536331249811457","action":"Heading","params":{"heading":110}}},' +
                  '{"name":"world.entity.command.action","payload":{"agent_id":"232536331249811457","action":"Height","params":{"height":5000}}},' +
                  '{"name":"world.entity.command.action","payload":{"agent_id":"232536331249811457","action":"Speed","params":{"speed":500}}},' +
                  '{"name":"world.entity.command.action","payload":{"agent_id":"232536331249811459","action":"wTWpSCUl","params":{"Location":{"lon":120.2053778,"lat":23.4921863,"hgt":0},"LaunchWpk":"route0"}}}],' +
                  '{"artifacts":[],"consumes":["232536331249811459","232536331249811464"]}}',
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
        ],
        tracks: [
          {
            targetId: "232536331249811464",
            sourceAgentId: "232536331249811457",
          },
        ],
        targets: [
          {
            targetId: "232536331249811464",
            lon: 120.2053778,
            lat: 23.4921863,
            height: 0,
          },
        ],
        formations: [],
        resourceState: [],
        recentEvents: [
          {
            eventType: "target_detected",
            targetId: "232536331249811464",
          },
        ],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 2,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal) || !("consumes" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands.length).toBeGreaterThanOrEqual(4);
    expect(
      proposal.commands.some(
        (command) =>
          command.name === "world.entity.command.action" &&
          command.payload.agent_id === "232536331249811459" &&
          command.payload.action === "wTWpSCUl",
      ),
    ).toBe(true);
    expect(proposal.consumes).toEqual([
      "232536331249811459",
      "232536331249811464",
    ]);
  });

  it("normalizes shorthand minimax command formats into world.entity.command.action", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_short_1",
                  agentId: "232536331249811457",
                  tickId: 2,
                  type: "strike_command",
                  confidence: 0.95,
                  rationale: "target detected",
                  actions: [],
                  commands: [
                    {
                      entity: "232536331249811457",
                      action: "Heading",
                      params: { value: 110 },
                    },
                    {
                      entityId: "232536331249811457",
                      action: "SetHeight",
                      params: { value: 5000 },
                    },
                    'world.entity.command.action:{"entity":"232536331249811459","action":"wTWpSCUl","params":{"Location":[120.2053778,23.4921863,0],"LaunchWpk":"route0"}}',
                  ],
                  artifacts: [],
                  consumes: ["232536331249811459"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_short_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_short_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_short_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 2,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands).toHaveLength(3);
    expect(proposal.commands[0]).toMatchObject({
      name: "world.entity.command.action",
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: {
          heading: 110,
        },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: {
          height: 5000,
        },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        agent_id: "232536331249811459",
        action: "wTWpSCUl",
      },
    });
  });

  it("expands merged flying commands and target-style command envelopes", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_expand_1",
                  agentId: "232536331249811457",
                  tickId: 3,
                  type: "strike_command",
                  confidence: 0.95,
                  rationale: "target detected",
                  actions: [],
                  commands: [
                    {
                      entity: "232536331249811457",
                      action: "flying",
                      params: { Heading: 110, Height: 5000, Speed: 500 },
                    },
                    {
                      entity: "world.entity.command.action",
                      action: "wTWpSCUl",
                      target: "232536331249811459",
                      params: {
                        Location: { lon: 120.2053778, lat: 23.4921863, height: 0 },
                        LaunchWpk: "route0",
                      },
                    },
                  ],
                  artifacts: [],
                  consumes: ["232536331249811459"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_expand_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_expand_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_expand_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 3,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands.length).toBeGreaterThanOrEqual(3);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
    expect(proposal.commands[3]).toMatchObject({
      payload: {
        agent_id: "232536331249811459",
        action: "wTWpSCUl",
      },
    });
  });

  it("normalizes string assignment commands with setFlightCtrl into standard flight commands", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_string_flight_1",
                  agentId: "232536331249811457",
                  tickId: 4,
                  type: "strike_command",
                  confidence: 0.92,
                  rationale: "maintain profile and strike detected target",
                  actions: [],
                  commands: [
                    "world.entity.command.action:agentId=232536331249811457,action=setFlightCtrl,params={Heading:110,Height:5000,Speed:500}",
                    "world.entity.command.action:agentId=232536331249811459,action=wTWpSCUl,params={Location:\"120.2053778,23.4921863,0\",LaunchWpk:\"route0\"}",
                  ],
                  artifacts: [],
                  consumes: ["232536331249811459", "232536331249811464"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_string_flight_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_string_flight_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_string_flight_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 4,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands.length).toBeGreaterThanOrEqual(3);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
    expect(proposal.commands[3]).toMatchObject({
      payload: {
        agent_id: "232536331249811459",
        action: "wTWpSCUl",
        params: {
          LaunchWpk: "route0",
          Location: { lon: 120.2053778, lat: 23.4921863, hgt: 0 },
        },
      },
    });
  });

  it("normalizes wrapped world.entity.command.action envelopes returned by minimax", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_wrapped_command_1",
                  agentId: "232536331249811457",
                  tickId: 5,
                  type: "strike_command",
                  confidence: 0.91,
                  rationale: "wrapped command envelopes",
                  actions: [],
                  commands: [
                    {
                      "world.entity.command.action": {
                        entityId: "232536331249811457",
                        action: "setFlightControl",
                        params: { Heading: 110, Height: 5000, Speed: 500 },
                      },
                    },
                    {
                      "world.entity.command.action": {
                        entityId: "232536331249811460",
                        action: "wTWpSCUl",
                        params: {
                          Location: {
                            lon: 120.2053778,
                            lat: 23.4921863,
                            height: 0,
                          },
                          LaunchWpk: "route0",
                        },
                      },
                    },
                  ],
                  artifacts: [],
                  consumes: ["232536331249811460", "232536331249811464"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_wrapped_command_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_wrapped_command_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_wrapped_command_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
          { agentId: "232536331249811460", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 5,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands.length).toBeGreaterThanOrEqual(3);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
    expect(proposal.commands[3]).toMatchObject({
      payload: {
        agent_id: "232536331249811460",
        action: "wTWpSCUl",
      },
    });
  });

  it("normalizes pipe-delimited world.entity.command.action strings returned by minimax", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_pipe_command_1",
                  agentId: "232536331249811457",
                  tickId: 6,
                  type: "strike_command",
                  confidence: 0.9,
                  rationale: "pipe separated minimax command output",
                  actions: [],
                  commands: [
                    "world.entity.command.action|entity=232536331249811457|action=Heading|params={\"value\":110}",
                    "world.entity.command.action|entity=232536331249811457|action=Height|params={\"value\":5000}",
                    "world.entity.command.action|entity=232536331249811457|action=Speed|params={\"value\":500}",
                    "world.entity.command.action|entity=232536331249811459|action=wTWpSCUl|params={\"Location\":{\"lon\":120.2902859,\"lat\":23.271775,\"height\":0},\"LaunchWpk\":\"route0\"}",
                  ],
                  artifacts: [],
                  consumes: ["232536331249811459", "232536331249811458"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_pipe_command_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_pipe_command_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_pipe_command_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 6,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands.length).toBeGreaterThanOrEqual(3);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
  });

  it("normalizes stringified json command objects returned by minimax", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_stringified_json_1",
                  agentId: "232536331249811457",
                  tickId: 7,
                  type: "strike_command",
                  confidence: 0.94,
                  rationale: "stringified json command array",
                  actions: [],
                  commands: [
                    "{\"entityId\":\"232536331249811457\",\"action\":\"SetHeading\",\"params\":{\"Heading\":110}}",
                    "{\"entityId\":\"232536331249811457\",\"action\":\"SetHeight\",\"params\":{\"Height\":5000}}",
                    "{\"entityId\":\"232536331249811457\",\"action\":\"SetSpeed\",\"params\":{\"Speed\":500}}",
                    "{\"entityId\":\"232536331249811461\",\"action\":\"wTWpSCUl\",\"params\":{\"Location\":[120.1905968,23.4213745,4.99],\"LaunchWpk\":\"route0\"}}",
                  ],
                  artifacts: [],
                  consumes: ["232536331249811461", "232536331249811464"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_stringified_json_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_stringified_json_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_stringified_json_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
          { agentId: "232536331249811461", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 7,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands).toHaveLength(4);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
    expect(proposal.commands[3]).toMatchObject({
      payload: {
        agent_id: "232536331249811461",
        action: "wTWpSCUl",
        params: {
          LaunchWpk: "route0",
          Location: { lon: 120.1905968, lat: 23.4213745, hgt: 4.99 },
        },
      },
    });
  });

  it("recovers duplicated commands keys and flight wrappers from minimax output", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content:
                  '<think>planner scratchpad</think>\n' +
                  '{"proposalId":"prop_strike_duplicate_1","agentId":"232536331249811457","tickId":1,' +
                  '"type":"strike_command","confidence":0.95,"rationale":"target detected",' +
                  '"actions":["world.entity.command.action"],"commands":[' +
                  '{"action":"world.entity.command.action","entityId":"232536331249811457","params":{"CommandType":"flight","Heading":110,"Height":5000,"Speed":500}},' +
                  '{"action":"world.entity.command.action","entityId":"232536331249811459","params":{"CommandType":"strike","Action":"wTWpSCUl","Location":{"lon":120.2902859,"lat":23.271775,"height":0},"LaunchWpk":"route0","targetId":"232536331249811458"}}],' +
                  '"commands":{"action":"world.entity.command.action","entityId":"232536331249811457","params":{"Heading":110}},"artifacts":[],"consumes":[]}',
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_duplicate_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_duplicate_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_duplicate_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [
          { targetId: "232536331249811458", sourceAgentId: "232536331249811457", targetName: "test-target", targetType: "bunker", lon: 120.29, lat: 23.27, height: 0 },
        ],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 1,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands).toHaveLength(4);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
    expect(proposal.commands[3]).toMatchObject({
      payload: {
        agent_id: "232536331249811459",
        action: "wTWpSCUl",
        params: {
          targetId: "232536331249811458",
          LaunchWpk: "route0",
        },
      },
    });
  });

  it("normalizes lowercase flightControl wrappers into Heading Height Speed commands", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_lowercase_flight_1",
                  agentId: "232536331249811457",
                  tickId: 2,
                  type: "flight_control",
                  confidence: 0.95,
                  rationale: "maintain profile",
                  actions: [],
                  commands: [
                    {
                      action: "world.entity.command.action",
                      entityId: "232536331249811457",
                      params: {
                        commandType: "flightControl",
                        Heading: 110,
                        Height: 5000,
                        Speed: 500,
                      },
                    },
                  ],
                  artifacts: [],
                  consumes: [],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_lowercase_flight_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_lowercase_flight_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_lowercase_flight_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 2,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands).toHaveLength(3);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
  });

  it("normalizes KeepRoute aliases and simple flight schemes into standard flight commands", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_keep_route_1",
                  agentId: "232536331249811457",
                  tickId: 2,
                  type: "command",
                  confidence: 0.95,
                  rationale: "maintain profile and strike",
                  actions: [
                    {
                      entity: "232536331249811457",
                      action: "KeepRoute",
                      params: { Heading: 110, Height: 5000, Speed: 500 },
                    },
                  ],
                  commands: [
                    {
                      commandName: "world.entity.command.action",
                      agentId: "232536331249811457",
                      params: {
                        ControlScheme: "Simple",
                        Heading: 110,
                        Height: 5000,
                        Speed: 500,
                      },
                    },
                    {
                      entity: "232536331249811459",
                      action: "wTWpSCUl",
                      params: {
                        Location: "120.2902859,23.271775,0",
                        LaunchWpk: "route0",
                        TargetId: "232536331249811458",
                      },
                    },
                  ],
                  artifacts: [],
                  consumes: ["232536331249811459"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_keep_route_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_keep_route_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_keep_route_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [
          { targetId: "232536331249811458", sourceAgentId: "232536331249811457", targetName: "test-target", targetType: "bunker", lon: 120.29, lat: 23.27, height: 0 },
        ],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 2,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands).toHaveLength(4);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
    expect(proposal.commands[3]).toMatchObject({
      payload: {
        agent_id: "232536331249811459",
        action: "wTWpSCUl",
        params: {
          targetId: "232536331249811458",
          LaunchWpk: "route0",
        },
      },
    });
  });

  it("normalizes inline Heading Height Speed assignments into standard flight commands", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "prop_strike_inline_assignments_1",
                  agentId: "232536331249811457",
                  tickId: 2,
                  type: "command",
                  confidence: 0.95,
                  rationale: "maintain profile",
                  actions: [],
                  commands: [
                    {
                      entityId: "232536331249811457",
                      action: "Heading=110",
                    },
                    {
                      entityId: "232536331249811457",
                      action: "Height=5000",
                    },
                    {
                      entityId: "232536331249811457",
                      action: "Speed=500",
                    },
                  ],
                  artifacts: [],
                  consumes: [],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_inline_assignments_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_inline_assignments_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_inline_assignments_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811457", status: "loaded", role: "aircraft" },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 2,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal.commands).toHaveLength(3);
    expect(proposal.commands[0]).toMatchObject({
      payload: {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
    });
    expect(proposal.commands[1]).toMatchObject({
      payload: {
        action: "Height",
        params: { height: 5000 },
      },
    });
    expect(proposal.commands[2]).toMatchObject({
      payload: {
        action: "Speed",
        params: { speed: 500 },
      },
    });
  });

  it("normalizes reviewer approvedCommands envelopes without losing the original payload", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  tickId: 2,
                  approvedActions: [],
                  approvedCommands: [
                    {
                      name: "world.entity.command.action",
                      commandId: "cmd_review_env_1",
                      envelope: {
                        agent_id: "232536331249811459",
                        action: "wTWpSCUl",
                        params: {
                          targetId: "232536331249811458",
                          LaunchWpk: "route0",
                          Location: {
                            lon: 120.2902859,
                            lat: 23.271775,
                            hgt: 0,
                          },
                        },
                      },
                    },
                  ],
                  rejectedActions: [],
                  notes: ["approve strike"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const review = await provider.runTask({
      kind: "review",
      agent: {
        agentId: "strike-reviewer",
        kind: "reviewer",
        role: "strike_safety_reviewer",
        tickHz: 1,
        priority: 95,
        capabilities: ["review.proposal"],
        inputs: ["proposal.red_strike"],
        outputs: ["review.red_strike"],
        reviewChain: [],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: [],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击审核器。",
        user: "审核红机打击命令。",
        tools: "允许 world.entity.command.action。",
        memory: "一目标一弹。",
        prompt: "你负责审核红方打击机打击目标。",
        sourcePath: "/tmp/strike-reviewer.md",
      },
      scenario: {
        recordSig: "sr_strike_review_envelope_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_review_envelope_provider_test",
          tickHz: 1,
          phases: ["review"],
          agents: ["strike-reviewer"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_review_envelope_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 0,
        stepFreq: 1,
        platforms: [
          { agentId: "232536331249811459", status: "ready", role: "mounted_asset" },
        ],
        tracks: [],
        targets: [
          { targetId: "232536331249811458", sourceAgentId: "232536331249811457", targetName: "test-target", targetType: "bunker", lon: 120.29, lat: 23.27, height: 0 },
        ],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 2,
      proposals: [],
    });

    if (!("approvedCommands" in review)) {
      throw new Error("expected review response");
    }

    expect(review.approvedCommands).toHaveLength(1);
    expect(review.approvedCommands[0]).toMatchObject({
      commandId: "cmd_review_env_1",
      payload: {
        agent_id: "232536331249811459",
        action: "wTWpSCUl",
        params: {
          targetId: "232536331249811458",
          LaunchWpk: "route0",
        },
      },
    });
  });

  it("sends compact dynamic state instead of full agent and snapshot payloads", async () => {
    let capturedBody = "";
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      request.on("data", (chunk) => {
        capturedBody += chunk.toString();
      });
      request.on("end", () => {
        response.setHeader("content-type", "application/json");
        response.end(
          JSON.stringify({
            choices: [
              {
                message: {
                  content: JSON.stringify({
                    proposalId: "proposal_compact_1",
                    agentId: "red-strike-commander",
                    tickId: 5,
                    type: "command",
                    confidence: 0.8,
                    rationale: "maintain profile",
                    actions: [],
                    commands: [],
                    artifacts: [],
                    consumes: ["snapshot"],
                  }),
                },
              },
            ],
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
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "感知到目标后执行一目标一弹打击。",
        tools: "允许 world.entity.command.action。",
        memory: "导弹按顺序使用。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_compact_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_compact_provider_test",
          tickHz: 1,
          phases: ["detect", "engage"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "发现目标后用导弹发射。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_compact_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 12,
        stepFreq: 1,
        platforms: [
          {
            agentId: "232536331249811457",
            status: "loaded",
            role: "aircraft",
            position: { lon: 120.16, lat: 23.4, hgt: 200 },
          },
        ],
        tracks: [
          {
            targetId: "232536331249811464",
            sourceAgentId: "232536331249811457",
            distance: 11246,
            lon: 120.2053778,
            lat: 23.4921863,
            height: 0,
            raw: { noisy: true, summary: "should not be sent" },
          },
        ],
        targets: [],
        formations: [],
        resourceState: [
          {
            agentId: "232536331249811457",
            sensingInfoCount: 1,
            source: "SensingAgentQueryRunning",
          },
        ],
        recentEvents: [
          {
            eventType: "event_summary",
            eventId: "evt-1",
            summary: "very large event summary that should be omitted",
          },
          {
            eventType: "target_detected",
            eventId: "evt-2",
            sourceAgentId: "232536331249811457",
            targetId: "232536331249811464",
            summary: "target detected",
          },
        ],
        commandAcks: [
          {
            commandId: "cmd_1",
            status: "APPLIED",
            handledBy: "hub.http",
            errors: [{ message: "large error payload" }],
          },
        ],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 5,
      previousTicks: [
        {
          tickId: 4,
          proposals: [
            {
              proposalId: "proposal_prev",
              agentId: "red-strike-commander",
              tickId: 4,
              type: "command",
              confidence: 0.9,
              rationale: "previous rationale",
              actions: [],
              commands: [
                {
                  commandId: "cmd_prev",
                  actor: {
                    actorId: "red-strike-commander",
                    actorType: "agent",
                    roles: ["air_ground_strike_commander"],
                    scopes: ["environment.read", "control.write"],
                    sourceAdapter: "runtime-agent",
                  },
                  name: "world.entity.command.action",
                  version: "v1",
                  execution: {
                    dryRun: false,
                    idempotencyKey: "prev",
                    priority: "high",
                  },
                  payload: {
                    agent_id: "232536331249811457",
                    action: "Heading",
                    params: {
                      heading: 110,
                    },
                  },
                },
              ],
              artifacts: [],
              consumes: ["snapshot"],
            },
          ],
          reviewDecision: {
            tickId: 4,
            approvedActions: [],
            approvedCommands: [],
            rejectedActions: [],
            notes: ["previous note"],
          },
          dispatchResult: {
            recordSig: "sr_compact_provider_test",
            tickId: 4,
            results: [
              {
                commandId: "cmd_prev",
                status: "APPLIED",
                handledBy: "hub.http",
                errors: [],
              },
            ],
          },
        },
      ],
      upstreamProposals: [],
    });

    const requestPayload = JSON.parse(capturedBody) as {
      messages: Array<{ role: string; content: string }>;
    };
    const system = requestPayload.messages.find(
      (message) => message.role === "system",
    )?.content;
    const user = requestPayload.messages.find(
      (message) => message.role === "user",
    )?.content;

    expect(system).toContain("Agent指令");
    expect(system).not.toContain("Allowed tools:");
    expect(user).toContain("\"state\"");
    expect(user).toContain("\"history\"");
    expect(user).not.toContain("\"sourcePath\"");
    expect(user).not.toContain("\"event_summary\"");
    expect(user).not.toContain("\"previousTicks\"");
    expect(user).not.toContain("\"raw\"");
    expect(user).not.toContain("very large event summary");
  });

  it("normalizes nested worldEntity DISPATCH_PLATFORM output into canonical strike flight-profile commands", async () => {
    const server = http.createServer((request, response) => {
      if (request.method !== "POST" || request.url !== "/chat/completions") {
        response.statusCode = 404;
        response.end();
        return;
      }

      response.setHeader("content-type", "application/json");
      response.end(
        JSON.stringify({
          choices: [
            {
              message: {
                content: JSON.stringify({
                  proposalId: "proposal_dispatch_platform_strike",
                  agentId: "red-strike-commander",
                  tickId: 1,
                  type: "command",
                  confidence: 0.6,
                  rationale: "maintain requested profile",
                  actions: [],
                  commands: [
                    {
                      worldEntity: {
                        command: {
                          action: "DISPATCH_PLATFORM",
                          agentId: "232536331249811457",
                          heading: 110,
                          height: 3000,
                          speed: 300,
                        },
                      },
                    },
                  ],
                  artifacts: [],
                  consumes: ["snapshot"],
                }),
              },
            },
          ],
        }),
      );
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);

    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const provider = new OpenAiCompatibleLlmProvider({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: {
        baseUrl: "http://127.0.0.1:3013",
        requestTimeoutMs: 1000,
        reconnectDelayMs: 1000,
      },
      runtime: {
        defaultTickHz: 1,
        snapshotCacheMs: 300,
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
      models: {
        defaults: {
          planner: "MiniMax-M2.1",
          reviewer: "MiniMax-M2.1",
          extractor: "MiniMax-M2.1",
        },
      },
      llm: {
        provider: "openai-compatible",
        baseUrl: `http://127.0.0.1:${address.port}`,
        apiKeyEnv: "OPENAI_API_KEY",
        apiKey: "test-key",
        temperature: 0.1,
      },
      logging: {
        level: "info",
        auditFilePath: "/tmp/runtime-agent-provider.audit",
      },
      workspaces: {
        root: "/tmp",
      },
    } satisfies RuntimeAgentConfig);

    const proposal = await provider.runTask({
      kind: "proposal",
      agent: {
        agentId: "red-strike-commander",
        kind: "custom",
        role: "air_ground_strike_commander",
        tickHz: 1,
        priority: 90,
        capabilities: ["observe.runtime_snapshot", "propose.strike_action"],
        inputs: ["world.snapshot"],
        outputs: ["proposal.red_strike"],
        reviewChain: ["strike-reviewer"],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: ["world.entity.command.action"],
        requiredScopes: ["environment.read", "control.write"],
        blackboardView: {
          include: [],
          exclude: [],
        },
        soul: "保守型空地打击决策器。",
        user: "红方战机指令速度 300，指令航向 110，指令高度 3000。",
        tools: "允许 world.entity.command.action。",
        memory: "未发现目标前保持固定飞行剖面。",
        prompt: "你负责红方打击机打击目标。",
        sourcePath: "/tmp/red-strike-commander.md",
      },
      scenario: {
        recordSig: "sr_strike_dispatch_platform_provider_test",
        workspacePath: "/tmp/workspace-strike",
        runtime: {
          recordSig: "sr_strike_dispatch_platform_provider_test",
          tickHz: 1,
          phases: ["search", "detect", "strike"],
          agents: ["red-strike-commander"],
          workflows: ["default"],
          defaults: {
            proposalTimeoutMs: 300,
            reviewTimeoutMs: 150,
          },
        },
        rules: {
          agents: "高风险动作需要 reviewer。",
          soul: "空地打击优先。",
          tools: "允许 world.entity.command.action。",
          scenario: "空战指令控制打击",
          memory: "一目标一弹。",
          user: "红方战机指令速度 300，指令航向 110，指令高度 3000。",
        },
        agents: [],
        workflows: [],
      },
      snapshot: {
        recordSig: "sr_strike_dispatch_platform_provider_test",
        sessionId: "cli_session_1",
        schemaVersion: "v1",
        snapshotRef: "snap_1",
        tickTime: Date.now() / 1000,
        simTime: 1,
        stepFreq: 1,
        platforms: [
          {
            agentId: "232536331249811457",
            status: "loaded",
          },
        ],
        tracks: [],
        targets: [],
        formations: [],
        resourceState: [],
        recentEvents: [],
        commandAcks: [],
        health: {
          gaeactor: "ready",
        },
      },
      tickId: 1,
      previousTicks: [],
      upstreamProposals: [],
    });

    if (!("commands" in proposal)) {
      throw new Error("expected proposal response");
    }

    expect(proposal).toMatchObject({
      agentId: "red-strike-commander",
    });
    expect(proposal.commands).toHaveLength(3);
    expect(proposal.commands.map((command) => command.payload)).toEqual([
      {
        agent_id: "232536331249811457",
        action: "Heading",
        params: { heading: 110 },
      },
      {
        agent_id: "232536331249811457",
        action: "Height",
        params: { height: 3000 },
      },
      {
        agent_id: "232536331249811457",
        action: "Speed",
        params: { speed: 300 },
      },
    ]);
  });
});
