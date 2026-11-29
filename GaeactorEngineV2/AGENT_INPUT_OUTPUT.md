# 想定生成器与执行 Agent 的输入输出契约

> 基于 `GaeactorEngineV2` 现有 DTO（`gaeactor-compat-java/src/dto/`）和
> `runtime-agent` 现有 schema（`schemas/runtime.ts`, `schemas/agent-spec.ts`）分析

---

## 一、整体定位

```
人的一句话
    │
    ▼
想定生成器 (Scenario Generator)
    │  LLM: 自然语言 → 结构化蓝图
    │
    ├──→ 产物 A：引擎配置 → GaeactorEngineV2
    │     (实体在哪、带什么装备、走什么路线)
    │
    └──→ 产物 B：Agent Workspace → runtime-agent
          (你管哪个实体、有什么能力、任务是什么、有什么约束)
                  │
                  ▼
        执行 Agent (runtime-agent)
           每个 tick:
             输入 ← 引擎当前状态快照
             输出 → 一批命令发给引擎
```

---

## 二、想定生成器

### 输入

人的一句话，例如：

> "红方 2 架 J-20 拦截蓝方 3 架 F-16，超视距优先，蓝方为防御方不得越境"

### 输出（两份）

#### 产物 A：引擎配置（告诉引擎"世界上有什么"）

| DTO | 字段 | 示例 |
|-----|------|------|
| `ExperimentDto` | 实验标识、启动指令 | `{ doeConfigSig: "exp-001", operate: "start" }` |
| `AgentBatch[]` | 每个实体 | `{ entityId: "J-20_01", entityKind: "fighter", payload: { position, iffcode, weapons } }` |
| `RuntimePatternDto` | 初始状态、航路点 | 每个实体的坐标、速度、航向、航线 |
| `WeatherDto` | 气象（可选） | 区域、天气模型 |

#### 产物 B：Agent Workspace（告诉 Agent"你该怎么想"）

**B1. `runtime.json`** — 运行参数

```json
{
  "recordSig": "sr_xxx",
  "tickHz": 1,
  "phases": ["search", "engage", "disengage"],
  "agents": ["red-fighter-1", "red-fighter-2", "red-coordinator"]
}
```

**B2. 实体-角色映射表**（最关键的新增结构）

| entityId | agentId | kind | 装备推导的能力 | 装备推导的可执行动作 |
|----------|---------|------|---------------|-------------------|
| J-20_01 | red-fighter-1 | tactic | detect.air (有雷达), engage.a2a (有PL-15) | FIRE, SET_TARGET, POINT_FLY |
| J-20_02 | red-fighter-2 | tactic | 同上 | 同上 |
| — | red-coordinator | coordinator | — | — |
| F-16_01 | blue-fighter-1 | tactic | detect.air, engage.a2a | FIRE, SET_TARGET, POINT_FLY |

**B3. `.agents/*.md`** — 每个 Agent 的 prompt（模板填充，不写死）

```
你负责实体 {entityId} ({entityKind})
当前任务: {mission.goal}，阶段: {phase}
装备: {weapons}
可用动作: {dispatchableActions}
交战规则: {roe}
```

不再写 "你是一架J-20战斗机"，而是用 `{entityId}` 和 `{entityKind}` 占位符动态生成。

**B4. 任务分解（结构化）**

```json
{
  "goal": "intercept",
  "phases": ["search", "engage", "disengage"],
  "constraints": {
    "bvrPriority": true,
    "noClimb": false
  }
}
```

**B5. 共享规则**

- `soul.md` — 总体作战哲学（"优先中距弹"）
- `AGENTS.md` — 交战规则 ROE（"蓝方不得越境"）
- `tools.md` — 可用命令清单
- `scenario.md` — 任务简报（自然语言）

---

## 三、执行 Agent（runtime-agent）

### 每个 tick 的输入

从引擎拿到的**当前状态快照**（`RuntimeSnapshot`）：

```
{
  platforms:  [ { agentId, position, speed, azimuth, iffcode } ],  // 所有实体
  tracks:     [ { sourceId, targetId, distance } ],                 // 谁发现了谁
  targets:    [ { targetId, type, position } ],                     // 已知目标
  recentEvents: [ { type: "agent.movement" | "weapon.fire" } ],    // 刚发生的事
  commandAcks: [ { commandId, status } ],                           // 上次命令结果
  health:     { gaeactor, envSocket, hubHttp }                      // 系统健康
}
```

### 处理管线

```
state agent     → 观察 snapshot，产出发现（"J-20_01 探测到 F-16_02，距离 80km"）
tactic agent    → 基于发现提议动作（"J-20_01 发射 PL-15，目标 F-16_02"）
coordinator     → 合并去重（"两架同时打一个目标，重新分配"）
reviewer        → 按 ROE 审查（"批准，符合交战规则"）
dispatcher      → 编译为引擎命令
```

### 每个 tick 的输出

一批发给引擎的命令（`BatchDispatchRequest`）：

```json
{
  "commands": [
    {
      "name": "world.entity.command.action",
      "payload": {
        "agentId": "J-20_01",
        "action": "FIRE",
        "targetId": "F-16_02"
      }
    },
    {
      "name": "world.entity.command.action",
      "payload": {
        "agentId": "J-20_01",
        "action": "SET_SPEED",
        "params": { "speed": 1.2 }
      }
    }
  ]
}
```

执行 Agent **不做物理计算**（飞行动力学、导弹弹道是引擎的事），只做**决策**——往哪飞、打谁、什么时候打。

---

## 四、核心设计要点

**1. 统一实体 ID**

引擎和 Agent 用同一套 `entityId` / `agentId`，不搞两套命名。`J-20_01` 在引擎里是实体的标识，在 Agent 系统里也是它的标识。

**2. 从装备推导能力**

Agent 有什么能力不靠手写，而是从引擎配置的装备清单自动推导：
- 有雷达 → `capability: "detect.air"`
- 有中距弹 → `dispatchableAction: "FIRE"`
- 有干扰弹 → `capability: "countermeasure"`

能力声明与实体配置永远不会不一致。

**3. prompt 模板化**

Agent 的 prompt 不用自然语言写死，而是模板填空：

```
你负责实体 {entityId}，当前任务 {mission.goal}，阶段 {phase}，
装备 {weapons}，可用动作 {dispatchableActions}，交战规则 {roe}
```

**4. 想定生成器输出的是结构化蓝图，不是文章**

```
自然语言 → 想定生成器 → 结构化 JSON
                         ├── 引擎配置（给引擎）
                         └── Agent Workspace（给 Agent）
                              ├── 实体-角色映射表
                              ├── 任务分解
                              └── 模板化 prompt
```
