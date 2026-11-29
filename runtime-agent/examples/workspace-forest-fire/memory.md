# Memory

跨 tick 记忆重点：

- 最近一次确认的两处 `fire_source_detected`
- 已分配的灭火飞机 `aircraftId`
- 已绑定的灭火载荷 `payloadId`
- 每处火源已经接受的灭火弹数量
- 最近一次已派发的 `dispatch_order`
- 最近一次已接受的 UAV `NewHeading` 指点观测
- 每处火源的 UAV 观测航点：`fireSourceId + observedBy + waypoint + fireLocation`
- 每处火源的有效观测建立状态：`fireSourceId + observedBy + NewHeading accepted/applied + 同一 UAV 后续有效目标更新`
- 最近一次已接受的 `setAircraftSpeedHeadingHeight`
- 每个灭火飞机接近任务对应的 `fireSourceId + aircraftId`，以及该飞机自身最近一次火源回波 tick
- 最近一次已接受的 `releaseFireSuppressionBomb`
- 最近一次由 `resource_assignment` / `dispatch_order` 派生出的目标绑定飞行 TODO

去重要求：

- 同一 `fireSourceId + aircraftId` 组合，若已成功派发，不要在后续 tick 重复下发
- 同一 `fireSourceId + observedBy` 组合，若已有 accepted/applied 的 `NewHeading`，不要在后续 tick 重复下发
- 同一 `fireSourceId` 未形成有效观测前，不要生成 `resource_assignment` 或灭火飞机飞行 TODO
- 同一 `fireSourceId + payloadId` 组合，若已成功释放，不要在后续 tick 重复下发
- 同一 `fireSourceId + aircraftId` 尚无该飞机自身后续火源回波时，不要生成投弹 TaskGoal
- 同一 `aircraftId` 在未补给前只能消耗一枚灭火弹
- 同一 `payloadId` 只能释放一次
- 同一火源达到两枚已接受灭火弹后，不要继续派发
