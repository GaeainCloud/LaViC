# Tools

可用控制面能力：

- `GET /runtime/snapshot`
- `WS /runtime/events/:recordSig`
- `POST /runtime/dispatch/batch`
- `POST /runtime/audit/tick`

当前允许的命令：

- `world.entity.command.action`
- `environment.query.overview`

约束：

- 不允许绕过 `gaeactor-cli`
- 非 reviewer 不负责最终放行
- 不下发与森林灭火目标无关的命令
- 命令 action 必须来自目标实体当前暴露的动作目录
- 当前 LaViC 想定中，灭火飞机通常暴露 `setAircraftSpeedHeadingHeight`
- 当前 LaViC 想定中，巡查无人机通常暴露 `NewHeading`
- 当前 LaViC 想定中，灭火弹通常暴露 `releaseFireSuppressionBomb`
- 无人机持续观测命令必须使用发现火源的无人机执行 `NewHeading`
- `NewHeading` 参数必须包含 `targetId` 和 LaViC 位置变量 `params`
- `NewHeading` 的 `params.params` 必须是五维 `Location`：`[lon, lat, hgt, ref, simTime]`
- UAV 观测航点必须位于火源附近，不得直接使用火源中心坐标；推荐距离火源中心 150-250 米，声明 `minimumObservationDistanceMeters: 150`、`preferredObservationDistanceMeters: 200` 和 `observationRadiusMeters: 250`，由通用参数归一器确保下发航点落在该范围
- 灭火飞机分配必须等待 UAV 指点飞行意图建立后，同一 UAV 在至少 2 个不同 tick 持续产生同一火源的有效回波
- 投弹必须等待已分配灭火飞机自身感知到同一火源；接近任务状态、距离、UAV 回波、其他飞机回波和载荷回波均不能替代该证据
- 灭火弹释放命令必须包含 `targetId`、`dropLocation`、`dropRadiusMeters`
- 每条灭火弹释放命令只消耗一枚 `fire_suppression_bomb`
- 不允许对火源下发 `markFireSuppressionHit`、`LifeSpanInvalidStopStepClearRes` 或任何人工灭火动作

`NewHeading` 示例：

```json
{
  "name": "world.entity.command.action",
  "payload": {
    "agent_id": "uav-observer-01",
    "action": "NewHeading",
    "params": {
      "targetId": "fire-source-001",
      "params": ["119.955800", "30.752400", "200", "0", "0"]
    }
  }
}
```
