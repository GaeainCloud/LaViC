# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Test Commands

All commands should be run from `GaeactorEngineV2/` (the workspace root).

```bash
# Build entire workspace
cargo build

# Build a specific crate
cargo build -p gaeactor-runtime

# Run all tests
cargo test

# Run tests for a specific crate
cargo test -p gaeactor-core

# Run a single test by name (supports globbing)
cargo test -p gaeactor-core -- test_entity_catalog

# Lint
cargo clippy --workspace -- -D warnings

# Format check
cargo fmt --check

# Format (auto-fix)
cargo fmt
```

## Architecture Overview

### Kernel-First Design

This is a Rust-native simulation engine rebuilt from C++ (GaeactorEngine + GaeactorEngineDynaModex). The critical architectural decision is **kernel-first**: build the core runtime, entity, event, and Java-compatibility layers first, deferring environment/sensing/propagation to phase 2.

### Crate Dependency Graph

```
gaeactor-app (binary entrypoint)
  └─ gaeactor-compat-java (HTTP adapter, DTO mapping, Java backend contract)
       ├─ gaeactor-core (shared command/status/review/eval types — zero internal deps)
       ├─ gaeactor-entity (entity records and catalog)
       └─ gaeactor-runtime *** CENTRAL HUB ***
            ├─ gaeactor-event (simulation event envelopes + batches)
            ├─ gaeactor-scene (scene definition, policy, validator)
            ├─ gaeactor-transmit (publish/subscribe bus, envelopes, adapters)
            ├─ gaeactor-replay (delta frames, review session)
            │    └─ gaeactor-transmit
            ├─ gaeactor-eval (evaluation plans and reports)
            ├─ gaeactor-model-sdk (Plugin trait, registry, binding, execution context)
            └─ gaeactor-dynamics (dynamics plugin host, 20+ built-in plugins)
                 └─ gaeactor-model-sdk
```

### Phase Split

| Phase | Crates | Status |
|-------|--------|--------|
| 1 | `gaeactor-app`, `gaeactor-compat-java`, `gaeactor-core`, `gaeactor-runtime`, `gaeactor-entity`, `gaeactor-event`, `gaeactor-transmit`, `gaeactor-scene`, `gaeactor-dynamics`, `gaeactor-model-sdk`, `gaeactor-replay`, `gaeactor-eval` | Active development |
| 2 | `gaeactor-field`, `gaeactor-propagation`, `gaeactor-sensing` | Deferred (workspace members, not actively developed) |

### Key Patterns

- **`SharedSimulationRuntime`** (`gaeactor-runtime`): Arc-based shared state container wrapped in a struct. Owns lifecycle, catalogs, counters, and transmission bus. Cloned cheaply for HTTP handler injection.
- **Transmission Bus** (`gaeactor-transmit`): `SharedTransmissionBus` with channel-based message categories (RuntimeState, SimulationEvent, ReviewData, EvaluationData). Adaptable for different output transports.
- **Plugin Ecosystem** (`gaeactor-model-sdk` + `gaeactor-dynamics`): `ModelPlugin` trait with `PluginKind` enum. Agent config binds plugins at design time; runtime instantiates them at runtime. Dynamics plugins live in `gaeactor-dynamics/src/plugins/dynamics/`, one directory per plugin.
- **Java Compatibility Layer** (`gaeactor-compat-java`): DTO mapping is separated from HTTP route handlers. Module split mirrors request intent: `adapters/` (mapping logic), `http/` (route handlers), `dto/` (payload structs), with ingest/control/query sub-modules in each.
- **Scene ingestion flow**: `ExperimentConfig` HTTP payload -> `gaeactor-compat-java` DTO -> `gaeactor-runtime` -> normalized `gaeactor-scene` types (definition + policy).
- **Runtime module layout** (inside `gaeactor-runtime`): `state.rs` (shared state), `lifecycle.rs` (experiment start/stop/progress), `commands.rs` (PoiCmd, review, eval dispatch), `catalogs.rs` (plugin/action template extraction), `events.rs` (publication), `support.rs` (counters, timestamps).
- **Edition 2024**: All crates use Rust edition 2024.

### Key Legacy Endpoints (Java Compat)

Roughly 50+ HTTP endpoints under `gaeactor-compat-java/src/http/` mapped across three modules:
- `ingest.rs`: `/ExperimentStart`, `/AgentData`, `/RuntimeData`, `/ExperimentConfig`, `/InputWeatherCustom`, etc.
- `control.rs`: `/progressCtrl`, `/PoiCmd`, `/simulationReview`, `/SystemEvaluatePlan`, etc.
- `query.rs`: `/getGroupStatus`, `/getsimreview`, `/AgentQueryRunning`, `/getRuntimeSnapshot`, `/getRecentEvents`, `/getReplaySnapshot`, plus legacy formation/route/sensing/action queries.

### Monorepo Context

The broader monorepo (`LaViC-Mono/`) also contains:
- `LaViCServiceRemix/` — Java Spring backend (the consumer of `gaeactor-compat-java`)
- `LaViC3DWEB/` — Frontend 3D web app
- `LaViCDeploy/` — Docker compose, dev scripts
- `GaeactorEngine/`, `GaeactorEngineDynaModex/` — Legacy C++ engines (reference only)
- `gaeactor-build/` — Build/packaging tooling, cross-compilation Dockerfiles
- `docs/` — Release process, workspace hygiene, engine build arch guide
- `AGENTS.md` — Repo-wide agent instructions (branch strategy, commit gate, local dev path)
