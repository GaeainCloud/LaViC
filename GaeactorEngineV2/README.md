# GaeactorEngineV2

`GaeactorEngineV2` is the next-generation simulation engine for LaViC.

This project is being built as a new parallel Rust codebase rather than an
in-place rewrite of `GaeactorEngine` or `GaeactorEngineDynaModex`.

Current architectural stance:

- kernel first
- Java backend compatibility first
- preserve the old engine's core runtime capabilities before adding new
  high-fidelity environment features
- treat environment and propagation as phase 2 capabilities built on top of a
  stable runtime

Phase 1 focus:

- simulation runtime lifecycle
- entity and state management
- event and replay flow
- transmission and integration boundaries
- dynamics and model hosting
- Java-compatible HTTP contract

Phase 2 focus:

- environment field engine
- propagation layers such as fire and smoke
- sensing models tightly coupled to environment penalties

Documents:

- [DEVELOPMENT.md](./DEVELOPMENT.md): detailed architecture and development guide

Workspace layout:

```text
GaeactorEngineV2/
  README.md
  DEVELOPMENT.md
  Cargo.toml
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
    gaeactor-field/          # deferred phase 2
    gaeactor-propagation/    # deferred phase 2
    gaeactor-sensing/        # deferred phase 2
```

Bootstrap status:

- design docs written
- Cargo workspace created
- kernel-first crate layout created
- Java compatibility HTTP skeleton created
- `AgentData` and `RuntimeData` now map through typed DTO adapters
- runtime now separates design-time entity catalog from runtime agent and
  timeline catalogs
- plugin SDK now includes category-aware registry, binding model, and execution
  context abstractions
- runtime now derives plugin templates from `missionableDynamics`,
  `rSchedulers`, `vardefs.varDecorator`, and waypoint planner fields
- runtime now derives action templates from design-time `axns` payloads and
  accepts Java-compatible `/PoiCmd` action dispatch
- `gaeactor-runtime` no longer keeps lifecycle, command dispatch, catalog
  extraction, and event publication in one file; those responsibilities now
  live in dedicated modules under `crates/gaeactor-runtime/src/`
- `gaeactor-core` now splits shared command, runtime, review, evaluation, and
  status models into dedicated modules instead of one crate-level file
- `gaeactor-entity` now separates entity record definitions from catalog
  behavior, and `gaeactor-event` now separates event envelopes from event-batch
  storage helpers
- `gaeactor-scene` now separates scene definition, unit policy, and validation
  concerns, and `gaeactor-eval` now separates evaluation plan and report
  contracts
- dynamics host now recognizes a wider set of legacy `dynPluginName` values
  from DynaModex, including aircraft, vehicle, missile, submarine, Simulink,
  SGP4, and UUV profiles through configurable Rust builtins
- `gaeactor-compat-java` now splits DTO mapping and HTTP route handlers by
  ingest, control, and query responsibilities instead of keeping the whole
  compatibility surface in two large module files
- `gaeactor-compat-java` DTO definitions now also follow the same split, with
  ingest, control, query, and response payloads stored in dedicated modules
- `gaeactor-model-sdk` now separates plugin type definitions, registry
  behavior, and error types into dedicated modules so the SDK can evolve with
  the host crates
- `gaeactor-transmit` now separates channels, envelopes, adapter contracts, and
  shared bus behavior, and the shared bus can fan out published messages to
  attached adapters
- `gaeactor-replay` now records transmission envelopes as delta frames and
  tracks review-session state, and `gaeactor-runtime` now feeds runtime,
  event, review, and evaluation transmissions into that recorder
- `ExperimentConfig` payloads now flow through `gaeactor-runtime` into
  normalized scene metadata and unit-policy state instead of being logged and
  discarded
- Java compatibility now also exposes a typed `/getRuntimeSnapshot` read model
  so scene and runtime counters can be queried without scraping transmission
  envelopes
- Java compatibility now also exposes `/getRecentEvents` and
  `/getReplaySnapshot` so runtime event tails and replay tails can be queried
  through stable read models during phase 1 validation
- legacy-compatible control queries such as `/getPrgCtrl`,
  `/getProcessCtrl`, `/getSimParamCtrl`, `/getReviewPrgCtrl`,
  `/getReviewProcessCtrl`, `/getSimReviewParamCtrl`, and
  `/getSimulationReviewRange` are now backed by Rust runtime state instead of
  remaining missing endpoints
- legacy-compatible manager and hub routes such as `/AgentQueryRunning`,
  `/SensingAgentQueryRunning`, `/AttachAgentQueryRunning`,
  `/TargetAgentQueryRunning`, `/setHandleAgents`, `/EventsPageQuery`, and
  `/FlightQuery` now also resolve through Rust runtime entity/event state and
  no longer depend on stubbed compatibility gaps
- legacy-compatible display-side routes such as `/recordCtrl`,
  `/getRecordCtrl`, `/getSimulationRange`, and `/FlightReviewQuery` now also
  project Rust runtime state through the old DTO shapes
- legacy-compatible formation, route, sensing, and transmission routes such as
  `/AgentFormationsQuery`, `/FormationsAgentsQuery`, `/getEdgeInfos`,
  `/AgentInfoTrans`, `/AgentInfoTransTarget`, `/requestAgentSensingmediaInfo`,
  `/checkRoutePath`, `/checkActionScript`, and `/checkOODAScript` are now also
  wired through Rust runtime/query adapters so the phase 1 Java/frontend
  surface is structurally complete
- legacy-compatible hub/controller routes such as `/AgentAction`,
  `/AgentOperate`, `/RunningSpeed`, `/AgentLoadedInstances`,
  `/LoadedExperimentConfigs`, `/PatternAgentsLoadedInstances`,
  `/AgentLoadedInfos`, `/getRunningSpeed`, `/getEventsNum`,
  `/getAttachAgents`, `/getFormations`, `/getAgentsDt`, `/setAgentsDt`,
  `/getScriptVersion`, and `/setScriptVersion` are now also served by the Rust
  runtime so the old Java/backend/frontend and `gaeactor-cli` entrypoints can
  continue to attach without extra protocol translation
- phase 1-A compatibility gaps around `/ExperimentData`,
  `/updateScriptContent`, `/setScriptDebugMode`, and `/getScriptContent` are
  now also served by Rust runtime state so experiment payload ingestion and
  script storage/debug toggles no longer depend on C++ hub fallbacks
- `gaeactor-runtime` now owns an internal tick loop for active experiments,
  executes dynamics default cycles for runtime agents, updates waypoint-backed
  planner state before execution, and emits `agent.movement` events as runtime
  entities evolve under `/RunningSpeed` and process-control changes
- `gaeactor-replay` review sessions now track playback state, frame cursor,
  speed, and total frame count, and `/getReplaySnapshot` now exposes that
  playback summary through the Java compatibility surface
- phase 1-B hand-written dynamics now include proportional-navigation missile
  guidance, SGP4 orbital propagation, carrier takeoff/landing handling, and
  Boids-style UUV flocking instead of leaving those profiles as generic
  dynamics wrappers
- `gaeactor-runtime` now also includes an H3-backed spatial index module and
  emits `sensor.add` / `sensor.remove` events from tick-loop spatial overlap
  detection
- `gaeactor-replay` now supports `.ndjson.gz` persistence and file roundtrip
  loading for replay frame archives instead of keeping replay strictly
  in-memory
- the same compatibility surface now also restores `/FormationsAgentsSet`,
  `/SensingMediaQuery`, `/EdgeInfosQuery`, `/AgentToAgentPathQuery`, and
  `/getAgentActionMetrics`, so remaining phase 1 formation/network operator
  workflows no longer need to fall back to the old C++ hub
- `gaeactor-app` now separates HTTP bind configuration, router assembly, and
  tracing bootstrap instead of keeping the binary entrypoint as one file
- phase 2 placeholder crates now also use explicit module boundaries:
  `gaeactor-field` for grid and layer registration, `gaeactor-propagation` for
  propagation config and plugin contracts, and `gaeactor-sensing` for
  observation and sensor-plugin contracts
- dynamics implementation is now split into host, common state utilities,
  plugin-local motion kernels, and shared family kernels instead of one
  monolithic source file
- named phase 1 models such as `ShipSimple`, `UAVCTBR`, and
  `GeneralMainPathFollower` now keep their dedicated motion logic inside their
  own plugin folders, so plugin wrappers stay thin while dynamics logic stays
  archive-friendly and testable
- dynamics plugin source layout now uses one folder per plugin under
  `crates/gaeactor-dynamics/src/plugins/dynamics/` for easier archival and
  incremental evolution
- shared family kernels for the remaining legacy dynamics now live under
  `crates/gaeactor-dynamics/src/plugins/dynamics/shared/`
- workspace compiles and tests with `cargo test`
