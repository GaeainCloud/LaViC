# GaeactorEngineV2 Script Compatibility Roadmap

## Purpose

This roadmap covers the script layer needed for V2 to preserve the core
gaeactor/dynamodex behavior exercised by scenario test sets such as
`E:/Gaea/Agent/fkfd.json`.

The target is not to immediately rebuild a full legacy script VM. The first
goal is to make action commands, doctrine-triggered actions, OODA updates, and
script-visible effects observable and testable in V2 at runtime speed.

## Current Gap

V2 currently supports the surrounding runtime flow:

- Scenario, agent, runtime pattern, doctrine, formation, and experiment data
  ingestion.
- Runtime tick loop and movement output at 10 Hz.
- Plugin-backed dynamics execution.
- Action template extraction for selected `axnScript` patterns such as
  `dyn_set_mode(...)`.
- POI/action command compatibility endpoints.
- Basic script content, script version, script debug, and script check
  compatibility endpoints.
- Doctrine `Launch` extraction into `agent.launch` events.

The missing layer is a script compatibility runtime that treats legacy scripts
as part of the simulation semantics, not just raw text:

- Doctrine actions should invoke action scripts, not only emit display events.
- Action scripts should update agent state, target state, dynamics mode, route
  selection, detach/launch behavior, lifecycle state, and OODA labels.
- OODA scripts should react to sensing/action events and generate typed effects.
- Unsupported scripts should be visible in coverage reports instead of being
  silently ignored.

## Design Principle

Build a Script Compatibility Layer first.

Do not start with a general-purpose script interpreter. A full interpreter would
require language compatibility, old Agent API compatibility, mutable side
effects, deterministic scheduling, sandboxing, and 10 Hz performance guarantees
all at once.

Instead, compile known legacy script patterns into typed Rust commands and
effects. Keep unsupported scripts explicit and measurable. Add a VM or sidecar
only after the common patterns are exhausted.

Keep implementation generic. Scenario test sets such as FKFD may drive
acceptance, but source code must not contain scenario-specific, platform-
specific, weapon-specific, or instance-specific concepts. Code should model
schemas, action keywords, capability categories, plugin bindings, event types,
and typed effects. Scenario names, concrete agent labels, concrete munition
names, and per-test identifiers belong in fixtures, test data, and diagnostics,
not in production logic.

## Architecture

### 1. Script Inventory

Load script definitions from scenario and agent payloads into runtime catalogs:

- Action scripts: `actions[]`, `axnKeyword`, `axnScript`, `actionTypeOODA`.
- OODA scripts: `oodas[]`, `oodaScript`, `oodaActivated`,
  `oodaUsageFilter`.
- Doctrine actions: `doctrines[].doctActions[].handlingAgentActions[]`.
- Runtime bindings: runtime agent id, agent key, plugin bindings, waypoints,
  sensing fields, and action catalogs.

Output a script coverage snapshot:

- `script.total`
- `script.action.total`
- `script.ooda.total`
- `script.supported`
- `script.unsupported`
- unsupported items with `scriptId`, `agentId`, `agentKey`, `keyword`,
  `scriptType`, and concise reason.

### 2. Action Runtime

Action Runtime is the main execution path. It handles doctrine-triggered,
POI-triggered, and API-triggered actions.

Responsibilities:

- Resolve target agent by id, keyword, selector, or doctrine owner.
- Resolve action template by `axnKeyword`.
- Merge `inputVar`, `axnVars`, default action variables, waypoints, and target
  variables.
- Compile recognized script patterns into typed commands.
- Apply commands to runtime state and plugin state.
- Emit observable events.

Initial FKFD action coverage:

- `Launch`
  - Resolve `LaunchWpk`.
  - Detach child/munition entity when applicable.
  - Bind missile or mission dynamics.
  - Emit `action.invoked`, `agent.launch`, `agent.detach`,
    `action.applied`.
- `TargetAllocFollow`
  - Resolve selected/target agent ids.
  - Store target-follow assignment.
  - Emit `target.assignment.updated`.
- `changeStatus`
  - Update runtime status flag or script status variable.
  - Emit `agent.status_changed`.
- `ShiftNavigation`
  - Translate route/navigation switch into plugin command when recognized.
  - Emit `agent.navigation_shifted`.
- `LifeSpanInvalidStopStepClearRes`
  - Mark lifecycle end condition.
  - Emit `agent.lifecycle_ended`.
- `Recycle`
  - Mark entity/resource recycle.
  - Emit `agent.recycled`.
- `exeSuppres`
  - Track suppression action intent.
  - Emit `action.suppression_requested`.

### 3. Doctrine Action Dispatcher

Doctrine ingestion should no longer special-case only `Launch`.

Responsibilities:

- Store doctrine definitions.
- On trigger, convert `handlingAgentActions[]` into Action Runtime invocations.
- Preserve doctrine metadata on action events:
  - `doctrineSig`
  - `doctrineKeyword`
  - `doctrineName`
  - `ownerAgentId`
  - `selector`
  - `subject`
  - `inputVar`
- Support immediate triggers first.
- Add periodic/range/sensing triggers after the first FKFD slice is passing.

Initial trigger classes:

- `IMMED`
- `rangeExpression` captured but not fully evaluated
- `repeatStatus = once`
- `repeatStatus = period` recorded as unsupported until scheduler support lands

### 4. OODA/Event Runtime

OODA Runtime consumes events produced by Action Runtime, Sensor Runtime, and the
tick loop. It should not be a standalone island.

Responsibilities:

- Register active OODA scripts by agent and usage filter.
- Project V2 events into legacy-like `Agent.event` fields.
- Match event type and script intent.
- Produce typed OODA effects.

Initial FKFD OODA coverage:

- Sensing add/update/remove events.
- Reflection-style SMD behavior:
  - `smd.exists`
  - `smd.reflection.created`
  - `smd.reflection.oriented`
  - `smd.reflection.recycled`
- Action OODA labels:
  - `Launch`
  - `LifeEnd`
  - later: `Explode`, `Intercept`, `Suppress`, `Interfere`

Events to emit:

- `ooda.triggered`
- `ooda.effect_applied`
- `ooda.unsupported`
- `smd.reflection.created`
- `smd.reflection.oriented`
- `smd.reflection.recycled`

### 5. Legacy Script Fallback

Unsupported scripts should be first-class test output.

Fallback behavior:

- Do not silently ignore unsupported scripts.
- Emit `script.unsupported` once per unsupported script signature.
- Include reason categories:
  - `unknown_function`
  - `unsupported_control_flow`
  - `unsupported_agent_api`
  - `unsupported_variable_binding`
  - `unsafe_or_ambiguous_side_effect`
- Keep raw script lines in debug/query output, not in high-frequency events.

Optional later fallback:

- DynaModex sidecar for golden comparison or temporary compatibility.
- Embedded VM only if semantic compilation cannot cover enough scenarios.

## Phases

### Phase 0: Baseline Inventory

Deliverables:

- Script inventory parser.
- Coverage report endpoint or debug section in `/getRuntimeSnapshot`.
- FKFD script inventory test.

Acceptance:

- FKFD reports all action/OODA scripts.
- Unsupported scripts are listed with reasons.
- Existing 10 Hz movement output remains stable.

### Phase 1: FKFD Action Runtime

Deliverables:

- Typed action invocation model.
- Doctrine actions dispatched through Action Runtime.
- Support `Launch`, `TargetAllocFollow`, and `changeStatus`.
- Event trail for action invocation and application.

Acceptance:

- FKFD `AutoLaunch` produces `action.invoked -> agent.launch -> action.applied`.
- Launching entity state is visible from action events, not only inferred from
  route movement.
- Target assignment actions are present in event log.

### Phase 2: FKFD OODA/Event Runtime

Deliverables:

- OODA catalog and event matcher.
- Legacy `Agent.event` projection model.
- Reflection SMD typed effects for sensing events.
- OODA events in recent events, replay, and UI event table.

Acceptance:

- FKFD active OODA scripts are registered.
- Sensor add/update/remove causes OODA trigger/effect events.
- SMD reflection effects are visible in runtime state and replay.

### Phase 3: Script Coverage Expansion

Deliverables:

- Support additional action types:
  - `ShiftNavigation`
  - `UpdateRuntimeDistance`
  - `LifeSpanInvalidStopStepClearRes`
  - `Recycle`
  - `exeSuppres`
- More `actionTypeOODA` labels.
- Periodic doctrine trigger skeleton.

Acceptance:

- FKFD unsupported script count falls to known acceptable residue.
- All supported actions have deterministic tests.
- Replay can reconstruct the action/OODA event chain.

### Phase 4: Compatibility Decision Gate

Decide whether semantic compilation is sufficient.

Inputs:

- Coverage across FKFD and at least one additional scenario set.
- Unsupported script frequency and pattern clusters.
- Runtime performance at 10 Hz.
- Maintenance cost of semantic rules.

Possible outcomes:

- Continue expanding semantic compiler.
- Add DynaModex sidecar for golden comparison.
- Embed a script VM for limited fallback execution.

## Performance Requirements

- Runtime tick output must remain at or above 10 Hz for FKFD scale.
- Script dispatch must avoid blocking the tick loop on heavy parsing.
- Parse and compile scripts at ingestion time, not every tick.
- OODA/event matching should be event-driven and bounded by recent event batch
  size.
- High-frequency events should carry compact typed payloads.

## Testing Plan

Unit tests:

- Script inventory parsing.
- Action template compilation.
- Doctrine action dispatch.
- Unsupported script classification.
- OODA event projection.
- SMD effect application.

Integration tests:

- Inject FKFD scenario.
- Verify action/OODA coverage counts.
- Verify launch chain.
- Verify target assignment chain.
- Verify OODA reflection chain.
- Verify 10 Hz cadence after script layer is enabled.

Regression tests:

- Existing runtime and app tests.
- Replay frame count and event order.
- Restart preserves cached scenario, doctrine, action, and OODA catalogs.

## UI And Diagnostics

Add lightweight UI diagnostics:

- Script coverage summary.
- Recent action events.
- Recent OODA events.
- Unsupported script count.
- Toggle for SMD/OODA overlay in the top-down situation view.

The UI should show operational state, not explain implementation details.

## Recommended First Implementation Slice

Start with Phase 0 and Phase 1 for FKFD:

1. Add script inventory structs and parser.
2. Expose coverage in runtime snapshot.
3. Route doctrine `handlingAgentActions[]` into Action Runtime.
4. Support `Launch`, `TargetAllocFollow`, and `changeStatus`.
5. Emit typed action events.
6. Add FKFD-focused tests and re-measure 10 Hz runtime cadence.

This gives the test set a meaningful script-layer signal before committing to a
full legacy script VM.
