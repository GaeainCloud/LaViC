# V1 权威发射确认与快速重规划设计

## 1. 背景

最近一轮运行中，第一批两个打击 TaskGoal 在引擎没有实际发射导弹时进入了长期等待状态。原始命令只得到 `dynamics_accepted`，runtime-agent 随即将 TaskGoal 标记为“等待执行反馈”；直到 300 tick 后弹体实例消失，才把该次尝试判定为 `lost` 并生成替代 TaskGoal。替代 TaskGoal 换用其他执行器后才成功发射。

根因是现有协议把三件不同的事实混在一起：

1. 引擎接收并调用了 action；
2. 弹体已脱离载机并进入有效飞行；
3. 弹体命中或产生目标效果。

`dynamics_accepted` 只能证明第 1 项。现有引擎又会在 action 的 `bExcute()` 变为 false 时返回 `succeeded`，这同样不能证明弹体已发射。runtime-agent 因此把“调用完成”误当成“任务正在执行”，界面只显示笼统的 busy，随后进入过长的效果等待。

## 2. 设计目标

本次只修改 V1 接入模式，目标如下：

- 由 gaeactor 引擎提供权威的物理发射证据，runtime-agent 不通过距离、时间或实例消失推测发射成功。
- 明确区分命令接收、发射确认、在途等待、目标效果确认四个阶段。
- 未建立发射时快速结束当前尝试，释放资源并使用其他可用执行器进行确定性重规划。
- 失败执行器必须进入本目标的尝试历史，后续重规划优先排除，避免对同一无效弹体反复下发。
- legacy 指挥室展示准确状态和证据，避免把“等待发射确认”统一显示为 busy。
- 保持原有命中、偏离目标、范围毁伤、弹体失效和目标最终效果判定不变。

## 3. 非目标

- 不启用或改造 V2 接入。
- 不把发射判定放到 runtime-agent。
- 不改变“每批次结束后基于最新世界状态重新规划”的策略。
- 不以 action 函数返回、`bExcute()` 结束或 HTTP 成功作为物理发射证据。

## 4. V1 协议

### 4.1 状态语义

| 状态 | 责任方 | 含义 |
| --- | --- | --- |
| `dynamics_accepted` | gaeactor | 命令通过校验，action 已被调用 |
| `launch_started` | gaeactor | 指定弹体已脱离挂载、处于有效生命周期且进入飞行 |
| `running` | gaeactor | 已确认发射，正在等待目标效果或弹体终态 |
| `failed` + `launch_not_established` | gaeactor | 接收命令后未建立物理发射 |
| 目标毁伤/失效事件 | gaeactor | 最终效果证据，由既有 OODA/运行状态链路提供 |

`launch_started` 事件包含 `evidence`：

```json
{
  "kind": "launch_started",
  "evidenceSource": "engine_runtime",
  "projectileAgentId": "748",
  "targetId": "772",
  "position": { "lon": 120.1, "lat": 30.2, "alt": 5000, "ref": 0 },
  "speed": 320,
  "dynamicsMode": 1
}
```

引擎只在同时满足下列条件时发布该证据：弹体仍处于工作生命周期、已经没有挂载父实例、当前位置有效、速度为正且当前动力学有效。证据一旦发布便保存在命令账本中，后续查询不会丢失。

### 4.2 超时

引擎对发射建立使用独立的 `launchConfirmationTimeoutMs`，契约未配置时默认为 15 秒。超时后返回：

```json
{
  "state": "failed",
  "errors": [{
    "code": "launch_not_established",
    "message": "physical launch was not established before timeout",
    "path": []
  }]
}
```

runtime-agent 还保留较短的协议证据等待上限，防止旧引擎或查询链路永久不返回明确结果。这个上限只判定“缺少权威发射证据”，不推测弹体物理状态。

## 5. runtime-agent 状态机

发射型 TaskGoal 的主路径为：

```text
ready_to_dispatch
  -> waiting_engine_ack
  -> waiting_launch_confirmation
  -> waiting_engine_feedback
  -> succeeded | replan_required | failed
```

处理规则：

1. `dynamics_accepted` 仅进入 `waiting_launch_confirmation`。
2. 收到 `launch_started` 后，命令账本记录证据和确认 tick，TaskGoal 才进入 `waiting_engine_feedback`。
3. 收到 `launch_not_established`，或协议等待上限内始终没有权威证据，当前尝试标记为 `launch_not_established`，释放执行器和目标锁并进入 `replan_required`。
4. 已确认发射后继续使用既有的命中、范围效果、偏离目标、丢失和目标失效逻辑，不缩短真实弹道飞行所需的等待时间。
5. 非发射 action 保持原路径，收到 ACK 后直接等待效果反馈。

## 6. 确定性重规划

`launch_not_established` 是一次明确的执行器尝试失败。它进入 CommandLedger 的 `attemptResult`，与 `lost`、`miss`、`off_target` 一起参与重规划。对同一个目标：

- 优先选择尚未失败过的兼容执行器；
- 不生成与活跃命令语义键相同的重复命令；
- 目标已被其他效果清理时直接完成原目标，不再换弹；
- 所有候选耗尽或重规划次数超限时，才唤醒模型判断修改或取消目标。

## 7. 页面呈现

legacy 指挥室 TaskGoal 卡片显示具体状态：

- `等待引擎回执`
- `等待确认发射`
- `已确认发射 · 等待目标效果`
- `发射未建立 · 正在换用执行器`

命令详情保留 projectile、target、位置、速度和确认 tick。页面不得将上述阶段统一折叠为 `busy`。

## 8. 兼容与发布

- gaeactor-cli schema 接受 `launch_started` 和可选 `executionEvidence`/`evidence`。
- V1 runtime 对不认识 `launch_started` 的旧引擎会在协议超时后重规划，并在日志中明确记录版本/证据缺失。
- 非发射契约及 legacy `/PoiCmd` 行为不变。
- 引擎、CLI、runtime-agent 必须成组发布；升级后重置 runtime 会话并重新连接当前想定。

## 9. 验证标准

1. action 被调用但弹体没有脱离：不得进入目标效果等待，必须得到 `launch_not_established` 并快速换弹。
2. 弹体正常脱离：命令事件必须出现一次 `launch_started`，随后才进入 `running`。
3. 发射后命中、偏离、丢失：沿用既有结果分类，不能被发射确认提前判成功。
4. 同一目标第一次发射失败、第二个执行器成功：父子 TaskGoal 树保留两次尝试，失败执行器不被立即重复选中。
5. legacy 指挥室准确显示发射确认阶段和最终结果。
6. CLI 与 runtime-agent 的协议、状态机和页面测试全部通过，仓库 finish-check 无新增未解释产物。
