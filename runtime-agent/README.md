# runtime-agent

当前 active 主链路为 **SimulationGateway v1 → gaeactor-cli Provider → 引擎**，runtime 不再默认直连 Hub/Manager。`controlPlane.baseUrl` 应配置为 CLI 服务地址（默认 `http://127.0.0.1:3013`）。旧 Hub/Manager 直连只保留为显式 `mode: "legacy-v1"` 对照开关。协议与故障语义见 [`contracts/simulation-gateway/v1`](../contracts/simulation-gateway/v1/README.md)。

runtime 的进程存活与 active 就绪分离：CLI 离线时可启动并恢复 SQLite 中的 run、意图和锁，但不会发送新命令；恢复连接后使用原 `commandId` 查询权威状态。active 要求 CLI 握手声明全部必需能力，任何缺项都会降为不可写，不会回退旧派发。

新版指挥室入口为 `/runtime/command-center`（`/runtime/factions` 同页），串联 Agent 决策、任务变更与执行结果，提供缓存汇报及 Token 用量面板。统计口径、API 和历史保留说明见 [指挥室实现说明](../docs/runtime-agent/11-command-center-decisions-usage.md)。旧会话视图保留在 `/runtime/command-center/legacy`。

在“最终目标”中输入任务级意图并保存草稿，默认“目标拆解”模式；激活后，Agent 使用本方世界状态生成非执行里程碑 TaskGoal，不要求预先填写整体验收判据。已有“仅评估”目标可在目标栏点击“开始目标拆解”。整体完成判定仍需独立证据，拆解结果不会下发引擎。

在服务所在机器打开 `http://127.0.0.1:8096/runtime/command-center`，点击“固定连接 · 读取引擎”即可无管理凭据查看本机进程发现的 V1 引擎组及其实时 `AgentRuntimeState` 摘要。多个动态组需要明确选择；该入口只允许 localhost 请求、只读且不创建运行绑定。加载 Workspace、配置模型、绑定想定及启动决策仍使用管理凭据。

Workspace 可独立加载为可复用的 Agent 团队，不需要 LaViC 的 `recordSig`。接入具体想定时，再选择团队版本、映射本次阵营并建立运行绑定；不同规模想定可复用角色定义，目标和执行状态按运行隔离。

以下保留早期原型说明；其中 CLI/V2、Node.js 20 和 Phase One 开发顺序不再是当前启动要求。

## 1. 这是干什么的

`runtime-agent` 是 Agent 运行时模块。

它负责：

- 加载 Agent 和 Workflow 配置
- 维护 runtime session
- 组织 proposal / review / dispatch 流程
- 通过 `gaeactor-cli` 调用控制面

它不负责：

- 直接修改 `gaeactor` 引擎内部状态
- 直接承担底层物理或事件循环实现

控制面模块位置：`../gaeactor-cli`
后端仓库位置：`../GaeactorEngineDynaModex`

---

## 2. 第一版技术栈

第一版使用：

- `Node.js 20`
- `TypeScript 5`
- `Fastify`
- `ws`
- `zod`
- `pino`
- `vitest`

---

## 3. Phase One 目标

第一版目标不是做完整多 Agent 系统，而是先跑通最小闭环：

- 能启动一个 runtime session
- 能加载一个简单 Agent 配置
- 能在 tick 中生成一个 proposal
- 能通过 review 后发给 `gaeactor-cli`
- 能接收一部分回执或事件
- 能记录 runtime audit

---

## 4. Quick Start

先在当前目录初始化项目：

```bash
npm init -y
npm install fastify ws zod pino
npm install -D typescript vitest @types/node tsx
```

建议最小 `package.json` scripts：

```json
{
  "scripts": {
    "dev": "tsx src/index.ts",
    "test": "vitest run",
    "test:watch": "vitest"
  }
}
```

建议最小 `package.json`：

```json
{
  "name": "runtime-agent",
  "version": "0.1.0",
  "private": true,
  "type": "module",
  "scripts": {
    "dev": "tsx src/index.ts",
    "build": "tsc -p tsconfig.json",
    "test": "vitest run",
    "test:watch": "vitest"
  },
  "dependencies": {
    "fastify": "^5.0.0",
    "pino": "^9.0.0",
    "ws": "^8.18.0",
    "zod": "^3.24.0"
  },
  "devDependencies": {
    "@types/node": "^24.0.0",
    "tsx": "^4.0.0",
    "typescript": "^5.8.0",
    "vitest": "^3.0.0"
  }
}
```

建议最小 `tsconfig.json`：

```json
{
  "compilerOptions": {
    "target": "ES2022",
    "module": "NodeNext",
    "moduleResolution": "NodeNext",
    "rootDir": "src",
    "outDir": "dist",
    "strict": true,
    "esModuleInterop": true,
    "skipLibCheck": true,
    "resolveJsonModule": true,
    "types": ["node"]
  },
  "include": ["src/**/*.ts", "tests/**/*.ts"]
}
```
建议先创建：

```text
src/
  index.ts
  app.ts
  runtime/
    runtime-manager.ts
    session-manager.ts
    tick-scheduler.ts
  agents/
    loader.ts
    registry.ts
  workflows/
    loader.ts
  blackboard/
    store.ts
  planner/
    proposal.ts
    review.ts
    dispatch.ts
  control-plane/
    client.ts
    commands.ts
  schemas/
    runtime.ts
    agent-spec.ts
    dispatch.ts
  audit/
    logger.ts
  api/
    http/
      routes.ts
      handlers.ts
tests/
.agents/
.workflows/
examples/
```

---

## 5. 第一批必须先做的文件

优先顺序按这个来：

1. `src/index.ts`
- 启动入口
- 初始化 Fastify、runtime manager、control-plane client

2. `src/app.ts`
- 组装应用依赖
- 注册基础 API

3. `src/schemas/runtime.ts`
- 定义 runtime session schema

4. `src/schemas/agent-spec.ts`
- 定义最小 AgentSpec schema

5. `src/control-plane/client.ts`
- 封装对 `gaeactor-cli` 的请求

6. `src/runtime/runtime-manager.ts`
- 管 runtime session

7. `src/runtime/tick-scheduler.ts`
- 先做最简单固定 tick

8. `src/planner/proposal.ts`
- 产出 proposal

9. `src/planner/review.ts`
- 做最小 review gate

10. `src/planner/dispatch.ts`
- 把通过 review 的动作发给 `gaeactor-cli`

---

## 6. 第一版最小闭环

第一版先只要跑通这一条：

1. 启动 runtime session
2. 加载一个 agent config
3. 每个 tick 读取 blackboard / runtime context
4. 生成一个 proposal
5. review 接受或拒绝 proposal
6. 接受后转成 control-plane command
7. 通过 `gaeactor-cli` 发送出去
8. 记录 audit

只要这个闭环通了，第一版就成立。

---

## 7. v0.1 完成标准

做到下面这些，就算第一版可用：

- 可以启动一个 runtime session
- 可以加载至少一个 AgentSpec
- tick scheduler 能稳定推进
- proposal -> review -> dispatch 闭环可运行
- `ControlPlaneClient` 能调用 `gaeactor-cli`
- 能记录 runtime audit log
- 至少有一组 `vitest` 测试覆盖 schema、runtime manager、dispatch pipeline

---

## 8. 第一版明确不做

第一版先不要做这些：

- 多 Agent 复杂协同优化
- 完整 skill marketplace
- 重型 planner
- LLM 深度接入
- 复杂长期 memory 系统
- 自己直连 `gaeactor` 内核

这些都放到后续迭代。

---

## 9. 开发顺序

直接按这个顺序干：

1. 初始化 TS 工程和脚本
2. 写 runtime / agent / dispatch schema
3. 写 `ControlPlaneClient`
4. 写 runtime manager 和 tick scheduler
5. 写 blackboard store
6. 写 proposal / review / dispatch
7. 接 Fastify API
8. 补 `pino` audit log
9. 补 `vitest`
10. 跑通一个最小 session

---

## 10. 需要时再看这些文档

如果 README 信息不够，再看：

- `./docs/01-architecture.md`
- `./docs/02-agent-config-model.md`
- `./docs/03-development-roadmap.md`
- `./docs/04-testing-plan.md`
- `./docs/05-api-spec.md`

如果只是做第一版，优先按本 README 启动，不要先扩范围。
