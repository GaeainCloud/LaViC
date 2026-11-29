import { renderDecisionCenterPage } from "./decision-center-page.js";
import { open, readFile } from "node:fs/promises";

import { z } from "zod";
import type { FastifyInstance } from "fastify";
import WebSocket from "ws";
import protobuf from "protobufjs";

import { renderDecisionTracePage } from "./decision-trace-page.js";
import { renderCommandCenterPage } from "./command-center-page.js";
import { discoverV1ControlPlaneFromProc } from "../../control-plane/v1-discovery.js";
import { resolveLlmDebugFilePath } from "../../llm/provider.js";
import type { RuntimeManager } from "../../runtime/runtime-manager.js";

const scenarioLoadSchema = z.object({
  recordSig: z.string().min(1),
  workspacePath: z.string().min(1),
});

const sessionStartSchema = z.object({
  recordSig: z.string().min(1),
  workflow: z.string().min(1).default("default"),
  mode: z.enum(["observe", "decide"]).default("observe"),
  autoWorldTick: z.boolean().default(true),
  autoDecision: z.boolean().default(false),
  autoSchedule: z.boolean().optional(),
});

const sessionStartDecisionSchema = z.object({
  recordSig: z.string().min(1),
  runOnce: z.boolean().default(true),
});

const sessionStopSchema = z.object({
  recordSig: z.string().min(1),
});

const configUpdateSchema = z.object({
  provider: z.enum(["mock", "openai-compatible"]).optional(),
  baseUrl: z.string().min(1).optional(),
  apiKey: z.string().min(1).optional(),
  temperature: z.number().min(0).max(2).optional(),
  planner: z.string().min(1).optional(),
  reviewer: z.string().min(1).optional(),
});

const todoTriggerSchema = z.discriminatedUnion("type", [
  z.object({ type: z.literal("immediate") }),
  z.object({
    type: z.literal("on_event"),
    eventTypes: z.array(z.string().min(1)).default([]),
  }),
  z.object({
    type: z.literal("on_tick"),
    everyTicks: z.number().int().positive().default(1),
  }),
  z.object({
    type: z.literal("on_blackboard_change"),
    blackboardRegion: z.string().min(1),
    blackboardKey: z.string().min(1).optional(),
    minRevision: z.number().int().nonnegative().optional(),
  }),
]);

const todoStateSchema = z.enum([
  "pending",
  "assigned",
  "in_progress",
  "completed",
  "blocked",
  "cancelled",
]);

const todoCreateSchema = z.object({
  todoId: z.string().min(1).optional(),
  title: z.string().min(1),
  description: z.string().min(1).optional(),
  state: todoStateSchema.optional(),
  goalId: z.string().min(1).optional(),
  executorId: z.string().min(1),
  executorParams: z.record(z.string(), z.unknown()).default({}),
  priority: z.number().default(0),
  dependsOn: z.array(z.string().min(1)).default([]),
  trigger: todoTriggerSchema.default({ type: "immediate" }),
  blockedReason: z.string().min(1).optional(),
  pendingReason: z.string().min(1).optional(),
  waitingDependencyIds: z.array(z.string().min(1)).optional(),
});

const todoUpdateSchema = todoCreateSchema
  .partial()
  .omit({ todoId: true });

const LLM_DEBUG_TAIL_BYTES = 2 * 1024 * 1024;

async function readRecentTextFile(filePath: string, maxBytes = LLM_DEBUG_TAIL_BYTES) {
  const file = await open(filePath, "r").catch(() => null);
  if (!file) {
    return "";
  }
  try {
    const stats = await file.stat();
    const length = Math.min(stats.size, maxBytes);
    const buffer = Buffer.alloc(length);
    await file.read(buffer, 0, length, stats.size - length);
    return buffer.toString("utf8");
  } finally {
    await file.close();
  }
}

export async function registerHttpRoutes(
  app: FastifyInstance<any, any, any, any, any>,
  runtimeManager: RuntimeManager,
) {
  app.get("/runtime/decision-trace", async (_request, reply) => {
    reply.type("text/html; charset=utf-8");
    return renderDecisionTracePage();
  });

  app.get("/runtime/command-center", async (_request, reply) => {
    reply.type("text/html; charset=utf-8");
    return renderDecisionCenterPage();
  });

  app.get("/runtime/command-center/legacy", async (_request, reply) => {
    reply.type("text/html; charset=utf-8"); return renderCommandCenterPage();
  });

  app.get("/health", async () => ({
    status: "ok",
  }));

  app.get("/api/runtime/sessions", async () => runtimeManager.listSessions());

  app.post("/api/runtime/scenarios/load", async (request, reply) => {
    try {
      const body = scenarioLoadSchema.parse(request.body);
      return await runtimeManager.loadScenario(body);
    } catch (error) {
      reply.code(400);
      return {
        error: (error as Error).message,
      };
    }
  });

  app.post("/api/runtime/scenarios/:recordSig/init", async (request, reply) => {
    try {
      const params = z
        .object({ recordSig: z.string().min(1) })
        .parse(request.params);
      return await runtimeManager.initializeScenario(params);
    } catch (error) {
      reply.code(400);
      return { error: (error as Error).message };
    }
  });

  app.get("/api/runtime/workspaces", async (_request, reply) => {
    try {
      return await runtimeManager.listAvailableWorkspaces();
    } catch (error) {
      reply.code(500);
      return { error: (error as Error).message };
    }
  });

  app.post("/api/runtime/sessions/start", async (request, reply) => {
    try {
      const body = sessionStartSchema.parse(request.body);
      return await runtimeManager.startSession(body);
    } catch (error) {
      reply.code(400);
      return {
        error: (error as Error).message,
      };
    }
  });

  app.post("/api/runtime/sessions/start-decision", async (request, reply) => {
    try {
      const body = sessionStartDecisionSchema.parse(request.body);
      return await runtimeManager.startDecision(body);
    } catch (error) {
      reply.code(400);
      return {
        error: (error as Error).message,
      };
    }
  });

  app.post("/api/runtime/sessions/stop", async (request, reply) => {
    try {
      const body = sessionStopSchema.parse(request.body);
      return await runtimeManager.stopSession(body);
    } catch (error) {
      reply.code(404);
      return {
        error: (error as Error).message,
      };
    }
  });

  app.get("/api/runtime/sessions/:recordSig/state", async (request, reply) => {
    try {
      const params = z
        .object({
          recordSig: z.string().min(1),
        })
        .parse(request.params);
      return runtimeManager.getSessionState(params.recordSig);
    } catch (error) {
      reply.code(404);
      return {
        error: (error as Error).message,
      };
    }
  });

  app.get(
    "/api/runtime/sessions/:recordSig/blackboard",
    async (request, reply) => {
      try {
        const params = z
          .object({ recordSig: z.string().min(1) })
          .parse(request.params);
        const query = z
          .object({ region: z.string().optional() })
          .parse(request.query ?? {});
        return runtimeManager.getBlackboardState(params.recordSig, query.region);
      } catch (error) {
        reply.code(404);
        return { error: (error as Error).message };
      }
    },
  );

  app.get(
    "/api/runtime/sessions/:recordSig/todos",
    async (request, reply) => {
      try {
        const params = z
          .object({ recordSig: z.string().min(1) })
          .parse(request.params);
        return runtimeManager.getTodoState(params.recordSig);
      } catch (error) {
        reply.code(404);
        return { error: (error as Error).message };
      }
    },
  );

  app.get(
    "/api/runtime/sessions/:recordSig/task-goals",
    async (request, reply) => {
      try {
        const params = z
          .object({ recordSig: z.string().min(1) })
          .parse(request.params);
        return await runtimeManager.refreshTaskGoalState(params.recordSig);
      } catch (error) {
        reply.code(404);
        return { error: (error as Error).message };
      }
    },
  );

  app.get(
    "/api/runtime/sessions/:recordSig/executors",
    async (request, reply) => {
      try {
        const params = z
          .object({ recordSig: z.string().min(1) })
          .parse(request.params);
        return await runtimeManager.refreshExecutorState(params.recordSig);
      } catch (error) {
        reply.code(404);
        return { error: (error as Error).message };
      }
    },
  );

  app.get(
    "/api/runtime/sessions/:recordSig/slow-decision",
    async (request, reply) => {
      try {
        const params = z
          .object({ recordSig: z.string().min(1) })
          .parse(request.params);
        return runtimeManager.getSlowDecisionState(params.recordSig);
      } catch (error) {
        reply.code(404);
        return { error: (error as Error).message };
      }
    },
  );

  app.post(
    "/api/runtime/sessions/:recordSig/todos",
    async (request, reply) => {
      try {
        const params = z
          .object({ recordSig: z.string().min(1) })
          .parse(request.params);
        const body = todoCreateSchema.parse(request.body);
        return runtimeManager.createTodo(params.recordSig, body);
      } catch (error) {
        reply.code(400);
        return { error: (error as Error).message };
      }
    },
  );

  app.put(
    "/api/runtime/sessions/:recordSig/todos/:todoId",
    async (request, reply) => {
      try {
        const params = z
          .object({
            recordSig: z.string().min(1),
            todoId: z.string().min(1),
          })
          .parse(request.params);
        const body = todoUpdateSchema.parse(request.body);
        return runtimeManager.updateTodo(params.recordSig, params.todoId, body);
      } catch (error) {
        reply.code(400);
        return { error: (error as Error).message };
      }
    },
  );

  app.get(
    "/api/runtime/sessions/:recordSig/ticks",
    async (request, reply) => {
      try {
        const params = z
          .object({
            recordSig: z.string().min(1),
          })
          .parse(request.params);
        const query = z
          .object({
            limit: z.coerce.number().int().positive().max(50).optional(),
          })
          .parse(request.query ?? {});
        return runtimeManager.getRecentTickSummaries(
          params.recordSig,
          query.limit ?? 20,
        );
      } catch (error) {
        reply.code(404);
        return {
          error: (error as Error).message,
        };
      }
    },
  );

  app.get(
    "/api/runtime/sessions/:recordSig/ticks/:tickId",
    async (request, reply) => {
      try {
        const params = z
          .object({
            recordSig: z.string().min(1),
            tickId: z.coerce.number().int().nonnegative(),
          })
          .parse(request.params);
        return runtimeManager.getTickDetail(params.recordSig, params.tickId);
      } catch (error) {
        reply.code(404);
        return {
          error: (error as Error).message,
        };
      }
    },
  );

  app.get("/api/runtime/sessions/:recordSig/events", async (request, reply) => {
    try {
      const params = z
        .object({
          recordSig: z.string().min(1),
        })
        .parse(request.params);
      const query = z
        .object({
          limit: z.coerce.number().int().positive().max(50).optional(),
        })
        .parse(request.query ?? {});
      return runtimeManager.getSessionEvents(params.recordSig, query.limit ?? 20);
    } catch (error) {
      reply.code(404);
      return {
        error: (error as Error).message,
      };
    }
  });

  app.get("/api/runtime/debug/llm", async (request, reply) => {
    try {
      const query = z
        .object({
          recordSig: z.string().min(1).optional(),
          tickId: z.coerce.number().int().nonnegative().optional(),
          traceId: z.string().min(1).optional(),
          stage: z.string().min(1).optional(),
          limit: z.coerce.number().int().positive().max(200).optional(),
          tailBytes: z.coerce.number().int().positive().max(64 * 1024 * 1024).optional(),
        })
        .parse(request.query ?? {});
      const filePath = resolveLlmDebugFilePath();
      if (!filePath) {
        return {
          enabled: false,
          filePath: null,
          entries: [],
        };
      }

      const tailBytes = query.tailBytes ?? LLM_DEBUG_TAIL_BYTES;
      const content = await readRecentTextFile(filePath, tailBytes);
      const entries = content
        .split("\n")
        .map((line) => line.trim())
        .filter((line) => line.length > 0)
        .flatMap((line) => {
          try {
            return [JSON.parse(line) as Record<string, unknown>];
          } catch {
            return [];
          }
        })
        .filter((entry) => {
          if (
            query.recordSig &&
            entry.recordSig !== query.recordSig
          ) {
            return false;
          }
          if (
            query.tickId !== undefined &&
            entry.tickId !== query.tickId
          ) {
            return false;
          }
          if (
            query.traceId &&
            entry.traceId !== query.traceId
          ) {
            return false;
          }
          if (
            query.stage &&
            entry.stage !== query.stage
          ) {
            return false;
          }
          return true;
        });

      return {
        enabled: true,
        filePath,
        tailBytes,
        entries: entries.slice(-(query.limit ?? 30)),
      };
    } catch (error) {
      reply.code(400);
      return {
        error: (error as Error).message,
      };
    }
  });

  // ── LLM config & status ──────────────────────────────────

  app.get("/api/runtime/config", async () => {
    return runtimeManager.getLLMConfig();
  });

  app.put("/api/runtime/config", async (request, reply) => {
    try {
      const body = configUpdateSchema.parse(request.body);
      return await runtimeManager.reconfigureLLM(body);
    } catch (error) {
      reply.code(400);
      return {
        error: (error as Error).message,
      };
    }
  });

  app.post("/api/runtime/llm/test", async (_request, reply) => {
    try {
      return await runtimeManager.pingLLM();
    } catch (error) {
      reply.code(500);
      return { ok: false, latencyMs: 0, model: "", error: (error as Error).message };
    }
  });

  // ── Control plane ──────────────────────────────────────

  app.get("/api/runtime/control-plane/ping", async () => {
    const cp = await runtimeManager.getControlPlaneStatus();
    return { connected: cp.connected, latencyMs: cp.latencyMs, mode: cp.mode };
  });

  app.get("/api/runtime/control-plane", async () => {
    return await runtimeManager.getControlPlaneStatus();
  });

  app.get("/api/runtime/control-plane/diagnostics", async () => {
    return await runtimeManager.runControlPlaneDiagnostic();
  });

  app.get("/api/runtime/control-plane/detect", async (request) => {
    const query = z
      .object({ procRoot: z.string().min(1).optional() })
      .parse(request.query ?? {});
    const procRoot =
      query.procRoot && process.env.NODE_ENV === "test"
        ? query.procRoot
        : undefined;
    const discovered = discoverV1ControlPlaneFromProc(procRoot);
    if (!discovered) {
      return {
        detected: false,
        mode: "v1" as const,
        message: "未发现正在运行的 gaeactor-hub-manager 进程",
      };
    }
    return {
      detected: true,
      mode: "v1" as const,
      groupName: discovered.groupName,
      pid: discovered.pid,
      baseUrl: discovered.hubUrl,
      hubUrl: discovered.hubUrl,
      hubManagerUrl: discovered.hubManagerUrl,
      wsUrl: discovered.wsUrl,
      isStaticGroup: discovered.groupName === "static",
    };
  });

  app.put("/api/runtime/control-plane", async (request, reply) => {
    try {
      const body = z
        .object({
          baseUrl: z.string().url().min(1),
          mode: z.enum(["v1", "v2"]).optional(),
          hubManagerUrl: z.string().url().optional(),
          recordSig: z.string().min(1).optional(),
          wsUrl: z.string().optional(),
          iffcode: z.string().optional(),
        })
        .parse(request.body);
      return await runtimeManager.reconnectControlPlane(body.baseUrl, {
        mode: body.mode,
        hubManagerUrl: body.hubManagerUrl,
        recordSig: body.recordSig,
        wsUrl: body.wsUrl,
        iffcode: body.iffcode,
      });
    } catch (error) {
      reply.code(400);
      return {
        error: (error as Error).message,
      };
    }
  });

  // ── WS debug: probe binary position stream ──────────────────────
  app.post("/api/runtime/control-plane/ws-test", async (request, reply) => {
    try {
      const { wsUrl } = z.object({ wsUrl: z.string().min(1) }).parse(request.body);
      return await wsProbe(wsUrl, {});
    } catch (error) {
      reply.code(400);
      return { error: (error as Error).message };
    }
  });

  // ── WS probe with filters: ?wsUrl=...&filter=0x10,0x0d&maxMsgs=50&timeout=8000
  app.get("/api/runtime/control-plane/ws-probe", async (request, reply) => {
    try {
      const q = request.query as Record<string, string> | undefined ?? {};
      const wsUrl = q.wsUrl;
      if (!wsUrl) { reply.code(400); return { error: "missing wsUrl query param" }; }
      const filter = (q.filter ?? "").split(",").map((s) => parseInt(s.trim(), 16)).filter((n) => !isNaN(n));
      const maxMsgs = Math.min(Number(q.maxMsgs ?? "20"), 200);
      const timeout = Math.min(Number(q.timeout ?? "5000"), 30000);
      return await wsProbe(wsUrl, { filter, maxMsgs, timeout });
    } catch (error) {
      reply.code(400);
      return { error: (error as Error).message };
    }
  });

  app.get("/api/runtime/world-state", async (request, reply) => {
    try {
      const recordSig = (request.query as Record<string, string> | undefined)?.recordSig;
      return await runtimeManager.fetchWorldSnapshot(recordSig);
    } catch (error) {
      reply.code(500);
      return { error: (error as Error).message };
    }
  });

  app.get("/api/runtime/status", async () => {
    const llm = runtimeManager.getLLMStatus();
    const sessions = runtimeManager.listSessions();
    const scenarios = runtimeManager.listScenarios();
    const cp = await runtimeManager.getControlPlaneStatus();
    return {
      llm,
      scenarios,
      cp: {
        mode: cp.mode,
        connected: cp.connected,
        baseUrl: cp.baseUrl,
        latencyMs: cp.latencyMs,
        simulation: cp.simulation,
      },
      sessions: sessions.sessions.map((s) => ({
        recordSig: s.recordSig,
        status: s.status,
        tickId: s.tickId,
        cpReachable: s.cpReachable,
      })),
    };
  });
}

// ── WS probe: connect to C++ engine binary stream, capture and parse raw frames ──

function toHex(buf: Buffer, maxLen = 128): string {
  const len = Math.min(buf.length, maxLen);
  const hex = Array.from(buf.subarray(0, len)).map((b) => b.toString(16).padStart(2, "0")).join(" ");
  return len < buf.length ? hex + ` ... (${buf.length - len} more bytes)` : hex;
}

function parseFrame(data: Buffer) {
  if (data.length < 16) return { error: "frame too short", size: data.length };
  const magic = data.readUInt32LE(0);
  if (magic !== 0xFCFDFEFF) return { error: `bad magic: 0x${magic.toString(16)}`, expected: "0xfcfdfeff", size: data.length };
  const datatype = data.readUInt32LE(8);
  const datalen = data.readUInt32LE(12);

  const typeNames: Record<number, string> = {
    0x0D: "ENTITY_ATT_HEXIDX_ARRAY", 0x04: "ENTITY_POSATT",
    0x08: "ENTITY_ATT_HEXIDX", 0x10: "EVENT_ARRAY", 0x0B: "EVENT",
  };

  const result: Record<string, unknown> = {
    size: data.length,
    magic: "0xFCFDFEFF OK",
    datatype: `0x${datatype.toString(16).padStart(2, "0")} (${typeNames[datatype] ?? "?"})`,
    datalen,
  };

  // Try protobuf decode for type 0x0D
  if (datatype === 0x0D && datalen > 0 && protoRoot) {
    try {
      const protoBuf = data.subarray(16, 16 + datalen);
      const MessageType = protoRoot.lookupType("msg.AgentPositionInfo.msg_transentityhexidxpostdata_array");
      const msg = MessageType.decode(protoBuf) as unknown as Record<string, unknown>;
      const entries = (msg.transentityhexidxpostdata as Array<Record<string, unknown>>) ?? [];
      result.protoEntries = entries.length;
      result.records = entries.slice(0, 20).map((e: Record<string, unknown>) => {
        const info = (e.entityinfo as Record<string, unknown>) ?? {};
        return {
          uildsrc: e.uildsrc, uilddst: e.uilddst,
          lon: Number(info.pARAMLongitude ?? info.PARAM_longitude ?? 0),
          lat: Number(info.pARAMLatitude ?? info.PARAM_latitude ?? 0),
          hgt: Number(info.pARAMAmsl ?? info.PARAM_amsl ?? 0),
          heading: Number(((info.pARAMYaw ?? info.PARAM_yaw ?? 0) as number) * (180 / Math.PI)).toFixed(1),
          speed: Number(info.pARAMSpeed ?? info.PARAM_speed ?? 0),
          roll: Number(info.pARAMRoll ?? info.PARAM_roll ?? 0),
          pitch: Number(info.pARAMPitch ?? info.PARAM_pitch ?? 0),
        };
      });
    } catch (e) {
      result.protoError = (e as Error).message;
    }
  }

  return result;
}

let protoRoot: protobuf.Root | null = null;
async function loadProto(): Promise<protobuf.Root | null> {
  if (protoRoot) return protoRoot;
  try {
    const protoPath = new URL("../../../proto/AgentPositionInfo.proto", import.meta.url).pathname;
    const protoText = await readFile(protoPath, "utf8");
    protoRoot = protobuf.parse(protoText).root;
    return protoRoot;
  } catch (e) {
    console.warn("[ws-probe] failed to load proto:", (e as Error).message);
    return null;
  }
}

type ProbeOpts = { filter?: number[]; maxMsgs?: number; timeout?: number };

async function wsProbe(wsUrl: string, opts: ProbeOpts) {
  // Load proto first
  await loadProto();
  const filter = opts.filter ?? [];
  const maxMsgs = opts.maxMsgs ?? 3;
  const probeTimeout = opts.timeout ?? 5000;
  const messages: Array<{ size: number; hex: string; parsed: ReturnType<typeof parseFrame>; ms: number }> = [];
  let resolved = false;
  let connected = false;
  let error: string | null = null;

  const result = await new Promise<{
    connected: boolean; error: string | null; messages: typeof messages;
  }>((resolve) => {
    const timeout = setTimeout(() => {
      if (!resolved) { resolved = true; resolve({ connected, error: error ?? `timeout after ${probeTimeout}ms`, messages }); }
    }, probeTimeout);

    try {
      const ws = new WebSocket(wsUrl);
      let start = Date.now();

      ws.on("open", () => {
        connected = true;
      });

      ws.on("message", (data: Buffer) => {
        // Filter by datatype if specified
        if (data.length >= 12) {
          const magic = data.readUInt32LE(0);
          if (magic === 0xFCFDFEFF) {
            const dt = data.readUInt32LE(8);
            if (filter.length > 0 && !filter.includes(dt)) return;
          }
        }

        const now = Date.now();
        const ms = now - start;
        start = now;
        messages.push({
          size: data.length,
          hex: toHex(data, 128),
          parsed: parseFrame(data),
          ms,
        });
        // Stop after maxMsgs
        if (messages.length >= maxMsgs && !resolved) {
          resolved = true;
          clearTimeout(timeout);
          ws.close();
          resolve({ connected: true, error: null, messages });
        }
      });

      ws.on("error", (err) => {
        error = err.message;
        if (!resolved) {
          resolved = true;
          clearTimeout(timeout);
          resolve({ connected: false, error: err.message, messages });
        }
      });

      ws.on("close", () => {
        if (!resolved) {
          resolved = true;
          clearTimeout(timeout);
          resolve({ connected, error: error ?? "closed before receiving data", messages });
        }
      });
    } catch (err) {
      if (!resolved) {
        resolved = true;
        clearTimeout(timeout);
        resolve({ connected: false, error: (err as Error).message, messages });
      }
    }
  });

  return {
    wsUrl,
    connected: result.connected,
    error: result.error,
    messageCount: result.messages.length,
    messages: result.messages,
  };
}
