# Gaeactor CLI Interface Specification

## 1. Purpose

This document is the implementation-facing interface reference for `gaeactor-cli`.

It is intended to answer the practical questions that come up when starting the standalone module:

- what command names should exist first
- what the command envelope should look like
- what adapter interfaces should be implemented
- how capability reporting should work
- what result and error shapes should be normalized

This document should be used together with:

- `CLI_DEVELOPMENT_GUIDE.md`
- `CLI_CONTROL_PLANE.md`
- `CLI_LEGACY_BRIDGE.md`

---

## 2. Module Name

Standalone module name:

- `gaeactor-cli`

This specification assumes:

- `gaeactor-cli` is not embedded into `gaeactor-engine`
- `gaeactor-cli` is allowed to call legacy backends through adapters
- `gaeactor-cli` owns the external command contract
- `gaeactor-cli` is the current module root
- current backend repository is `../GaeactorEngineDynaModex`

---

## 3. First Version Scope

The first version should implement:

- canonical command namespace
- shortcut to canonical compilation
- command envelope
- command result envelope
- capability registry
- `zod` schema validation for all first-version contracts
- `EnvIpcAdapter`
- `HubHttpAdapter`
- basic audit log
- simple `Fastify` HTTP gateway and `ws` event channel

The first version should not implement:

- replay engine
- full engine snapshot export
- deterministic tick scheduling
- arbitrary world mutation

---

### 3.1 Implementation baseline

The expected phase-one implementation baseline is:

- `Node.js 20`
- `TypeScript 5`
- `Fastify`
- `ws`
- `zod`
- `pino`
- `vitest`

Contract guidance:

- define command/result/event/capability contracts in `zod`
- infer TypeScript types from the schema definitions
- keep transport handlers thin and delegate normalization into typed modules

## 4. Command Namespace Rules

Canonical command names should follow:

```text
<domain>.<resource>.<action>
```

Examples:

- `environment.query.overview`
- `environment.patch.apply.weather`
- `world.entity.query.runtime`
- `world.entity.command.action`
- `simulation.runtime.speed.set`
- `events.query.page`

Rules:

1. use lowercase only
2. use `.` as the only namespace separator
3. make the last segment an action verb
4. keep resource names domain meaningful
5. do not encode transport details into command names

Avoid:

- `postWeather`
- `hub.agent.action`
- `ipc.env.query`

---

## 5. First Canonical Command Set

## 5.1 Environment commands

### `environment.query.overview`

Purpose:

- fetch normalized environment overview information

Suggested payload:

```json
{}
```

Primary backend:

- `EnvIpcAdapter`

Legacy target:

- `getOverview`

### `environment.patch.apply.weather`

Purpose:

- write custom weather models into legacy environment service

Suggested payload:

```json
{
  "area_id": "weather_area_1",
  "model": {}
}
```

Primary backend:

- `EnvIpcAdapter`

Legacy target:

- `setCustomWeather`

### `environment.patch.apply.buildings`

Purpose:

- write custom building geometry into legacy environment service

Suggested payload:

```json
{
  "area_id": "building_area_1",
  "geojson": {}
}
```

Primary backend:

- `EnvIpcAdapter`

Legacy target:

- `setCustomBuildings`

### `environment.query.collision`

Purpose:

- run collision/intersection query against environment service

Suggested payload:

```json
{
  "objects": [],
  "options": {}
}
```

Primary backend:

- `EnvIpcAdapter`

Legacy target:

- `checkCollision`

## 5.2 Entity and runtime query commands

### `world.entity.query.loaded`

Purpose:

- fetch loaded entity/instance list

Primary backend:

- `HubHttpAdapter`

Legacy target:

- existing `AgentService` loaded-instance query route

### `world.entity.query.runtime`

Purpose:

- fetch runtime state for selected entities

Primary backend:

- `HubHttpAdapter`

Legacy target:

- existing `AgentService` runtime query route

### `world.entity.command.action`

Purpose:

- send entity or group action command

Primary backend:

- `HubHttpAdapter`

Legacy target:

- existing `AgentService` action route

## 5.3 Simulation and events

### `simulation.runtime.speed.set`

Purpose:

- set runtime speed or equivalent control already supported by legacy backend

Primary backend:

- `HubHttpAdapter`

Legacy target:

- running speed route

### `events.query.page`

Purpose:

- query paged event data from current backend

Primary backend:

- `HubHttpAdapter`

Legacy target:

- events page query route

---

## 6. Suggested Shortcut Set

Shortcut commands are only syntax sugar.

They should compile into canonical commands.

Suggested shortcuts:

- `env +overview`
- `env +set-weather`
- `env +set-buildings`
- `env +collision-check`
- `entity +list`
- `entity +runtime`
- `entity +action`
- `sim +speed`
- `events +page`

Example:

```text
env +overview
```

Compiles to:

```json
{
  "name": "environment.query.overview",
  "payload": {}
}
```

---

## 7. Command Envelope

Every canonical command should be represented using a stable envelope.

Suggested baseline shape:

```json
{
  "command_id": "cmd-01H...",
  "session_id": "ses-01H...",
  "actor": {
    "actor_id": "user-01",
    "actor_type": "human",
    "roles": ["admin"],
    "scopes": ["environment.write"],
    "source_adapter": "cli"
  },
  "name": "environment.patch.apply.weather",
  "version": "v1",
  "timing": {
    "submitted_at": "2026-04-03T12:00:00Z",
    "apply_mode": "immediate"
  },
  "execution": {
    "dry_run": false,
    "idempotency_key": "weather-area-1",
    "priority": "normal"
  },
  "payload": {
    "area_id": "weather_area_1",
    "model": {}
  }
}
```

## 7.1 Required fields

Required top-level fields:

- `command_id`
- `session_id`
- `actor`
- `name`
- `version`
- `payload`

Required actor fields:

- `actor_id`
- `actor_type`
- `roles`
- `source_adapter`

Required execution fields:

- `dry_run`

## 7.2 Apply mode for phase one

In phase one, support only:

- `immediate`

Reason:

- legacy backend does not expose a reliable tick-boundary command scheduler

Future values may include:

- `next_tick`
- `scheduled_tick`

But those should not be claimed before the backend can support them truthfully.

---

## 8. Command Result Envelope

Suggested normalized result:

```json
{
  "command_id": "cmd-01H...",
  "session_id": "ses-01H...",
  "accepted": true,
  "status": "applied",
  "handled_by": "env.ipc",
  "backend": "legacy-cpp",
  "dry_run": false,
  "policy": {
    "allowed": true,
    "rule_id": "allow.environment.write"
  },
  "trace": {
    "adapter": "EnvIpcAdapter",
    "legacy_method": "setCustomWeather"
  },
  "data": {
    "ok": true
  },
  "errors": []
}
```

## 8.1 Status vocabulary

Allowed status values:

- `rejected`
- `accepted`
- `applied`
- `failed`
- `unsupported`

For phase one, avoid extra states unless needed.

---

## 9. Normalized Error Shape

Suggested error object:

```json
{
  "code": "capability_missing",
  "message": "backend does not support replay.seek",
  "details": {
    "backend": "legacy-cpp",
    "command": "replay.seek"
  }
}
```

Allowed top-level error codes:

- `invalid_command`
- `invalid_payload`
- `session_not_found`
- `permission_denied`
- `capability_missing`
- `backend_timeout`
- `backend_error`
- `unsupported`

---

## 10. Capability Registry

The capability registry should be explicit and queryable.

Suggested shape:

```json
{
  "backend": "legacy-cpp",
  "version": "v1",
  "capabilities": {
    "environment.query.overview": true,
    "environment.patch.apply.weather": true,
    "environment.patch.apply.buildings": true,
    "environment.query.collision": true,
    "world.entity.query.loaded": true,
    "world.entity.query.runtime": true,
    "world.entity.command.action": true,
    "simulation.runtime.speed.set": true,
    "events.query.page": true,
    "replay.seek": false,
    "snapshot.export.full": false
  }
}
```

## 10.1 Capability lookup commands

Suggested commands:

- `capabilities.get`
- `schema.command.get`

`capabilities.get` should answer what the current backend can do.
`schema.command.get` should answer what the command means and whether it is available.

---

## 11. Adapter Interfaces

The bridge should hide legacy details behind adapter contracts.

## 11.1 `ICommandAdapter`

Suggested responsibility:

- report supported command names
- execute normalized command envelopes

Suggested interface shape:

```text
interface ICommandAdapter {
  adapter_name() -> string
  supported_commands() -> list<string>
  execute(command_envelope) -> command_result
}
```

## 11.2 `HubHttpAdapter`

Suggested responsibilities:

- call legacy hub HTTP APIs
- map canonical commands to DTO requests
- normalize hub responses

Required support in phase one:

- `world.entity.query.loaded`
- `world.entity.query.runtime`
- `world.entity.command.action`
- `simulation.runtime.speed.set`
- `events.query.page`

Suggested internal mapping table:

```json
{
  "world.entity.query.loaded": "AgentService.outputAgentLoadedInstancesData",
  "world.entity.query.runtime": "AgentService.inputAgentRuntimeQuery",
  "world.entity.command.action": "AgentService.inputAgentAction",
  "simulation.runtime.speed.set": "AgentService.inputRunningSpeed",
  "events.query.page": "AgentService.inputEventsPageQuery"
}
```

This table is intentionally logical, not transport exact.
The adapter owns the translation into actual HTTP calls.

## 11.3 `EnvIpcAdapter`

Suggested responsibilities:

- call `EnvironmentService` using local IPC
- map canonical commands to `method + params`
- normalize response shape

Required support in phase one:

- `environment.query.overview`
- `environment.patch.apply.weather`
- `environment.patch.apply.buildings`
- `environment.query.collision`

Suggested internal mapping table:

```json
{
  "environment.query.overview": "getOverview",
  "environment.patch.apply.weather": "setCustomWeather",
  "environment.patch.apply.buildings": "setCustomBuildings",
  "environment.query.collision": "checkCollision"
}
```

## 11.4 `EventBusAdapter`

Suggested responsibilities:

- subscribe to existing transport channels
- normalize raw transport data into CLI events

Phase-one requirement:

- interface only is acceptable
- full implementation may be delayed

Suggested interface shape:

```text
interface IEventBusAdapter {
  adapter_name() -> string
  subscribe(topic_or_filter) -> subscription_id
  unsubscribe(subscription_id) -> bool
  poll() -> list<normalized_event>
}
```

---

## 12. Router Contract

The router should not know transport details.

Its job is:

1. read command name
2. check capability registry
3. select adapter
4. pass envelope
5. return normalized result

Suggested routing table for phase one:

```json
{
  "environment.*": "EnvIpcAdapter",
  "world.entity.query.*": "HubHttpAdapter",
  "world.entity.command.*": "HubHttpAdapter",
  "simulation.runtime.*": "HubHttpAdapter",
  "events.query.*": "HubHttpAdapter"
}
```

---

## 13. Session Contract

Phase-one sessions are control-plane sessions, not engine-native sessions.

Suggested minimum fields:

```json
{
  "session_id": "ses-01H...",
  "backend": "legacy-cpp",
  "backend_targets": {
    "hub_http": "http://127.0.0.1:xxxx",
    "env_ipc": "gaeactor-env-svc"
  },
  "actor": {
    "actor_id": "user-01",
    "roles": ["admin"]
  },
  "status": "running",
  "capability_profile": "legacy-default"
}
```

Allowed phase-one statuses:

- `created`
- `running`
- `closed`

Keep it simple until real replay/live mode split exists.

---

## 14. Audit Record Shape

Each command execution should append an audit entry.

Suggested shape:

```json
{
  "timestamp": "2026-04-03T12:00:00Z",
  "session_id": "ses-01H...",
  "command_id": "cmd-01H...",
  "command_name": "environment.patch.apply.weather",
  "actor_id": "user-01",
  "policy_allowed": true,
  "adapter": "EnvIpcAdapter",
  "backend": "legacy-cpp",
  "result_status": "applied"
}
```

For phase one, file-based NDJSON logging is enough.

---

## 15. Schema Lookup Commands

To make the CLI Agent-friendly, the first version should support schema lookup.

Suggested canonical commands:

- `schema.command.get`
- `capabilities.get`

### `schema.command.get`

Suggested payload:

```json
{
  "name": "environment.patch.apply.weather"
}
```

Expected result fields:

- `name`
- `version`
- `payload_schema`
- `supported`
- `adapter`

### `capabilities.get`

Suggested payload:

```json
{}
```

Expected result:

- backend capability map

---

## 16. Recommended Test Matrix

The first implementation should at least test:

1. shortcut to canonical compilation
2. invalid command rejection
3. invalid payload rejection
4. unsupported command capability response
5. `EnvIpcAdapter` request mapping
6. `HubHttpAdapter` route mapping
7. router adapter selection
8. audit entry creation
9. dry-run bypass of backend execution
10. schema lookup for all phase-one commands

---

## 17. Summary

This specification defines the first stable external interface for `gaeactor-cli`.

The most important implementation rule is:

`canonical commands stay stable, adapters hide backend churn`

If that rule holds, the standalone CLI module can begin on top of the current C++ runtime and survive later backend replacement cleanly.



