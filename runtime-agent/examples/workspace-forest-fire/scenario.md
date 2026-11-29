# Forest Fire Suppression Scenario

## Entities

- Airport: `forest-airport-001`, name `德清森林防火起降点`, location `{ lon: 119.937843, lat: 30.740826, alt: 200 }`.
- Aircraft: `airtanker-01`, `airtanker-02`, `airtanker-03`, `airtanker-04`, `airtanker-05`.
- Bombs:
  - `fire-bomb-01` mounted on `airtanker-01`, nominal target `fire-source-001`.
  - `fire-bomb-02` mounted on `airtanker-02`, nominal target `fire-source-001`.
  - `fire-bomb-03` mounted on `airtanker-03`, nominal target `fire-source-002`.
  - `fire-bomb-04` mounted on `airtanker-04`, nominal target `fire-source-002`.
  - `fire-bomb-05` mounted on `airtanker-05`, reserve.
- Fire sources:
  - `fire-source-001`, location `{ lon: 119.9526, lat: 30.7524, alt: 200 }`.
  - `fire-source-002`, location `{ lon: 119.9254, lat: 30.7338, alt: 200 }`.

## Sides

- Blue side: `airtanker-01` to `airtanker-05`, `uav-observer-01`, `uav-observer-02`, and `fire-bomb-01` to `fire-bomb-05`.
- Red side: `fire-source-001` and `fire-source-002`.
- The airport remains a neutral scenario support entity.

## Resource Rules

- 每架运-5灭火飞机从 `forest-airport-001` 附近起飞，初始状态为 `ready`。
- 每架灭火飞机仅携带一枚 `fire_suppression_bomb`，首轮一架飞机只释放一枚灭火弹。
- 每处火源需要两枚不同灭火弹命中才可熄灭。
- 灭火弹必须瞄准对应火源位置，火源 OODA 会在 100 米命中半径内自动计数。
- 当前演示首轮应分配四架防火飞机，两架处置 `fire-source-001`，两架处置 `fire-source-002`，第五架保留待命。
- 火源是装备智能体，使用 `iagnt_dynamics_immobility` 固定位置，不允许 workspace agent 对火源下发动作。
- 无人机探测域半径为 1200 米；火源发现应来自无人机靠近后的探测事件，而不是全场大范围感知。

## Command Contract

灭火任务由两类 `world.entity.command.action` 组成：

1. 飞机飞行指令，只允许 `setAircraftSpeedHeadingHeight`。

```json
{
  "name": "world.entity.command.action",
  "payload": {
    "agent_id": "airtanker-01",
    "action": "setAircraftSpeedHeadingHeight",
    "params": {
      "targetId": "fire-source-001",
      "assignedBombId": "fire-bomb-01",
      "CommandSpeedMps": 120,
      "CommandHeadingDeg": 48,
      "CommandHeightM": 200
    }
  }
}
```

2. 灭火弹释放指令，只允许挂载弹执行 `releaseFireSuppressionBomb`。

```json
{
  "name": "world.entity.command.action",
  "payload": {
    "agent_id": "fire-bomb-01",
    "action": "releaseFireSuppressionBomb",
    "params": {
      "targetId": "fire-source-001",
      "TargetFireSourceId": "fire-source-001",
      "TargetLoc_lon": 119.9526,
      "TargetLoc_lat": 30.7524,
      "TargetLoc_hgt": 200,
      "TargetLoc_ref": 1,
      "TargetLoc_simtime": 0,
      "LaunchWpk": "bomb_route_01",
      "carrierAircraftId": "airtanker-01",
      "dropLocation": { "lon": 119.9526, "lat": 30.7524, "alt": 200 },
      "dropRadiusMeters": 100,
      "payloadType": "fire_suppression_bomb",
      "payloadCount": 1
    }
  }
}
```
