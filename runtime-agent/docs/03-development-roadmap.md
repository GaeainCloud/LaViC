# Runtime-Agent Development Roadmap

## 1. Purpose

This document describes the recommended implementation order for `runtime-agent`.

It is intended to make phase-one work startable without re-deciding the runtime boundary on every task.

The roadmap assumes:

- `runtime-agent` is a standalone Agent runtime module
- `gaeactor-cli` is the control plane used by `runtime-agent`
- `runtime-agent` does not directly mutate `gaeactor` internals
- `runtime-agent` focuses on proposal, coordination, review, and dispatch orchestration

---

## 2. Selected Technology Stack

The selected implementation stack is:

- `Node.js 20`
- `TypeScript 5`
- `Fastify`
- `ws`
- `zod`
- `pino`
- `vitest`

Why this stack is selected:

- it aligns with `gaeactor-cli`
- it is a strong fit for structured runtime schemas and control-plane integration
- it keeps workflow iteration fast in the current stage
- it supports clean HTTP and WS bindings for runtime sessions and event subscriptions

---

## 3. Recommended Module Skeleton

The recommended practical project shape is:

```text
runtime-agent/
  README.md
  package.json
  tsconfig.json
  vitest.config.ts
  .gitignore

  docs/
    01-architecture.md
    02-agent-config-model.md
    03-development-roadmap.md
    04-testing-plan.md
    05-api-spec.md

  src/
    index.ts
    app.ts

    runtime/
      runtime-manager.ts
      session-manager.ts
      tick-scheduler.ts

    agents/
      loader.ts
      registry.ts
      executor.ts

    workflows/
      loader.ts
      runner.ts

    blackboard/
      store.ts
      memory.ts

    planner/
      proposal.ts
      review.ts
      dispatch.ts

    control-plane/
      client.ts
      commands.ts
      events.ts

    api/
      http/
        routes.ts
        handlers.ts
      ws/
        server.ts
        events.ts

    audit/
      logger.ts
      runtime-audit.ts

    schemas/
      runtime.ts
      agent-spec.ts
      workflow.ts
      dispatch.ts

    types/
      common.ts
      ids.ts

  tests/
    runtime/
    planner/
    control-plane/
    workflows/
    api/

  .agents/
  .workflows/
  examples/
```

### 3.1 Why this shape is recommended

- `runtime/` owns session and tick lifecycle
- `agents/` owns agent loading and execution concerns
- `workflows/` keeps multi-agent orchestration definitions separate from agent instances
- `blackboard/` is the shared runtime coordination surface
- `planner/` contains proposal, review, and dispatch logic without mixing transport code
- `control-plane/` is the only place that should know how to talk to `gaeactor-cli`
- `api/` exposes runtime APIs without leaking internal module boundaries
- `schemas/` keeps runtime config and dispatch contracts explicit

### 3.2 Directory responsibility notes

`src/index.ts`
- process entrypoint
- load config and start the service

`src/app.ts`
- assemble HTTP, WS, runtime managers, and control-plane client

`src/runtime/`
- manage runtime sessions
- own tick cadence and lifecycle operations

`src/agents/`
- load agent definitions
- register agent instances
- execute agent steps against runtime context

`src/workflows/`
- load standard workspace context and synthesized default workflow
- turn workflow definitions into executable runtime plans

`src/blackboard/`
- store shared state used by proposal, review, and dispatch stages

`src/planner/`
- produce proposals
- apply review chains
- compile approved actions into control-plane dispatch requests

`src/control-plane/`
- wrap `gaeactor-cli` client calls
- normalize command submission and event subscription behavior

`src/api/http/`
- expose runtime session endpoints, snapshot read endpoints, and dispatch control endpoints

`src/api/ws/`
- expose runtime event subscriptions and push channels

`src/audit/`
- record runtime decisions, review outcomes, and dispatch traces

`src/schemas/`
- define runtime session, agent spec, workflow, and dispatch payload schemas

`tests/`
- `runtime/`: session and scheduler tests
- `planner/`: proposal and review tests
- `control-plane/`: client integration boundary tests
- `workflows/`: workflow parsing and orchestration tests
- `api/`: HTTP and WS surface tests

---

## 4. Recommended Phase Order

### Phase 0: Contracts First

Build first:

- `AgentSpec`
- `ScenarioRuntimeSpec`
- `Proposal`
- `ReviewDecision`
- runtime snapshot schema
- dispatch request schema

Deliverables:

- `zod` schemas
- TypeScript inferred types
- example payloads in `examples/`

### Phase 1: Control-Plane Binding

Build first:

- `ControlPlaneClient`
- session binding to `gaeactor-cli`
- HTTP and WS bindings needed for command submission and event listening

Deliverables:

- connection bootstrap
- retry and reconnect policy
- command-result normalization

### Phase 2: Runtime Kernel MVP

Build first:

- runtime manager
- session manager
- blackboard store
- tick scheduler
- dispatcher skeleton

Deliverables:

- one runtime session can boot
- one agent can execute on a simple tick loop
- runtime state can be inspected through API

### Phase 3: Proposal / Coordination / Review

Build first:

- tactic agent runner
- coordinator flow
- reviewer flow
- proposal pipeline

Deliverables:

- proposal can be produced from runtime context
- review chain can accept or reject a proposal
- approved actions can be compiled for control-plane dispatch

### Phase 4: Config-Driven Runtime

Build first:

- `.agents/<agentId>/agent.md` loading
- `soul/user/tools/memory` shared context loading
- synthesized `default` workflow loading
- skill and policy-pack references

Deliverables:

- runtime can boot from markdown-first config
- workflow changes can be applied without code rewrites

### Phase 5: Scenario Scale-Up

Build first:

- multi-session support
- improved planner behavior
- optional LLM assist hooks

Deliverables:

- multiple concurrent runtime sessions
- stable review and dispatch throughput at target cadence

---

## 5. Recommended Immediate Build Order

If a team starts implementation now, the recommended order is:

1. create project skeleton and bootstrap files
2. define runtime schemas and example payloads
3. implement `ControlPlaneClient` against `gaeactor-cli`
4. implement runtime manager and session manager
5. implement blackboard and tick scheduler
6. add proposal, review, and dispatch pipeline
7. add markdown config loading for agents and workflows
8. expand tests and improve scenario-scale behavior

---

## 6. Milestones

### M1: Schema Ready

- runtime schemas are versioned
- example payloads are checked into `examples/`

### M2: Control Plane Ready

- snapshot, events, dispatch, and audit integration works through `gaeactor-cli`

### M3: MVP Ready

- one runtime session
- one simple agent loop
- stable tick execution

### M4: Config-Driven Ready

- runtime can boot from markdown agent and workflow definitions

### M5: Scenario-Scalable Ready

- multi-session operation is stable
- planner and review pipeline remain observable and testable
