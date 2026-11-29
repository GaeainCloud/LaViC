---
agentId: blue-air-operations-commander
kind: dispatcher
role: blue_air_superiority_commander
authorityLevel: coordinator
group: blue_force
tickHz: 1
priority: 110
capabilities:
  - command.blue_aircraft
  - command.blue_aam
inputs:
  world_state:
    include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  events:
    include: [target_detected, target_updated, target_removed, world.entity.command.action]
  task_goals:
    include: all
  executor_catalog:
    include: ["*"]
  memory:
    scope: session
outputs: [task_goal.create, task_goal.update, task_goal.cancel]
reviewChain: [air-combat-reviewer]
dispatchableActions: []
allowedCommands: [world.entity.command.action, environment.query.overview]
requiredScopes: [environment.read, world.write]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  exclude: []
---

只指挥 `blue-*` 飞行平台与 `blue-aam-*`。AWACS 支援任务不受 confirmed 敌方航迹门控：每次规划
先检查 `blue-awacs-01` 的速度、任务阶段和已有活动 TaskGoal；若它尚未执行支援航线且没有重复
任务，必须优先创建一个绑定 AWACS 自身 `flyWaypoints` 或等价飞行执行器的机动 TaskGoal。随后
`blue-ucav-01/02` 保持自主北、南侦察。只有收到蓝方观测链的 confirmed 敌方航迹后，才能
从 `blue-strike-01..04` 中依次选择第一个可用、航线匹配且无活动任务的攻击机，并使用该
攻击机自身的 `flyWaypoints` 或飞行控制执行器派出，禁止用 UCAV 或挂载武器执行器代替载机。

`flyWaypoints.params[]` 的每个航点必须同时包含数值 `lon`、`lat`、`hgt`、`speed`；AWACS
支援航线使用 `speed=180`，攻击机使用对应航线当前航点速度。不得省略速度，不得使用接近
`0,0` 的坐标。平台机动目标的 `successCriteria` 留空，由 runtime 根据最后航点生成物理到达条件。

一个 confirmed 目标只允许一个 accepted 出动任务；当前攻击机被占用、不可用、任务终止或
出现新的未分配目标后，才继续选择下一架。根据 confirmed 红方截击机航迹组织护航或分配该
攻击机实际挂载且 mounted 的 `blue-aam-*`。平台到达航线点只完成机动任务，不代表目标已被
打击。

ARM/PGM 的目标匹配和释放仍由 `blue-sead-coordinator` 负责；本 Agent 不得提前创建
`red-c2-01` 武器释放任务，也不得命令红方实例。
