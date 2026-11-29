# Agent 配置模型

## 1. 配置原则

runtime-agent 采用 Markdown-first 配置模型。

配置分三层：

- 全局配置：`runtime-agent.config.json5`
- workspace 配置：`soul.md`、`user.md`、`tools.md`、`memory.md`
- 运行时实体配置：`.agents/<agentId>/agent.md`

目的：

- 支持每个想定动态装配不同 Agent 集群
- 支持不同类型 Agent 共存
- 不把 Agent 种类和 OODA 写死在代码中

## 2. 全局配置

文件：

- `runtime-agent.config.json5`

职责：

- 服务监听配置
- `gaeactor-cli` 网关配置
- 默认 tick 频率
- 默认模型
- 默认超时
- workspace 根目录

## 3. Workspace 配置

### 3.1 `soul.md`

定义整体运行风格：

- 保守型
- 激进型
- 节约资源型
- 高可信审查优先

### 3.2 `tools.md`

定义允许使用的工具与接口范围：

- 允许调用哪些 API
- 禁止绕过哪些控制层
- 哪些动作必须走审查链
- 允许调用哪些 `gaeactor-cli` command namespace

### 3.3 `user.md`

定义当前想定的用户目标与业务语义：

- 阵营
- 阶段目标
- 胜负约束
- 高价值目标
- 禁止动作

### 3.4 `memory.md`

定义跨 tick 保留的共享记忆：

- 最近确认的目标或事件
- 已分配资源
- 已下发命令及去重键
- 需要被 reviewer 继承的上下文

## 4. Agent 定义文件

每个运行时 Agent 对应一个标准目录：

- `.agents/<agentId>/agent.md`

结构：

1. frontmatter
2. prompt body

### 4.1 frontmatter 字段

必选字段：

- `agentId`
- `kind`
- `role`
- `capabilities`
- `inputs`
- `outputs`

推荐字段：

- `group`
- `tickHz`
- `priority`
- `reviewChain`
- `policyPacks`
- `dispatchableActions`
- `blackboardView`
- `allowedCommands`
- `requiredScopes`
- `controlPlaneProfile`

### 4.2 `kind`

枚举建议：

- `state`
- `tactic`
- `coordinator`
- `reviewer`
- `dispatcher`
- `custom`

说明：

- `kind` 是运行时职责，不是兵种分类
- 兵种/战术语义应放在 `role`

### 4.3 `role`

示例：

- `air_defense`
- `strike`
- `ecm`
- `early_warning`
- `target_allocator`
- `global_safety`

说明：

- `role` 描述战术职责
- 同一 `kind` 可以有多个不同 `role`

### 4.4 `capabilities`

示例：

- `observe.local_air_picture`
- `propose.target_assignment`
- `propose.fire`
- `review.safety`
- `review.resource_conflict`

说明：

- capability 是 runtime 真正的行为边界
- 代码按 capability 路由，而不是按兵种写死

### 4.5 `allowedCommands`

示例：

- `environment.query.overview`
- `world.entity.command.action`
- `simulation.runtime.speed.set`

说明：

- `allowedCommands` 描述该 Agent 最终允许下发到 `gaeactor-cli` 的 canonical command
- 这和 `capabilities` 不同，前者是控制面权限边界，后者是运行时语义边界

### 4.6 `requiredScopes`

示例：

- `world.entity.write`
- `simulation.control`

说明：

- `requiredScopes` 对应控制面的 policy / permission 模型
- dispatch 时必须由 runtime-agent 或 control plane 校验

### 4.7 `blackboardView`

目的：

- 控制 Agent 感知范围
- 模拟不同指挥层级的信息边界

示例：

```yaml
blackboardView:
  include:
    - tracks.blue_sector
    - friendlies.blue_sector
    - resources.missiles.blue_sector
  exclude:
    - red_force.internal_state
```

## 5. Workflow 约定

默认约定：

- 若未定义显式 workflow，运行时自动生成 `default`
- `default` 按 `state -> tactic/custom -> coordinator -> dispatcher -> reviewer` stage 执行
- 标准场景优先复用 `default`，避免为简单链路维护额外 `.workflows`

## 6. Policy Pack / Skill

目录：

- `skills/`

职责：

- 提供可复用策略片段
- 提供审查规则包
- 提供特定兵种/任务域策略

建议内容：

- `target-prioritization`
- `fire-discipline`
- `blue-air-defense-v1`
- `strike-coordination-v1`

每个 skill 使用 `SKILL.md`。

## 7. Agent 装配流程

运行时装配顺序：

1. 读取全局配置
2. 读取 workspace 约束文件
3. 解析 `.agents/<agentId>/agent.md`
4. 解析显式 workflow，若缺失则生成 `default`
5. 加载 `skills/`
6. 生成 `ScenarioRuntimeSpec`
7. 启动 session

## 8. 配置校验规则

必须校验：

- `reviewChain` 中的 agent 是否存在
- workflow 引用的 agent 是否存在
- `dispatchableActions` 是否属于允许 primitive action
- `allowedCommands` 是否属于控制面已注册 command namespace
- `requiredScopes` 是否与 `controlPlaneProfile` 兼容
- `inputs/outputs` 是否符合协议
- 同一 `agentId` 不允许重复
- 同一 workflow 中不能形成死循环依赖
