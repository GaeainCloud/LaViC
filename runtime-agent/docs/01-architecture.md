# Runtime-Agent 设计方案

## 1. 目标

本方案的目标不是在 gaeactor 里继续堆叠 OODA 脚本，而是把高层决策上移到引擎外：

- gaeactor：执行器
- gaeactor-cli：控制平面
- runtime-agent：决策平面

核心思想：

- 不把高层 OODA 写死在引擎内
- 不把 Agent 类型写死在代码里
- 每个想定用 Markdown 配置自己的 Agent 拓扑与协作流程
- 1Hz 热路径只跑结构化提案、协调、审查、下发

## 2. 分层架构

### 2.1 Execution Plane: gaeactor

职责：

- 物理仿真
- 环境与感知求交
- 事件生成
- primitive action 执行

保留能力：

- 平台位置/姿态更新
- 传感器与感知域更新
- 事件回传
- 指点飞行、发射、引爆、目标绑定等基础执行

不再承担：

- 高层战术策略
- 协同决策
- 复杂审查逻辑

### 2.2 Control Plane: gaeactor-cli

职责：

- 统一代理 gaeactor HTTP/WS/IPC
- 提供统一世界状态快照
- 提供 canonical command 提交入口
- 暴露 capability / schema 查询
- 负责 session、policy、审计与回执落库

新增边界：

- `GET /runtime/snapshot`
- `WS /runtime/events/:recordSig`
- `POST /runtime/dispatch/batch`
- `POST /runtime/audit/tick`
- `GET /runtime/capabilities`
- `GET /runtime/schema/commands/:name`

### 2.3 Decision Plane: runtime-agent

职责：

- 按想定装配 Agent 集群
- 维护 blackboard
- 驱动 1Hz tick loop
- 协调多 Agent 提案
- 审查候选动作
- 将批准动作下发到控制平面

### 2.4 Runtime-Agent 与 Control Plane 的边界

必须遵守：

- `runtime-agent` 不得直接调用 gaeactor
- `runtime-agent` 不得直接写引擎状态
- `runtime-agent` 只能通过 `ControlPlaneClient` 访问 `gaeactor-cli`

推荐做法：

- runtime-agent 内部保留自己的 `PrimitiveAction`
- tick 末尾统一由 `DispatchCompiler` 将内部动作编译为 `gaeactor-cli` canonical commands
- 所有 command ack、policy decision、audit trace 都回流 blackboard

## 3. OpenClaw 风格映射

本方案参考 OpenClaw 的三点：

- 多 Agent 不是一个大 prompt，而是多个具备边界和职责的 Agent 会话
- 编排采用 Markdown-first workflow，而不是全部写死在代码
- Agent 行为由 workspace 约束文件、skills、workflow 共同决定

在本项目中映射为：

- `runtime-agent.config.json5`：全局配置
- `soul.md / user.md / tools.md / memory.md`：workspace 级标准上下文
- `.agents/<agentId>/agent.md`：每个 Agent 的标准定义
- `default` workflow：默认按 stage 顺序执行，不强制单独维护 `.workflows`
- `skills/`：可复用策略包

## 4. 运行时核心对象

### 4.1 ScenarioRuntimeSpec

定义一个想定的运行时边界：

- `recordSig`
- `runtimeSessionId`
- `cliSessionId`
- `tickHz`
- `agents`
- `workflows`
- `phases`
- `controlPlaneBackend`
- `capabilityProfile`
- 默认超时/降级参数

### 4.2 AgentSpec

每个运行时 Agent 通过配置描述：

- `agentId`
- `kind`
- `role`
- `group`
- `capabilities`
- `inputs`
- `outputs`
- `reviewChain`
- `policyPacks`
- `dispatchableActions`
- `blackboardView`
- `allowedCommands`
- `requiredScopes`
- `controlPlaneProfile`

### 4.3 Blackboard

统一世界状态存储，不允许 Agent 随意点对点直接通信。

黑板存储：

- 世界状态
- 资源状态
- 最近事件
- 决策历史
- 审查结果
- 命令回执
- policy decision
- control-plane trace

## 5. 多 Agent 协同模型

### 5.1 协同不是自由聊天

为保证 `>=1Hz`，Agent 间协同采用结构化流水线：

1. `Proposal`
2. `Coordination`
3. `Review`
4. `Dispatch`

### 5.2 Proposal

各 Agent 基于自己的 blackboard view 输出结构化 proposal：

- 目标分配
- 发射请求
- 航线调整
- 机动建议
- 保持/禁止动作

### 5.3 Coordination

协调 Agent 合并 proposal，解决：

- 资源冲突
- 目标重复接战
- 动作优先级矛盾
- 编队协同不一致

### 5.4 Review

审查 Agent 负责准入，不直接做战术规划。

审查内容：

- 重复发射
- 非法目标
- 友军冲突
- 禁射区
- 越权动作
- 冷却期与资源约束

## 6. 1Hz Tick Loop

单 tick 执行流程：

1. 冻结当前世界状态
2. 并行运行 tactic agents
3. 协调提案
4. 审查提案
5. 批量下发批准动作
6. 写入审计

推荐时间预算：

- `0-150ms`：状态冻结
- `150-500ms`：proposal
- `500-750ms`：coordination
- `750-900ms`：review
- `900-1000ms`：dispatch

超时策略：

- tactic agent 超时：丢弃其本 tick proposal
- reviewer 超时：仅允许低风险动作
- 整 tick 超时：沿用上一周期 approved actions 或输出 `NOOP`

## 7. Internal Primitive Actions

第一版保留的 runtime-agent 内部控制动作：

- `POINT_FLY`
- `SET_ROUTE`
- `SET_SPEED`
- `SET_TARGET`
- `SET_HANDLE_AGENTS`
- `FIRE`
- `DETONATE`
- `PAUSE`
- `RESUME`
- `STOP`

所有高层 OODA 逻辑最终都先被翻译为以上内部动作，再由控制面编译层转换成 `gaeactor-cli` canonical commands。

## 8. 推荐技术实现

- `Node.js 20`
- `TypeScript 5`
- `Fastify`
- `zod`
- `ws`
- `pino`
- `vitest`

设计原则：

- 热路径不用图式工作流引擎
- 热路径不用队列系统调度
- 图式/LLM 只进入慢环规划，不进入 1Hz 主循环
