import { mkdir, readFile, rename, rm, writeFile } from "node:fs/promises";
import { dirname } from "node:path";
import { randomUUID } from "node:crypto";
import type { Logger } from "pino";
import { z } from "zod";
import type { AgentLoopLlmProvider } from "../agents/agent-loop-runner.js";
import type { RuntimeAgentConfig } from "../schemas/runtime.js";
import { RuntimeAgentLoopLlmProvider } from "./runtime-manager.js";
import { FactionError } from "./faction-registry.js";
import { draftMissionIntent } from "../llm/mission-intent-draft.js";

export const factionModelUpdateSchema = z.object({
  provider: z.enum(["mock", "openai-compatible"]),
  baseUrl: z.string().trim().url().refine(value => {
    const url = new URL(value);
    return ["http:", "https:"].includes(url.protocol) && !url.username && !url.password && !url.search && !url.hash;
  }, "模型地址必须是无凭据、无查询参数的 HTTP(S) 地址"),
  planner: z.string().trim().min(1).max(200),
  apiKey: z.string().trim().min(1).max(8192).optional(),
}).strict();

/** Shared by all faction loops. Each request captures an immutable config snapshot. */
export class FactionModelSettings implements AgentLoopLlmProvider {
  #config: RuntimeAgentConfig;
  #saved = false;
  #writes: Promise<unknown> = Promise.resolve();
  #drafting = false;
  constructor(config: RuntimeAgentConfig, private logger: Logger, private filePath?: string) {
    this.#config = structuredClone(config);
  }
  async initialize() {
    if (!this.filePath) return;
    let raw: string;
    try { raw = await readFile(this.filePath, "utf8"); }
    catch (error) { if ((error as NodeJS.ErrnoException).code === "ENOENT") return; throw error; }
    // Invalid saved settings fail startup rather than silently falling back to Mock.
    this.#config = this.#merge(factionModelUpdateSchema.parse(JSON.parse(raw)));
    this.#saved = true;
  }
  read() {
    const { llm, models } = this.#config;
    const url = new URL(llm.baseUrl); url.username = url.password = url.search = url.hash = "";
    return { provider: llm.provider, baseUrl: url.toString().replace(/\/$/, ""), planner: models.defaults.planner,
      apiKeyConfigured: Boolean(llm.apiKey ?? process.env[llm.apiKeyEnv]), apiKeyEnv: llm.apiKeyEnv,
      source: this.#saved ? "faction_override" : "startup", persistent: Boolean(this.filePath) };
  }
  #merge(input: z.infer<typeof factionModelUpdateSchema>) {
    return { ...this.#config, llm: { ...this.#config.llm, provider: input.provider, baseUrl: input.baseUrl, ...(input.apiKey ? { apiKey: input.apiKey } : {}) },
      models: { ...this.#config.models, defaults: { ...this.#config.models.defaults, planner: input.planner } } };
  }
  async update(raw: unknown) {
    const input = factionModelUpdateSchema.parse(raw);
    const write = this.#writes.then(async () => {
      const next = this.#merge(input);
      if (next.llm.provider !== "mock" && !(next.llm.apiKey ?? process.env[next.llm.apiKeyEnv])) {
        throw new FactionError("LLM_KEY_REQUIRED", "请填写模型密钥，或在服务进程中配置密钥环境变量");
      }
      if (this.filePath) {
        const temporary = `${this.filePath}.${randomUUID()}.tmp`;
        try {
          await mkdir(dirname(this.filePath), { recursive: true, mode: 0o700 });
          await writeFile(temporary, JSON.stringify({ ...input, apiKey: next.llm.apiKey }), { mode: 0o600, flag: "wx" });
          await rename(temporary, this.filePath);
        } catch {
          throw new FactionError("LLM_CONFIG_SAVE_FAILED", "模型配置保存失败，请检查本地配置目录权限");
        } finally { await rm(temporary, { force: true }).catch(() => {}); }
      }
      this.#config = next; this.#saved = true;
      return this.read();
    });
    this.#writes = write.catch(() => {});
    return write;
  }
  generate(...args: Parameters<AgentLoopLlmProvider["generate"]>) {
    return new RuntimeAgentLoopLlmProvider(this.#config, this.logger).generate(...args);
  }
  async draftIntent(input: unknown, signal?: AbortSignal) {
    if (this.#drafting) throw new FactionError("LLM_DRAFT_BUSY", "已有任务意图正在拆分，请稍后重试");
    this.#drafting = true;
    try { return await draftMissionIntent(this.#config, input, signal); }
    finally { this.#drafting = false; }
  }
  async test() {
    if (this.#config.llm.provider === "mock") return { ok: false, message: "当前为 Mock，不会请求模型服务" };
    const startedAt = Date.now();
    try {
      const result = await this.generate({ type: "object", required: ["patches", "notes"] },
        '连接测试：仅返回 JSON {"patches":[],"notes":["连接正常"]}，不要创建任务。',
        { agentId: "connection-test", agentRunId: randomUUID(), abortSignal: AbortSignal.timeout(10000) });
      z.object({ patches: z.array(z.unknown()).length(0), notes: z.array(z.string()) }).parse(JSON.parse(result.raw));
      return { ok: true, latencyMs: Date.now() - startedAt, message: "模型连接与 JSON 响应正常；测试未创建任务" };
    } catch {
      // Provider errors may echo credentials; never expose their response body here.
      return { ok: false, latencyMs: Date.now() - startedAt, message: "模型连接或 JSON 响应检查失败，请核对地址、模型、密钥和服务可用性" };
    }
  }
}
