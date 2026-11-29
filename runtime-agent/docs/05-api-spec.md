# 接口文档

## 1. 说明

接口分两类：

- `runtime-agent` 自己暴露的管理接口
- `gaeactor-cli` 对 `runtime-agent` 暴露的控制平面接口

## 2. Runtime-Agent 管理接口

### 2.1 `POST /api/runtime/scenarios/load`

作用：

- 加载某个想定 workspace

请求：

```json
{
  "recordSig": "sr_231402972089597952",
  "workspacePath": "/data/runtime-agent/workspaces/sr_231402972089597952"
}
```

响应：

```json
{
  "recordSig": "sr_231402972089597952",
  "status": "loaded",
  "agents": 4,
  "workflows": 2
}
```

### 2.2 `POST /api/runtime/sessions/start`

作用：

- 启动某个想定 session

请求：

```json
{
  "recordSig": "sr_231402972089597952",
  "workflow": "battle-loop.prose.md"
}
```

响应：

```json
{
  "recordSig": "sr_231402972089597952",
  "status": "started",
  "tickHz": 1
}
```

### 2.3 `POST /api/runtime/sessions/stop`

作用：

- 停止某个 session

请求：

```json
{
  "recordSig": "sr_231402972089597952"
}
```

响应：

```json
{
  "recordSig": "sr_231402972089597952",
  "status": "stopped"
}
```

### 2.4 `GET /api/runtime/sessions/:recordSig/state`

作用：

- 获取 session 当前黑板状态摘要

响应字段建议：

- `recordSig`
- `tickId`
- `simTime`
- `activeAgents`
- `lastDispatch`
- `health`

### 2.5 `GET /api/runtime/sessions/:recordSig/ticks/:tickId`

作用：

- 查询某个 tick 的 proposal、review、dispatch 结果

## 3. gaeactor-cli 控制平面接口

说明：

- `runtime-agent` 逻辑上依赖 `ControlPlaneClient`
- 以下接口是 `gaeactor-cli` 的推荐 HTTP/WS 绑定形态
- 实际 transport 可以变化，但 payload 应尽量保持 envelope 化

### 3.1 `GET /runtime/snapshot`

作用：

- 为 runtime-agent 提供统一世界状态快照

请求：

```http
GET /runtime/snapshot?recordSig=sr_231402972089597952&view=compact
```

响应：

```json
{
  "recordSig": "sr_231402972089597952",
  "sessionId": "cli_s_001",
  "schemaVersion": "v1",
  "snapshotRef": "snap_1284",
  "tickTime": 1712345678.123,
  "simTime": 532.4,
  "stepFreq": 20.0,
  "platforms": [],
  "tracks": [],
  "targets": [],
  "formations": [],
  "resourceState": [],
  "recentEvents": [],
  "commandAcks": [],
  "health": {
    "gaeactor": "ready",
    "connectWs": true,
    "logWs": true
  }
}
```

字段要求：

- 时间字段必须完整
- 快照必须可用于单 tick 决策
- 允许 `compact/full` 两种视图
- 应返回可审计的 `snapshotRef` 或 `snapshotHash`

### 3.2 `WS /runtime/events/:recordSig`

作用：

- 推送增量事件，减少 snapshot 轮询成本

事件类型：

- `track_update`
- `platform_update`
- `event_summary`
- `command_ack`
- `health_change`

示例：

```json
{
  "eventId": "evt_1284_01",
  "sessionId": "cli_s_001",
  "type": "event_summary",
  "recordSig": "sr_231402972089597952",
  "tickId": 1284,
  "simTime": 533.1,
  "source": {
    "subsystem": "gaeactor-cli"
  },
  "payload": {
    "newEvents": 3,
    "highPriorityTargets": ["T021"]
  }
}
```

### 3.3 `POST /runtime/dispatch/batch`

作用：

- 接收某一 tick 的批准动作，并统一处理幂等、节流和下发
- `runtime-agent` 应提交 canonical command envelopes，而不是裸 primitive action

请求：

```json
{
  "recordSig": "sr_231402972089597952",
  "sessionId": "cli_s_001",
  "tickId": 1284,
  "planId": "plan_1284_a",
  "commands": [
    {
      "commandId": "cmd_1",
      "actor": {
        "actorId": "blue-air-defense-1",
        "actorType": "agent",
        "roles": ["tactic"],
        "sourceAdapter": "runtime-agent"
      },
      "name": "world.entity.command.action",
      "version": "v1",
      "execution": {
        "dryRun": false,
        "idempotencyKey": "sr_231402972089597952:1284:A001:SET_TARGET:T021"
      },
      "payload": {
        "actionType": "SET_TARGET",
        "agentId": "A001",
        "targetId": "T021",
        "params": {}
      }
    },
    {
      "commandId": "cmd_2",
      "actor": {
        "actorId": "blue-air-defense-1",
        "actorType": "agent",
        "roles": ["tactic"],
        "sourceAdapter": "runtime-agent"
      },
      "name": "world.entity.command.action",
      "version": "v1",
      "execution": {
        "dryRun": false,
        "idempotencyKey": "sr_231402972089597952:1284:A001:FIRE:T021:W03"
      },
      "payload": {
        "actionType": "FIRE",
        "agentId": "A001",
        "targetId": "T021",
        "params": {
          "weaponId": "W03"
        }
      }
    }
  ]
}
```

响应：

```json
{
  "recordSig": "sr_231402972089597952",
  "tickId": 1284,
  "results": [
    {
      "commandId": "cmd_1",
      "status": "ACCEPTED",
      "handledBy": "world.entity.command.action",
      "policy": {
        "allowed": true
      }
    },
    {
      "commandId": "cmd_2",
      "status": "ACCEPTED",
      "handledBy": "world.entity.command.action",
      "policy": {
        "allowed": true
      }
    }
  ]
}
```

### 3.4 `POST /runtime/audit/tick`

作用：

- 写入每个 tick 的审计数据

请求：

```json
{
  "recordSig": "sr_231402972089597952",
  "sessionId": "cli_s_001",
  "tickId": 1284,
  "snapshotHash": "sha256:1234567890",
  "proposals": [],
  "reviewDecision": {},
  "dispatchResult": {},
  "commandResults": [],
  "controlPlaneTrace": {
    "backend": "gaeactor-cli"
  }
}
```

响应：

```json
{
  "recordSig": "sr_231402972089597952",
  "tickId": 1284,
  "status": "stored"
}
```

### 3.5 `GET /runtime/capabilities`

作用：

- 获取当前控制平面后端的 capability map

至少应覆盖：

- command 是否支持
- replay / snapshot / dispatch 能力
- policy / schema 能力

### 3.6 `GET /runtime/schema/commands/:name`

作用：

- 获取某个 canonical command 的 schema 与可用性

至少应覆盖：

- `name`
- `version`
- `payloadSchema`
- `supported`
- `requiredScopes`

## 4. Internal Primitive Action 协议

允许枚举：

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

统一字段：

- `commandId`
- `type`
- `agentId`
- `targetId?`
- `params?`
- `ttlMs?`
- `idempotencyKey`

说明：

- 这些 action 只在 `runtime-agent` 内部使用
- 对外下发前必须编译为 `gaeactor-cli` canonical commands

## 5. Proposal 协议

建议字段：

- `proposalId`
- `agentId`
- `tickId`
- `type`
- `confidence`
- `rationale`
- `actions`
- `consumes`

## 6. ReviewDecision 协议

建议字段：

- `tickId`
- `approvedActions`
- `rejectedActions`
- `notes`
