# CLI Legacy Bridge Design

## 1. Goal

This document narrows the CLI design to a practical first step:

build a `CLI / control-plane isolation layer` on top of the current `gaeactor` runtime, without changing the engine internals first.

The purpose of this layer is:

- isolate external callers from current engine details
- normalize the command model now
- preserve room for future Rust engine migration
- avoid polluting existing C++ services with new control semantics

This is a compatibility-first design.

---

## 2. Key Decision

The first CLI implementation should be a new standalone sidecar service, not a rewrite of `gaeactor-hub`.

Suggested component:

- `gaeactor-cli`

Relative location:

- `./`

This new service sits in front of current runtime services and translates stable canonical commands into legacy calls.

That gives us:

- stable external contract
- minimal impact on current engine code
- freedom to swap backend adapters later

---

## 3. Current Runtime Anchors We Can Reuse

The existing codebase already exposes good attachment points.

## 3.1 `gaeactor-hub`

`gaeactor-hub` already acts like a process-level entry point and service aggregator:

- owns HTTP server startup
- owns transport startup
- passes incoming HTTP data into `DriverPool`
- already has an `AgentService` HTTP facade

Relevant files:

- `../GaeactorEngineDynaModex/dyniel/gaeactor-hub/gaeactor_hub_instance.cpp`
- `../GaeactorEngineDynaModex/dyniel/gaeactor-hub/httpserver/service/AgentService.hpp`

## 3.2 `EnvironmentService`

`EnvironmentService` already exposes a clean local RPC model:

- `method + params -> QJsonObject result`
- synchronous client wrapper through `EnvServiceClientHub`
- explicit methods such as `getWeather`, `setCustomWeather`, `setCustomBuildings`, `checkCollision`

Relevant files:

- `../GaeactorEngineDynaModex/dyniel/gaeactor-environment-service/src/EnvironmentService.h`
- `../GaeactorEngineDynaModex/dyniel/gaeactor-environment-service/src/EnvironmentService.cpp`
- `../GaeactorEngineDynaModex/dyniel/gaeactor-hub/env/EnvServiceClientHub.cpp`

## 3.3 `AgentService`

`AgentService` already concentrates many higher-level actions and queries behind typed DTO methods.

Important examples:

- agent load/input
- runtime update
- experiment config/start
- agent action
- running speed
- runtime query
- events query
- environment custom weather/building input

Relevant file:

- `../GaeactorEngineDynaModex/dyniel/gaeactor-hub/httpserver/service/AgentService.hpp`

This is enough to build a first compatibility bridge without changing engine internals.

---

## 4. Recommended Deployment Shape

```mermaid
flowchart LR
    U["Human / Agent / Script"] --> C["gaeactor-cli"]
    C --> H["gaeactor-hub HTTP facade"]
    C --> E["EnvironmentService IPC"]
    C --> B["GaeaComm / eCAL / transport subscriptions"]
    H --> G["Current gaeactor runtime"]
    E --> G
    B --> C
```

### 4.1 Why sidecar is better than in-process embedding

If we put the new CLI semantics directly into `gaeactor-hub` now:

- old HTTP semantics and new canonical semantics will get mixed
- policy/session logic will couple to legacy DTOs
- future migration to Rust adapters becomes harder

If we keep it as a sidecar:

- current runtime stays mostly unchanged
- new CLI layer remains transport-agnostic
- backend adapters can evolve independently

---

## 5. Layered Structure For The First Implementation

Suggested structure:

```text
./
  gateway/
  command/
  policy/
  session/
  routing/
  adapters/
  observe/
  audit/
```

## 5.1 `gateway/`

Responsibilities:

- parse terminal input
- expose future HTTP/WS API if needed
- return normalized command results

The first version can start with a terminal-oriented entry and a programmatic JSON input mode.

## 5.2 `command/`

Responsibilities:

- define canonical command names
- compile shortcuts into canonical commands
- build command envelopes
- validate payloads

## 5.3 `policy/`

Responsibilities:

- actor identity
- role and scope checks
- allow/deny rules
- dangerous operation gating

## 5.4 `session/`

Responsibilities:

- create local control sessions
- group commands, traces, and observations
- maintain live vs replay mode

In the first compatibility phase, sessions are control-plane sessions.
They do not require the legacy engine to have native session awareness.

## 5.5 `routing/`

Responsibilities:

- choose correct backend adapter
- map canonical commands to legacy call paths
- normalize backend responses

## 5.6 `adapters/`

The key compatibility layer.

Suggested adapters:

- `HubHttpAdapter`
- `EnvIpcAdapter`
- `EventBusAdapter`
- `SnapshotQueryAdapter`
- `CapabilitiesAdapter`

## 5.7 `observe/`

Responsibilities:

- tail normalized event stream
- fetch query views
- correlate events with commands

## 5.8 `audit/`

Responsibilities:

- command log
- policy decisions
- backend route used
- normalized result records

---

## 6. Backend Adapter Design

The sidecar should not know too much about current engine internals.

Each legacy integration point should be hidden behind a narrow adapter interface.

## 6.1 `HubHttpAdapter`

Purpose:

- call existing `gaeactor-hub` HTTP endpoints
- translate canonical commands into current DTO-shaped requests

Candidate command families:

- experiment lifecycle
- agent create/load/update
- agent action and operation
- runtime query
- event queries
- running speed and simulation controls that already exist

## 6.2 `EnvIpcAdapter`

Purpose:

- call `EnvironmentService` through `EnvServiceClientHub`
- translate environment commands into `method + params`

Candidate command families:

- weather patch
- building patch
- collision check
- overview query
- environment sample/query

## 6.3 `EventBusAdapter`

Purpose:

- subscribe to current transport/event channels
- normalize runtime messages into control-plane events

Candidate sources:

- `GaeaComm`
- eCAL/protobuf channels
- hub-side publish channels

This adapter will be important even before replay exists, because it lets the CLI layer become observable without asking callers to understand raw transport payloads.

## 6.4 `SnapshotQueryAdapter`

Purpose:

- provide read-only state views using currently available query endpoints
- build a pseudo-snapshot from existing runtime query APIs

At first, this may not be a full engine snapshot.
That is acceptable.
The important thing is to expose a stable read contract.

## 6.5 `CapabilitiesAdapter`

Purpose:

- report what the current backend can and cannot do
- make unsupported commands explicit

This is critical for compatibility mode.

Not every canonical command should pretend to work if the legacy backend cannot truly support it.

---

## 7. Canonical Command To Legacy Mapping

The first version should adopt a strict mapping table.

## 7.1 Commands that map well today

These are good first targets:

- `environment.patch.apply.weather`
- `environment.patch.apply.buildings`
- `environment.query.overview`
- `environment.query.collision`
- `world.entity.query.runtime`
- `world.entity.query.loaded`
- `world.entity.command.action`
- `simulation.runtime.speed.set`
- `events.query.page`

These already have clear anchor points in `AgentService` or `EnvironmentService`.

## 7.2 Commands that may map partially

These may exist indirectly and should be introduced behind capability flags:

- `scenario.start`
- `scenario.config.apply`
- `world.entity.spawn`
- `world.entity.remove`
- `world.entity.group.command`
- `simulation.session.pause`
- `simulation.session.resume`

These should only be exposed if the bridge can produce predictable semantics.

## 7.3 Commands that should be declared unsupported for now

Do not fake support for these unless backend behavior is real:

- `replay.load`
- `replay.seek`
- `snapshot.export.full`
- `simulation.session.fork`
- precise deterministic command scheduling at tick boundaries

The compatibility bridge should return:

- `unsupported`
- `not_implemented_by_backend`
- or `capability_missing`

instead of silently degrading behavior.

---

## 8. Capability Registry

Compatibility mode should ship with a backend capability registry.

Suggested structure:

```json
{
  "backend": "legacy-cpp",
  "capabilities": {
    "environment.custom_weather.write": true,
    "environment.custom_buildings.write": true,
    "environment.collision.query": true,
    "entity.runtime.query": true,
    "events.page.query": true,
    "simulation.pause_resume": false,
    "replay.seek": false,
    "snapshot.full_export": false
  }
}
```

This registry should be surfaced through CLI commands such as:

- `capabilities get`
- `schema command world.entity.spawn`

That way Agents and users do not guess.

---

## 9. Session Model In Compatibility Mode

Because the legacy engine does not appear to expose a full native session model, the first session design should be lightweight and local to the control plane.

A compatibility session should track:

- target backend addresses
- actor identity
- scenario label
- command history
- observation subscriptions
- capability profile

This is enough for:

- audit grouping
- permissions
- trace correlation
- future replay metadata

It is not yet the same thing as an engine-owned simulation session.

That is fine for phase one.

---

## 10. Isolation Strategy

The most important isolation rule is:

`callers never speak to gaeactor-hub or EnvironmentService directly once the control plane exists`

Instead:

- all human commands go through the control plane
- all Agents call canonical commands
- all environment writes go through the control-plane policy checks
- all observations go through normalized query/event outputs

This gives us isolation even before backend replacement happens.

---

## 11. Suggested First Command Set

To keep the first version small and useful, start with a narrow command set.

## 11.1 Environment

- `env +overview`
- `env +set-weather`
- `env +set-buildings`
- `env +collision-check`

Canonical names:

- `environment.query.overview`
- `environment.patch.apply.weather`
- `environment.patch.apply.buildings`
- `environment.query.collision`

## 11.2 Entity and runtime query

- `entity +list`
- `entity +runtime`
- `events +page`

Canonical names:

- `world.entity.query.loaded`
- `world.entity.query.runtime`
- `events.query.page`

## 11.3 Runtime control

- `sim +speed`

Canonical name:

- `simulation.runtime.speed.set`

## 11.4 Action routing

- `entity +action`

Canonical name:

- `world.entity.command.action`

This first command set is enough to prove the bridge architecture without overspecifying unsupported semantics.

---

## 12. Example Translation Flow

```mermaid
sequenceDiagram
    participant U as User or Agent
    participant C as Control Plane
    participant R as Router
    participant H as HubHttpAdapter
    participant E as EnvIpcAdapter
    participant G as Legacy Backend

    U->>C: environment.patch.apply.weather
    C->>C: validate session, policy, payload
    C->>R: route canonical command
    R->>E: setCustomWeather(method, params)
    E->>G: IPC request
    G-->>E: JSON result
    E-->>R: normalized adapter result
    R-->>C: command result
    C-->>U: accepted/applied + trace fields
```

The same pattern should hold for hub HTTP routes.

---

## 13. Implementation Guidance

## 13.1 Do not change old DTOs first

The bridge should consume existing DTOs and endpoints as they are.

Do not start by refactoring `AgentService` request types.

That creates unnecessary risk.

## 13.2 Put normalization in the bridge, not in the legacy services

Legacy services may keep their current naming and payload shapes.

The new canonical model should live in the bridge layer.

## 13.3 Keep adapter logic thin

Adapters should:

- translate
- call
- normalize

They should not hold domain logic that belongs in future engine code.

## 13.4 Build observability early

Even in phase one, the bridge should log:

- canonical command
- backend route selected
- raw backend success/failure
- normalized result

This will save a lot of debugging time.

---

## 14. Phase Plan

## 14.1 Phase A: sidecar shell

Build:

- command parser
- canonical command registry
- capability registry
- lightweight sessions
- audit log

No real backend calls yet.

## 14.2 Phase B: environment integration

Add:

- `EnvIpcAdapter`
- environment commands
- normalized environment results

This is the best first real backend because `EnvironmentService` already has a clean RPC shape.

## 14.3 Phase C: hub integration

Add:

- `HubHttpAdapter`
- entity query and action commands
- event page query
- speed control

## 14.4 Phase D: observation normalization

Add:

- event bus subscription adapter
- trace view
- pseudo-snapshot reads

---

## 15. What Success Looks Like

This bridge is successful if:

1. callers only use canonical commands
2. current engine remains mostly untouched
3. unsupported behavior is explicit
4. environment and entity operations are normalized
5. future backend replacement only requires adapter replacement

That last point matters most.

If this layer is well built, later replacing `HubHttpAdapter` and `EnvIpcAdapter` with Rust adapters becomes an implementation change, not an API redesign.

---

## 16. Summary

The right first move is not to rewrite `gaeactor`.

It is to place a stable standalone `gaeactor-cli` sidecar in front of it.

That sidecar should:

- define canonical commands now
- map them into current hub and environment services
- expose capability-aware behavior
- isolate external users from legacy protocol details

This gives immediate architectural payoff while keeping the current engine running.






