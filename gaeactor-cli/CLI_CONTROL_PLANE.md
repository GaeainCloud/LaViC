# CLI Control Plane Design

## 1. Scope

This document defines the `CLI / Control Layer` for `GaeactorEngineDynaModex`.

It does not define:

- engine physics implementation
- Rust world-kernel internals
- UI rendering
- high-level Agent reasoning logic

It defines:

1. the design philosophy of the CLI as a `control plane`
2. the command model exposed to humans and Agents
3. the runtime modules inside the CLI layer
4. the boundary between CLI and Engine
5. the minimum viable implementation path

Recommended phase-one implementation stack:

- `Node.js 20`
- `TypeScript 5`
- `Fastify`
- `ws`
- `zod`
- `pino`
- `vitest`

This document is intentionally independent from engine refactoring.
The control plane should be designed first, and should remain stable even if the engine implementation later moves from C++ to Rust.

For a compatibility-first bridge on top of the current C++ runtime, see `CLI_LEGACY_BRIDGE.md`.
For implementation handoff and standalone module guidance, see `CLI_DEVELOPMENT_GUIDE.md`.
For first-version command and adapter contracts, see `CLI_INTERFACE_SPEC.md`.

---

## 2. Why This Layer Exists

In this architecture, `CLI` does not mean a thin shell wrapper.

It means the system control plane:

- the only supported way for humans, tools, and Agents to influence the simulation
- the place where session lifecycle is managed
- the place where permissions, validation, and audit rules live
- the place where commands become traceable and replayable

Without this layer, the system will drift into unsafe direct coupling:

- Agent writes entity state directly
- UI calls engine internals directly
- plugins mutate world state from side channels
- replay and audit become unreliable

The CLI exists to prevent that drift.

---

## 3. Design Philosophy

The control plane should follow a few hard rules.

### 3.1 Everything external becomes a command

No outside caller mutates engine state directly.

Every external action must become a command first:

- create scenario
- spawn entity
- assign mission
- pause simulation
- inject environment patch
- request snapshot

This gives the system:

- auditability
- replayability
- policy enforcement
- validation
- deterministic sequencing

### 3.2 The CLI is a protocol boundary, not a terminal feature

The terminal UI is only one adapter.

The same command model should serve:

- terminal usage
- HTTP API
- WebSocket control
- IPC/RPC
- test harnesses
- Agent tool calls

The boundary is the protocol, not the text interface.

### 3.3 Engine remains the only world authority

The CLI does not own the simulation truth.

It may cache:

- session metadata
- command logs
- snapshots
- subscription state
- query results

It must not become a second `WorldState`.

### 3.4 Callers express intent, not raw mutation

The system should prefer commands such as:

- `mission.assignment.create`
- `simulation.session.pause`
- `world.entity.spawn`

over commands such as:

- `set_position`
- `set_velocity`
- `write_plugin_memory`

Intent-based commands keep domain meaning visible and keep control inside the engine.

### 3.5 Observability is part of the contract

A command is not complete when it is accepted.

The caller should be able to ask:

- who sent it
- whether it was allowed
- when it was applied
- what engine subsystem handled it
- what events it caused
- whether it can be replayed

### 3.6 Permissions and policy belong here

Permissions should not be scattered across engine internals.

The CLI layer should own:

- actor identity
- roles and scopes
- command allow/deny rules
- destructive action gates
- session ownership

### 3.7 Keep an escape hatch, but not a backdoor

The control plane needs a low-level layer for:

- schema inspection
- raw canonical commands
- debug queries
- replay controls

It must not expose arbitrary internal object mutation.

The low-level layer is for complete coverage, not for bypassing engine constraints.

---

## 4. Practical Reference From `lark-cli`

`lark-cli` is useful here because it treats the CLI as a command system designed for both humans and Agents.

The most relevant idea is its three-layer command architecture:

1. `Shortcuts`
2. `API Commands`
3. `Raw API`

That idea maps well into this project, with one important adaptation:

- our lowest layer must still be constrained by engine safety and determinism
- we should not expose an unrestricted "raw write anything" mode

The transferable lessons are:

- support multiple abstraction levels at the same time
- design commands for machine reliability, not only for human convenience
- make outputs structured by default
- expose schema and dry-run capabilities
- make identity and permissions explicit

---

## 5. Command Layering Model

The control plane should expose three command tiers.

## 5.1 Shortcut layer

This is the ergonomic layer for high-frequency operations.

Examples:

- `sim +pause`
- `sim +step --ticks 10`
- `entity +spawn vehicle_simple`
- `judge +score`
- `scenario +start`

Characteristics:

- short names
- strong defaults
- guard rails for common use
- good for human operators and high-level Agent prompting

Shortcuts are only sugar.
They must compile into canonical commands.

## 5.2 Canonical command layer

This is the real contract of the control plane.

Examples:

- `simulation.session.pause`
- `simulation.session.step`
- `world.entity.spawn`
- `world.entity.command`
- `environment.patch.apply`
- `mission.assignment.create`
- `judge.verdict.request`
- `snapshot.export`

Characteristics:

- stable, versioned names
- typed payloads
- machine-readable results
- strict validation
- suitable for SDKs, tests, Agents, and future APIs

This layer should be considered the source of truth for control semantics.

## 5.3 Admin and debug layer

This is the low-level operator layer.

Examples:

- `schema command world.entity.spawn`
- `schema event physics.contact.reported`
- `session.list`
- `replay.load`
- `replay.seek`
- `debug.trace.command`
- `debug.query.contacts`

Characteristics:

- introspection
- diagnostics
- replay and audit support
- no bypass of core engine rules

---

## 6. Core Domain Objects Of The Control Plane

The CLI layer should be built around a small set of control-plane objects.

## 6.1 Actor

Represents who is issuing a command.

Examples:

- human operator
- scenario planner Agent
- judge Agent
- OODA commander Agent
- automated test harness

Suggested fields:

- `actor_id`
- `actor_type`
- `display_name`
- `roles`
- `scopes`
- `source_adapter`

## 6.2 Session

A session is the lifecycle container around one simulation run or replay run.

Suggested fields:

- `session_id`
- `scenario_id`
- `engine_binding`
- `owner_actor_id`
- `status`
- `created_at`
- `sim_clock_mode`
- `permissions_profile`

Typical statuses:

- `created`
- `running`
- `paused`
- `replaying`
- `completed`
- `aborted`

## 6.3 Command

The unit of requested action.

Commands are immutable inputs into the control plane.

## 6.4 Event

The unit of observable result or world-side effect.

Events are emitted by the engine and normalized by the control plane for subscribers, logs, and replay tools.

## 6.5 Snapshot

A read-only state export associated with a session and a simulation point in time.

Snapshots are used for:

- inspection
- replay checkpoints
- judge reads
- debugging
- scenario evaluation

---

## 7. Command Envelope

Every canonical command should be wrapped in a stable envelope.

Suggested structure:

```json
{
  "command_id": "cmd-01H...",
  "session_id": "ses-01H...",
  "actor": {
    "actor_id": "agent-scenario-planner-01",
    "actor_type": "agent",
    "roles": ["scenario_planner"],
    "source_adapter": "cli"
  },
  "name": "world.entity.spawn",
  "version": "v1",
  "target": {
    "kind": "world",
    "entity_id": null
  },
  "timing": {
    "submitted_at": "2026-04-03T10:20:30Z",
    "apply_mode": "next_tick",
    "deadline": null
  },
  "execution": {
    "dry_run": false,
    "idempotency_key": "spawn-vehicle-a-001",
    "priority": "normal"
  },
  "payload": {
    "template": "VehicleSimple",
    "spawn_pose": {
      "frame": "enu",
      "position": [120.0, 30.0, 0.0],
      "heading_deg": 90.0
    }
  }
}
```

### 7.1 Required envelope concerns

The envelope should always answer:

- who issued the command
- in which session
- what command was requested
- what version of the schema applies
- when it should take effect
- whether it is a dry run
- how duplicates should be handled

### 7.2 Apply modes

Suggested initial apply modes:

- `immediate`
- `next_tick`
- `scheduled_tick`

Notes:

- `immediate` should be used sparingly and mainly for control-plane operations
- world-affecting commands should normally take effect at a defined simulation boundary

### 7.3 Idempotency

Some command classes should support deduplication.

Examples:

- spawn request retries
- repeated pause commands
- external adapter retries after timeout

The control plane should own idempotency handling, not each engine subsystem separately.

---

## 8. Command Result Envelope

The caller needs a normalized result independent of transport.

Suggested structure:

```json
{
  "command_id": "cmd-01H...",
  "session_id": "ses-01H...",
  "accepted": true,
  "status": "applied",
  "handled_by": "simulation.session",
  "applied_at_tick": 420,
  "applied_at_time": "2026-04-03T10:20:31Z",
  "dry_run": false,
  "policy": {
    "allowed": true,
    "rule_id": "allow.scenario_planner.spawn"
  },
  "effects": {
    "event_count": 2,
    "snapshot_ref": "snap-01H..."
  },
  "errors": []
}
```

Suggested statuses:

- `rejected`
- `queued`
- `accepted`
- `applied`
- `failed`
- `expired`

---

## 9. Event Envelope

Events should also be normalized at the control-plane boundary.

Suggested structure:

```json
{
  "event_id": "evt-01H...",
  "session_id": "ses-01H...",
  "tick": 420,
  "sim_time": 42.0,
  "name": "world.entity.spawned",
  "source": {
    "subsystem": "world",
    "entity_id": "entity-vehicle-001"
  },
  "caused_by": {
    "command_id": "cmd-01H..."
  },
  "payload": {
    "entity_id": "entity-vehicle-001",
    "template": "VehicleSimple"
  }
}
```

This matters because replay, judge logic, and observability should not depend on raw engine-specific event object layouts.

---

## 10. Runtime Module Decomposition

The control plane should be modular.

Suggested module split:

```text
control/
  gateway/
  command/
  session/
  policy/
  routing/
  observe/
  replay/
  audit/
```

## 10.1 `gateway/`

Entry adapters for different frontends.

Initial responsibilities:

- terminal adapter
- HTTP adapter
- WebSocket adapter
- Agent adapter
- test harness adapter

Rules:

- translate transport-specific input into canonical command envelopes
- do not implement business semantics here

## 10.2 `command/`

Owns command schemas and parsing logic.

Responsibilities:

- shortcut parsing
- canonical command building
- schema registry
- validation
- version handling

## 10.3 `session/`

Owns session lifecycle.

Responsibilities:

- create and close sessions
- bind session to engine instance
- pause, resume, step
- mode switching between live and replay
- ownership and lease semantics

## 10.4 `policy/`

Owns authorization and safety decisions.

Responsibilities:

- actor authentication context
- role and scope checks
- destructive command confirmation
- session ownership checks
- environment write restrictions

## 10.5 `routing/`

Owns delivery of canonical commands to the correct backend target.

Responsibilities:

- route to engine subsystem
- select live engine vs replay target
- map command types to backend handlers
- enforce sequencing and queueing rules

## 10.6 `observe/`

Owns outward-facing reads.

Responsibilities:

- event subscriptions
- snapshot lookup
- query result normalization
- command trace views
- status dashboards

## 10.7 `replay/`

Owns replay lifecycle.

Responsibilities:

- load replay sources
- seek to tick or time
- replay command and event streams
- compare replay against baseline traces

## 10.8 `audit/`

Owns durable operator records.

Responsibilities:

- append command logs
- append policy decisions
- append execution results
- store actor identity and provenance

---

## 11. Session Model

Sessions are one of the most important parts of the control plane.

They prevent unrelated callers from speaking to a shared engine with no coordination.

## 11.1 Why sessions matter

Sessions give us:

- ownership
- isolation
- lifecycle control
- replay binding
- scoped permissions
- audit grouping

## 11.2 Session capabilities

A session should be able to:

- create a new simulation run
- attach to an existing run
- pause and resume
- single-step by tick count
- bind to a replay source
- export snapshots
- subscribe to events

## 11.3 Session state machine

Suggested minimal state machine:

```mermaid
stateDiagram-v2
    [*] --> Created
    Created --> Running
    Running --> Paused
    Paused --> Running
    Running --> Replaying
    Paused --> Replaying
    Replaying --> Paused
    Running --> Completed
    Paused --> Aborted
    Running --> Aborted
    Completed --> [*]
    Aborted --> [*]
```

---

## 12. Policy And Permission Model

The policy model should be simple at first but explicit from day one.

## 12.1 Roles

Suggested starting roles:

- `admin`
- `scenario_planner`
- `judge`
- `ooda_commander`
- `entity_controller`
- `observer`
- `test_harness`

## 12.2 Scopes

Suggested scopes:

- `simulation.control`
- `world.entity.write`
- `world.entity.read`
- `environment.read`
- `environment.write`
- `mission.write`
- `judge.read`
- `judge.write`
- `snapshot.read`
- `replay.control`

## 12.3 Example policy decisions

- `judge` may read snapshots and subscribe to events, but may not spawn or teleport entities
- `scenario_planner` may create entities and assign missions, but may not overwrite score results
- `observer` may query state but may not issue world-changing commands
- `admin` may use replay and reset commands

The important design choice is not the exact list.

It is that policy lives in the control plane, not as ad hoc checks inside engine code.

---

## 13. Engine Boundary

The control plane should hide engine-specific details from callers.

## 13.1 What the CLI may send into the engine

The control plane may send:

- validated canonical commands
- lifecycle operations
- query requests
- snapshot requests

## 13.2 What the CLI must not do

The control plane must not:

- mutate internal engine objects directly
- hold authoritative entity state
- rewrite physics results
- bypass the engine tick model

## 13.3 Boundary adapter principle

The engine side should expose a small stable adapter surface:

- `submit_command`
- `query_state`
- `subscribe_events`
- `export_snapshot`
- `control_session`

This adapter can point to current C++ services now and to Rust services later.

That keeps the control plane stable through the migration.

---

## 14. Example Command Families

These command families are a good first cut for the canonical layer.

## 14.1 Simulation

- `simulation.session.create`
- `simulation.session.pause`
- `simulation.session.resume`
- `simulation.session.step`
- `simulation.session.abort`

## 14.2 Scenario

- `scenario.create`
- `scenario.start`
- `scenario.stop`
- `scenario.rule.set`

## 14.3 World and entity

- `world.entity.spawn`
- `world.entity.remove`
- `world.entity.command`
- `world.entity.group.command`

## 14.4 Environment

- `environment.patch.apply`
- `environment.zone.define`
- `environment.query.sample`

## 14.5 Mission and command

- `mission.assignment.create`
- `mission.assignment.update`
- `mission.assignment.cancel`

## 14.6 Judge and evaluation

- `judge.score.request`
- `judge.rule.enable`
- `judge.verdict.request`

## 14.7 Observation

- `snapshot.export`
- `event.subscribe`
- `event.unsubscribe`
- `trace.command.get`

## 14.8 Replay and diagnostics

- `replay.load`
- `replay.seek`
- `replay.start`
- `debug.query.contacts`
- `schema.command.get`
- `schema.event.get`

---

## 15. End-To-End Flow

The normal live path should look like this.

```mermaid
sequenceDiagram
    participant A as Agent or Human
    participant G as Gateway Adapter
    participant C as Command Module
    participant P as Policy Engine
    participant S as Session Manager
    participant R as Router
    participant E as Engine Adapter
    participant O as Observe/Audit

    A->>G: submit shortcut or canonical command
    G->>C: normalize into command envelope
    C->>P: validate actor, schema, payload
    P->>S: check session and scope
    S->>R: forward allowed command
    R->>E: submit canonical command
    E-->>R: execution result + events
    R->>O: append audit records
    O-->>A: command result, events, snapshot refs
```

This flow should remain stable across transports.

---

## 16. Recommended Implementation Order

Because the engine is intentionally out of scope for now, the control plane can be designed and implemented in stages.

## 16.1 Phase 1: contract-first CLI skeleton

Build:

- shortcut parser
- canonical command schemas
- command envelope
- command result envelope
- session registry
- basic policy engine
- file-based or in-memory audit log
- stub engine adapter

Success criteria:

- commands can be validated without a real engine
- role checks work
- dry-run works
- command traces are inspectable

## 16.2 Phase 2: live engine adapter

Connect:

- current `gaeactor-hub`
- current environment service
- current instagent runtime

Success criteria:

- canonical commands can route into current runtime
- events can be normalized
- snapshots can be referenced from the CLI layer

## 16.3 Phase 3: replay and diagnostics

Add:

- replay binding
- trace browsing
- schema introspection commands
- command/event export

## 16.4 Phase 4: Agent-native ergonomics

Add:

- stronger shortcut families
- batched command submission
- planning-friendly structured outputs
- command suggestions

---

## 17. Testing Strategy For The CLI Layer

The control plane should be tested separately from physics and simulation correctness.

## 17.1 Unit tests

Target:

- shortcut parsing
- canonical command validation
- envelope building
- policy checks
- session state transitions
- routing table behavior

## 17.2 Contract tests

Target:

- command schema compatibility
- result schema compatibility
- event schema compatibility
- version upgrades and deprecations

## 17.3 Adapter tests

Target:

- terminal input normalization
- HTTP request normalization
- Agent adapter normalization
- engine adapter response normalization

## 17.4 End-to-end control tests

Target:

- submit command -> observe result
- dry-run -> no engine side effect
- denied command -> audit record present
- replay command -> correct session mode transition

## 17.5 Must-pass initial test list

1. `shortcut_compiles_to_expected_canonical_command`
2. `invalid_payload_is_rejected_before_routing`
3. `insufficient_scope_is_denied`
4. `dry_run_does_not_call_engine_adapter`
5. `session_pause_resume_transitions_are_valid`
6. `duplicate_idempotency_key_is_not_applied_twice`
7. `command_result_contains_policy_and_trace_fields`
8. `event_stream_is_normalized_to_control_plane_schema`
9. `replay_mode_rejects_live_only_commands`
10. `all_denied_commands_are_audited`

---

## 18. MVP Recommendation

If the immediate goal is to get the CLI layer moving without changing the engine, the best MVP is:

1. define the canonical command namespace
2. implement the command envelope
3. implement session lifecycle and policy checks
4. implement a stub engine adapter
5. add structured command results and event envelopes
6. expose one terminal adapter and one programmatic adapter

This is enough to lock the control-plane contract before deeper engine changes start.

---

## 19. Summary

The CLI layer should be treated as a control plane, not as a shell wrapper.

Its job is to make the simulation:

- controllable
- inspectable
- replayable
- policy-safe
- Agent-friendly

The most important architectural move is to make all outside influence flow through stable canonical commands.

That decision will pay off regardless of whether the engine behind it stays C++ for now or moves to Rust later.


