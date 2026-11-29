# GaeactorEngineV2 Development Guide

## 1. Purpose

This document defines the implementation architecture for `GaeactorEngineV2`.

It is not only a design note. It is the working development contract for:

- crate boundaries
- implementation order
- Java backend integration
- phase planning
- review and task decomposition

The most important architectural decision has changed:

- previous direction: environment-first
- current direction: kernel-first

That means phase 1 will focus on reconstructing the core runtime capabilities
of `GaeactorEngine` and `GaeactorEngineDynaModex` in Rust before adding the new
environment layer.

## 2. Architectural Position

### 2.1 What V2 is

`GaeactorEngineV2` is a new Rust-native simulation engine for LaViC that
prioritizes:

- runtime control
- entity evolution
- events and replay
- dynamics and model hosting
- Java backend integration

It is a new project, built in parallel, with no requirement to preserve old
internal C++ structure.

### 2.2 What V2 is not

`GaeactorEngineV2` is not:

- a one-to-one folder port of the old C++ repository layout
- a Qt continuation
- a binary compatibility wrapper around the old engine
- an environment solver before the runtime skeleton exists

### 2.3 Core decision

Phase 1 will preserve and rebuild the old engine's core functional chain:

- simulation lifecycle
- experiment and runtime control
- agent ingestion
- event generation and review
- evaluation flow
- dynamics hosting
- Java backend contract

Only after this chain is stable do we expand:

- environment fields
- propagation
- sensing under environment penalties

## 3. Why the Architecture Changed

The old plan leaned too early into environment fidelity. That sounds attractive,
but it creates a structural problem:

- no stable runtime shell
- no mature event contract
- no replay discipline
- no clear place for DynaModex-derived capabilities

The result would be a strong environment module hanging off a weak engine
foundation.

That is backwards for this codebase.

The old projects show why:

- [GaeactorEngine](/E:/LaViC-Mono/GaeactorEngine) contains engine, events,
  transmit, environment, tools, and viewer concerns in one large tree
- [GaeactorEngineDynaModex](/E:/LaViC-Mono/GaeactorEngineDynaModex) contains
  runtime, services, plugins, dynamics, tests, and integration assets in a
  mixed layout

The correct move in Rust is not to copy that layout. The correct move is to
separate the long-lived engine responsibilities first.

## 4. Phase Strategy

### 4.1 Phase 1

Phase 1 rebuilds the runtime heart of the old engine.

Scope:

- process and service host
- Java backend compatible HTTP API
- world and runtime control skeleton
- entity ingestion and indexing
- event flow and review flow
- replay and evaluation output plumbing
- dynamics and model plugin hosting

Out of scope:

- advanced environment fields
- fire and smoke propagation
- sensing under full environment coupling

### 4.2 Phase 2

Phase 2 builds on the phase 1 runtime.

Scope:

- environment fields
- propagation
- sensing models influenced by environment
- finer-grained coupled evolution

This sequencing is intentional. It lets the environment layer attach to a
stable runtime instead of defining the runtime by accident.

## 5. New Top-Level Architecture

```mermaid
flowchart LR
    A["Java Backend"] --> B["gaeactor-compat-java"]
    B --> C["gaeactor-app"]
    C --> D["gaeactor-runtime"]
    D --> E["gaeactor-core"]
    D --> F["gaeactor-entity"]
    D --> G["gaeactor-event"]
    D --> H["gaeactor-transmit"]
    D --> I["gaeactor-dynamics"]
    D --> J["gaeactor-replay"]
    D --> K["gaeactor-eval"]
    I --> L["gaeactor-model-sdk"]
    D --> M["gaeactor-scene"]
    N["phase 2"] --> O["gaeactor-field"]
    N --> P["gaeactor-propagation"]
    N --> Q["gaeactor-sensing"]
```

## 6. Crate Responsibilities

### 6.1 Phase 1 first-class crates

- `gaeactor-app`
  process entrypoint, configuration, tracing, service assembly

- `gaeactor-compat-java`
  Java backend HTTP contract, DTO adaptation, request validation, response
  shaping

- `gaeactor-core`
  shared engine-level command and response types, engine status types,
  simulation-facing canonical value objects

- `gaeactor-runtime`
  runtime state machine, lifecycle orchestration, simulation session ownership,
  review and evaluation control flow

- `gaeactor-entity`
  entity records, runtime indexing, entity container model, future agent state
  storage

- `gaeactor-event`
  event envelope definitions, event batches, future event bus abstractions

- `gaeactor-transmit`
  transmission envelopes and integration boundary for runtime state, events,
  reviews, and evaluation outputs

- `gaeactor-scene`
  scenario and unit definitions, scene validation, future scene loading

- `gaeactor-dynamics`
  platform and motion models, dynamics plugin traits, model execution hooks

- `gaeactor-model-sdk`
  plugin descriptor model, long-lived extension surface for dynamics and future
  model categories

- `gaeactor-replay`
  replay deltas, review session state, recorder abstractions

- `gaeactor-eval`
  evaluation plans and evaluation reports

### 6.2 Phase 2 deferred crates

- `gaeactor-field`
  environment fields and overlays

- `gaeactor-propagation`
  fire, smoke, and other propagation models

- `gaeactor-sensing`
  sensor models and visibility or environment-aware penalties

These crates stay in the workspace, but they are not phase 1 drivers.

## 7. Workspace Layout

```text
GaeactorEngineV2/
  Cargo.toml
  README.md
  DEVELOPMENT.md
  crates/
    gaeactor-app/
    gaeactor-compat-java/
    gaeactor-core/
    gaeactor-runtime/
    gaeactor-entity/
    gaeactor-event/
    gaeactor-transmit/
    gaeactor-scene/
    gaeactor-dynamics/
    gaeactor-model-sdk/
    gaeactor-replay/
    gaeactor-eval/
    gaeactor-field/          # phase 2
    gaeactor-propagation/    # phase 2
    gaeactor-sensing/        # phase 2
```

## 8. Mapping Old Capability to New Crates

This section matters more than directory names. It is the bridge from the old
system to the new system.

### 8.1 GaeactorEngine capability mapping

Old capability areas:

- engine runtime
- event engine
- interactions
- transmit
- record and review
- comm-facing integration

V2 mapping:

- runtime lifecycle -> `gaeactor-runtime`
- core command or result types -> `gaeactor-core`
- event handling -> `gaeactor-event`
- transmit and integration boundary -> `gaeactor-transmit`
- replay and review -> `gaeactor-replay`
- Java-facing orchestration -> `gaeactor-compat-java`

### 8.2 GaeactorEngineDynaModex capability mapping

Old capability areas:

- dyniel runtime chain
- plugins
- model hosting
- domain services
- dynamic execution pieces

V2 mapping:

- model plugin contract -> `gaeactor-model-sdk`
- dynamics execution -> `gaeactor-dynamics`
- runtime session ownership -> `gaeactor-runtime`
- output and event publication -> `gaeactor-transmit`
- review and evaluation continuity -> `gaeactor-replay`, `gaeactor-eval`

### 8.3 What is intentionally deferred

The following are intentionally not phase 1 anchors:

- environment field solver
- fire spread solver
- smoke propagation
- environment-aware sensing penalties

They will arrive later, on top of a stable runtime and plugin host.

## 9. Core Runtime Design

### 9.1 Runtime ownership

`gaeactor-runtime` owns the live simulation session state.

It is responsible for:

- current runtime status
- active sim id
- last experiment command
- current review state
- evaluation result cache
- design-time entity catalog populated from `AgentData`
- runtime entity and timeline catalogs populated from `RuntimeData`
- runtime counters and transient operator-facing state

The runtime crate is the correct place for start, pause, resume, stop, review,
and status transitions.

### 9.2 Core shared types

`gaeactor-core` should remain intentionally narrow.

It owns shared canonical types such as:

- `ExperimentCommand`
- `AgentBatch`
- `WeatherInput`
- `BuildingInput`
- `ProgressCommand`
- `ReviewLoadCommand`
- `ReviewControlCommand`
- `EvaluationPlanCommand`
- `EvaluationResult`
- `ReviewSummary`
- `LogDirInfo`
- `EngineStatus`

This keeps DTO adaptation, runtime orchestration, and future engine internals
from collapsing into one crate.

The source layout is now also explicit:

- `commands.rs`
  ingress and control commands shared by runtime and compatibility adapters

- `runtime.rs`
  runtime query and pattern-status response models

- `review.rs`
  review and log-dir metadata models

- `evaluation.rs`
  evaluation plan and result types

- `status.rs`
  engine lifecycle status enum and backend label mapping

### 9.3 Entity layer

`gaeactor-entity` is where agent or platform state should converge.

Phase 1 expectations:

- entity record definition
- entity catalog
- entity count and lookup patterns
- separate design-time agent definitions from runtime-instantiated agents

The source layout now keeps those concerns separate:

- `record.rs`
  canonical entity payload wrapper

- `catalog.rs`
  replace, upsert, lookup, id enumeration, and kind aggregation behavior

Future expectations:

- runtime indices
- entity state snapshots
- class-specific state bags

### 9.4 Event layer

`gaeactor-event` should become the canonical place for emitted engine facts.

Phase 1 expectations:

- simulation event envelope
- event batch definition

The source layout now keeps those parts separate as:

- `event.rs`
  canonical emitted event structure and timestamp assignment

- `batch.rs`
  batch accumulation helpers such as push, count, and latest-event lookup

Future expectations:

- event bus trait
- event filtering
- event persistence hooks

### 9.5 Scene layer

`gaeactor-scene` stays light in phase 1, but it should still own:

- scene metadata
- coordinate reference declarations
- unit policy declarations
- scene-level validation helpers
- normalization targets for `ExperimentConfig` ingestion

The source layout now reflects that split through:

- `definition.rs`
  scene metadata contract

- `policy.rs`
  unit policy contract

- `validator.rs`
  scene validation rules

### 9.6 Evaluation layer

`gaeactor-eval` remains a small crate in phase 1, but its internal source is
now separated into:

- `plan.rs`
  evaluation-plan payload contract

- `report.rs`
  evaluation-result report contract

### 9.5 Transmission layer

`gaeactor-transmit` is the new answer to the old transmit and integration
sprawl.

It defines how the engine publishes:

- runtime state
- events
- review data
- evaluation data

It also becomes the right place later for alternative output transports if
needed.

Phase 1 transmit internals are now split into:

- `channel.rs`
  canonical transmission categories

- `envelope.rs`
  shared message envelope

- `adapter.rs`
  fan-out adapter contract for future socket, queue, or bridge outputs

- `bus.rs`
  in-process shared bus with message retention and adapter dispatch

### 9.7 Runtime module layout

Inside `gaeactor-runtime`, phase 1 implementation is now intentionally split
by responsibility instead of continuing as one growing host file:

- `state.rs`
  shared runtime state container and `SharedSimulationRuntime` shell

- `lifecycle.rs`
  experiment start, ingestion flow, runtime pattern rebuild, and progress
  control, including the internal dynamics tick loop that advances runtime
  agents and emits movement events

- `commands.rs`
  `/PoiCmd`, review control, and evaluation submission paths

- `catalogs.rs`
  design-time plugin or action extraction and runtime catalog rebuild helpers

- `events.rs`
  runtime-state publication and event emission helpers

- `support.rs`
  counters, timestamps, and plugin-kind labeling helpers

## 10. Java Backend Compatibility

### 10.1 Boundary

The only mandatory compatibility target in phase 1 is the Java backend
behavior already implied by:

- [GaeactorUtil.java](/E:/LaViC-Mono/LaViCServiceRemix/lavic_common/src/main/java/com/gaea/cmo/util/GaeactorUtil.java)

DTO references currently live under:

- [lavic_common/src/main/java/com/gaea/doe/gaeactor](/E:/LaViC-Mono/LaViCServiceRemix/lavic_common/src/main/java/com/gaea/doe/gaeactor)

### 10.2 Required phase 1 endpoints

| Endpoint | Method | Responsibility |
|---|---|---|
| `/ExperimentStart` | `POST` | start or append run |
| `/AgentData` | `POST` | ingest agent list |
| `/RuntimeData` | `POST` | accept runtime pattern payload |
| `/AgentRuntimeQuery` | `POST` | accept runtime query payload |
| `/DoctrinesConfig` | `POST` | accept doctrine config |
| `/FormationsData` | `POST` | accept formation config |
| `/InputWeatherCustom` | `POST` | accept weather payload |
| `/InputBuildingCustom` | `POST` | accept building payload |
| `/ExperimentConfig` | `POST` | accept experiment config |
| `/progressCtrl` | `POST` | control runtime progression |
| `/PoiCmd` | `POST` | trigger agent action / mode command |
| `/simulationReview` | `POST` | load review payload |
| `/progressReviewCtrl` | `POST` | control review playback |
| `/getGroupStatus` | `GET` | report status |
| `/getsimreview` | `GET` | return review list |
| `/getlogdir` | `GET` | return log dir metadata |
| `/SystemEvaluatePlan` | `POST` | accept evaluation plan |
| `/getSystemEvaluateResult` | `GET` | return evaluation result |

### 10.3 Contract routing

`gaeactor-compat-java` converts HTTP payloads into:

- `gaeactor-core` command types
- `gaeactor-runtime` orchestration calls

That is the intended dependency flow.

The Java compatibility layer should not become the owner of runtime state.

For V2-only observability, it may expose additive read-model endpoints when the
old Java contract does not already provide a suitable typed query surface. The
current example is `/getRuntimeSnapshot`, which returns scene and runtime
summary state without changing the legacy `/getGroupStatus` semantics. The
same rule now also covers `/getRecentEvents` and `/getReplaySnapshot` for
debug and validation-oriented read access to the event tail and replay tail.
The same compatibility layer now also restores the old manager and hub query
surface for `/AgentQueryRunning`, `/SensingAgentQueryRunning`,
`/AttachAgentQueryRunning`, `/TargetAgentQueryRunning`, `/setHandleAgents`,
`/EventsPageQuery`, and `/FlightQuery` by projecting current Rust runtime
entity, event, and handle-assignment state into legacy DTO shapes.
The same rule now also covers the lighter display-facing endpoints
`/recordCtrl`, `/getRecordCtrl`, `/getSimulationRange`, and
`/FlightReviewQuery`, so those older read and review surfaces no longer need
stub implementations either.
The same compatibility boundary now also covers the remaining legacy
formation, route, sensing, transmission, and script-check endpoints:
`/AgentFormationsQuery`, `/FormationsAgentsQuery`, `/getEdgeInfos`,
`/AgentInfoTrans`, `/AgentInfoTransTarget`, `/requestAgentSensingmediaInfo`,
`/checkRoutePath`, `/checkActionScript`, and `/checkOODAScript`.
Those routes now project the current Rust runtime through old DTO shapes
instead of remaining unimplemented gaps around the migrated engine core.
The same phase 1 adapter now also covers the older hub/controller entrypoints
`/AgentAction`, `/AgentOperate`, `/RunningSpeed`, `/AgentLoadedInstances`,
`/LoadedExperimentConfigs`, `/PatternAgentsLoadedInstances`,
`/AgentLoadedInfos`, `/getRunningSpeed`, `/getEventsNum`,
`/getAttachAgents`, `/getFormations`, `/getAgentsDt`, `/setAgentsDt`,
`/getScriptVersion`, and `/setScriptVersion`, so Java/backend/frontend and
`gaeactor-cli` callers can keep using the legacy URLs while the Rust runtime
owns the actual state and projection logic.
The same boundary now also restores `/FormationsAgentsSet`,
`/SensingMediaQuery`, `/EdgeInfosQuery`, `/AgentToAgentPathQuery`, and
`/getAgentActionMetrics`, with the minimum phase 1 behavior needed for
formation mutation, network neighbor/path lookup, sensing-media lookup, and
legacy action-monitoring queries.

### 10.4 Compatibility module layout

The Java adapter crate is now also split by responsibility:

- `adapters/ingest.rs`
  DTO to command mapping for experiment, agent, runtime, weather, and building
  ingestion

- `adapters/control.rs`
  progress, POI command, review, and evaluation mapping

- `adapters/query.rs`
  runtime query and query-response shaping

- `http/ingest.rs`, `http/control.rs`, `http/query.rs`
  route handlers grouped by request intent instead of one flat route file

The DTO layer now mirrors that split:

- `dto/ingest.rs`
  inbound experiment, agent, runtime, weather, and building payloads

- `dto/control.rs`
  progress, review, and action-command payloads

- `dto/query.rs`
  query payloads

- `dto/responses.rs`
  Java-compatible response payloads

### 10.5 App bootstrap layout

`gaeactor-app` is now also split by startup concern:

- `config.rs`
  bind-address configuration and environment parsing

- `http_app.rs`
  top-level router assembly

- `tracing_support.rs`
  tracing subscriber bootstrap

## 11. Model Hosting Strategy

The most important part of `GaeactorEngineDynaModex` to preserve in phase 1 is
not its old folder layout. It is its role as a model-hosting and dynamic
execution layer.

That role is split into:

- `gaeactor-model-sdk`
  the plugin contract, plugin kinds, bindings, execution context, and
  registry

- `gaeactor-dynamics`
  the built-in model execution host for phase 1 categories such as dynamics,
  path planners, runtime schedulers, and variable decorators

This is where old DynaModex value survives in V2.

### 11.1 Phase 1 plugin categories

The old DynaModex tree makes one thing very clear: "plugin" does not only mean
"dynamics model".

Phase 1 should keep the following categories as first-class concepts:

- dynamics plugins
- path planner plugins
- runtime scheduler plugins
- variable decorator plugins

Other categories already visible in the old project, such as propagator,
sensor cluster, comm cluster, cognitive cluster, and sensor fusion, should stay
in the Rust SDK as known kinds even if their concrete implementations land
later.

Within the phase 1 dynamics bucket, V2 should already recognize a broader
legacy plugin-name surface from DynaModex, not only the first hand-written
ports. That includes approximate builtins for:

- aircraft movers
- carrier-based aircraft
- eVTOL
- ground vehicles and tractor planners
- missile targeting
- submarine and UUV movement
- Simulink bridge dynamics
- SGP4-style orbital stepping

The Rust implementation should also be layered internally:

- host layer:
  plugin registry wiring and execution orchestration
- plugin adapter layer:
  plugin descriptors, binding validation, state entry and exit
- motion kernel layer:
  reusable family-specific motion logic for air, surface, ground, missile,
  orbital, and bridge-style profiles
- common state layer:
  shared kinematics state, serialization helpers, and low-level math utilities

### 11.2 Binding flow

The intended Rust binding flow is:

1. `AgentData` provides design-time plugin declarations
2. runtime extracts plugin templates from those declarations
3. `RuntimeData` instantiates runtime agents
4. runtime resolves each runtime agent to a design template by agent kind
5. `gaeactor-dynamics` initializes plugin state through the shared registry

That preserves the old "agent config binds plugins, runtime instantiates them"
relationship without dragging the old C++ folder layout into Rust.

### 11.3 Action dispatch flow

The old DynaModex runtime also relies heavily on action scripts under `axns`,
especially `dyn_set_mode(...)` command paths triggered through `/PoiCmd`.

Phase 1 Rust behavior should preserve that control chain in a simplified but
explicit form:

1. `AgentData` provides design-time `axns` definitions
2. runtime extracts action templates keyed by `axnKeyword`
3. runtime parses `dyn_set_mode(...)` into an explicit mode command descriptor
4. `/PoiCmd` carries `agentId + parameters[]`
5. runtime resolves the target runtime agent
6. runtime maps the action to scheduler and dynamics bindings
7. plugin state is updated through the shared model host

This is the bridge between the old action-script world and the new Rust-native
runtime command model.

## 12. Replay and Evaluation

### 12.1 Replay

`gaeactor-replay` owns:

- delta frame definitions
- review session state
- future recorder abstractions

Phase 1 replay behavior is no longer only placeholder data types. Runtime now
records published transmission envelopes into replay delta frames and keeps a
live review-session summary for review load and control flow. Review sessions
now also track playback state, frame cursor, playback speed, total frame
count, and frame-seek/advance behavior so the legacy review controls can map
to explicit Rust replay state.
Replay recorder persistence is now also available through gzip-compressed
NDJSON archive output and file roundtrip loading.

Replay is phase 1 critical because the old engine's review flow is a core
capability, not a bonus feature.

### 12.2 Evaluation

`gaeactor-eval` owns:

- evaluation plan input
- evaluation result output

This keeps evaluation from leaking into the runtime state machine or the Java
adapter layer.

## 13. Phase 1 Deliverables

Phase 1 is complete when all of the following are true:

- `gaeactor-app` boots a Rust service
- `gaeactor-compat-java` exposes the required Java-facing routes
- `gaeactor-runtime` owns runtime lifecycle transitions
- agent, review, and evaluation payloads flow through the runtime
- `gaeactor-dynamics` and `gaeactor-model-sdk` provide the initial model host
  boundary
- replay and evaluation types are wired enough to serve Java backend calls
- the workspace compiles cleanly

No environment solver is required for phase 1 completion.

## 14. Recommended Build Order

1. lock kernel-first crate layout
2. stabilize Java endpoint skeleton
3. move more runtime orchestration into `gaeactor-runtime`
4. deepen entity and event models
5. formalize transmit boundaries
6. harden replay and evaluation paths
7. expand dynamics and model host capability
8. only then begin environment and propagation work

## 15. Immediate Next Tasks

The next implementation wave should focus on:

- finishing phase 1-A automation and CI coverage
- deciding whether `gaeactor-scene` stays a light schema crate in phase 1 or
  grows into the first real scenario loader
- expanding phase 1-B spatial/runtime integration beyond the current H3
  overlap detector
- deciding which remaining old DynaModex service and model plugin categories
  still require hand-written Rust ports after the current missile, SGP4,
  carrier, and UUV implementations
- expanding action parsing beyond `dyn_set_mode(...)` to cover more old
  action-script patterns

## 16. Open Decisions

These still need explicit decisions:

- which parts of old runtime behavior are essential for the first Rust
  milestone
- how much of `RuntimeData` and `AgentRuntimeQuery` should be strongly typed in
  phase 1
- whether replay artifacts should start as JSON only or dual-format
- whether `gaeactor-transmit` should first target in-process publishing only
- which DynaModex model categories are mandatory in the first usable release

## 17. Current Repository State

The current repository bootstrap already reflects this architecture:

- workspace uses `gaeactor-*` naming
- `gaeactor-runtime`, `gaeactor-entity`, `gaeactor-event`,
  `gaeactor-transmit`, and `gaeactor-model-sdk` are present
- Java compatibility currently routes through `gaeactor-runtime`
- `AgentData` and `RuntimeData` are no longer handled as fully generic JSON
- runtime state keeps separate catalogs for design agents, runtime agents, and
  timelines
- `gaeactor-model-sdk` now owns plugin kinds, bindings, execution context, and
  registry behavior
- `gaeactor-model-sdk` source is now also split into dedicated type, registry,
  and error modules instead of one SDK source file
- `gaeactor-core` source is now split into command, runtime, review,
  evaluation, and status modules so shared engine types stay organized as the
  API surface grows
- `gaeactor-entity` source is now split into record and catalog modules rather
  than keeping entity storage and catalog behavior in one file
- `gaeactor-event` source is now split into event and batch modules so event
  envelope structure and collection behavior can evolve independently
- `gaeactor-scene` source is now split into definition, policy, and validator
  modules instead of a single scene placeholder file
- `gaeactor-eval` source is now split into plan and report modules
- `gaeactor-dynamics` now hosts built-in phase 1 plugins for dynamics, path
  planners, schedulers, and variable decorators
- `gaeactor-dynamics` now also includes configurable legacy-name builtins for
  additional DynaModex dynamics plugins such as aircraft, vehicles, missiles,
  submarine, SGP4, Simulink, and UUV profiles
- `gaeactor-dynamics` now splits motion execution into common state helpers,
  typed tuning extraction, plugin-local motion files, and shared family
  kernels rather than keeping all dynamics behavior in one source file
- explicit phase 1 dynamics such as `ShipSimple`, `UAVCTBR`, and
  `GeneralMainPathFollower` now keep their motion logic inside their own
  plugin folders so plugin adapters only describe bindings, descriptors, and
  execution envelopes
- source organization for phase 1 dynamics now also uses one directory per
  plugin under `gaeactor-dynamics/src/plugins/dynamics/`, which makes it
  easier to archive, compare, and extend individual plugin ports
- shared family solvers for aircraft, surface, missile, orbital, and similar
  legacy profiles now live under `gaeactor-dynamics/src/plugins/dynamics/shared/`
- runtime derives plugin templates from design agents and binds them to runtime
  agents by agent kind
- runtime derives action templates from design `axns` definitions and routes
  Java-compatible `/PoiCmd` requests into scheduler and dynamics execution
- `gaeactor-runtime` source is now separated into state, lifecycle, command,
  catalog, event, and support modules so the host can keep growing without
  returning to a monolithic implementation
- `ExperimentConfig` now enters the runtime as normalized scene metadata and
  unit policy state, so scene bootstrap is no longer only an HTTP placeholder
- Java compatibility now also exposes a typed runtime snapshot query so scene
  and runtime summary state can be inspected directly from the backend side
- Java compatibility now also exposes typed event-tail and replay-tail queries
  so phase 1 runtime evolution can be inspected without parsing raw
  transmission history by hand
- old control-side compatibility queries such as runtime process state, runtime
  speed, runtime params, review process state, review speed, review params,
  and review range are now also served by the Rust runtime so the Java backend
  no longer depends on those endpoints staying unimplemented
- `gaeactor-compat-java` now separates DTO mapping modules from HTTP route
  modules, with ingest, control, and query paths grouped explicitly
- `gaeactor-compat-java` DTO definitions now also follow ingest, control,
  query, and response boundaries instead of one monolithic DTO module
- old manager and hub compatibility queries now resolve through reusable
  runtime read helpers instead of ad hoc placeholder responses
- old formation mutation and edge/sensing query endpoints now also resolve
  through the Rust compatibility layer, with runtime-backed formation changes
  and adapter-backed graph/media projections instead of empty stubs
- `gaeactor-app` now separates startup configuration, router assembly, and
  tracing bootstrap
- `gaeactor-transmit` now separates channels, envelopes, adapters, and bus
  behavior, and the shared bus can fan out published messages to attached
  adapters
- `gaeactor-replay` now records published runtime transmissions as replay delta
  frames and keeps review-session progress state inside the runtime host
- `gaeactor-runtime` now owns a phase 1 internal tick loop that advances
  runtime agents through the dynamics host, refreshes planner waypoints before
  execution, and emits `agent.movement` events while `/RunningSpeed` and
  process-control transitions manage loop restart and shutdown
- replay review state now includes playback status, frame cursor, playback
  speed, and total-frame synchronization with the runtime recorder so
  `/getReplaySnapshot` can expose a stable read model for review playback
- phase 1-B hand-written dynamics are now in place for missile guidance,
  SGP4 orbital stepping, carrier takeoff/landing, and UUV flocking instead of
  leaving those profiles on generic placeholder dynamics
- `gaeactor-runtime` now also includes an H3-backed spatial index module that
  can emit `sensor.add` and `sensor.remove` events from runtime overlap checks
- `gaeactor-replay` now supports gzip-compressed NDJSON persistence and
  loading for replay frame archives
- phase 2 placeholder crates now also use structured modules rather than
  single-file placeholders, so later environment work can extend those
  contracts without redoing the crate layout
- environment-related crates still exist, but they are explicitly phase 2

That is the intended baseline going forward.
