# CLI Development Guide

## 1. Purpose

This document organizes the CLI-related design documents into a development-ready package.

It is intended for the next implementation stage, especially when the actual module work will happen in another environment such as a VM.

The goal is simple:

- keep the CLI as a standalone module
- keep the current `gaeactor` runtime unchanged as much as possible
- make later backend replacement possible without redesigning the CLI contract

---

## 1.1 Selected Technology Stack

The selected phase-one stack for `gaeactor-cli` is:

- `Node.js 20`
- `TypeScript 5`
- `Fastify`
- `ws`
- `zod`
- `pino`
- `vitest`

Why this stack is selected:

- it aligns with `runtime-agent`, which already uses the same stack
- it reduces friction when sharing schemas and a future `ControlPlaneClient`
- phase one is dominated by JSON, HTTP, WS, validation, and adapter work
- rapid contract iteration matters more than binary distribution in the current stage

Go remains a valid later option if operational priorities change.

---

## 2. Naming Decision

The standalone module name should use an explicit `cli` suffix.

Recommended name:

- `gaeactor-cli`

Why this name:

- it is direct
- it is easy to discover
- it clearly signals that the module is an external control layer
- it avoids pretending that this logic is part of the engine core

Recommended usage:

- executable/service name: `gaeactor-cli`
- repository or module name: `gaeactor-cli`
- documentation prefix: `CLI_*`
- module root from this directory: `./`
- backend repository from this directory: `../GaeactorEngineDynaModex`

Avoid names that blur the boundary:

- `gaeactor-control-plane` as the primary module name
- `gaeactor-hub-cli`
- embedding it as a submodule inside `gaeactor-engine`

The CLI may integrate with `gaeactor-hub`, but it should not be conceptualized as part of `gaeactor-hub`.

Recommended workspace layout:

```text
./
  README.md
  package.json
  tsconfig.json
  vitest.config.ts
  CLI_DEVELOPMENT_GUIDE.md
  CLI_CONTROL_PLANE.md
  CLI_INTERFACE_SPEC.md
  CLI_LEGACY_BRIDGE.md
  src/
  tests/
../GaeactorEngineDynaModex
```

---

## 3. Document Map

The current CLI-related docs should be read in this order.

## 3.1 Primary design documents

1. `CLI_DEVELOPMENT_GUIDE.md`
2. `CLI_CONTROL_PLANE.md`
3. `CLI_INTERFACE_SPEC.md`
4. `CLI_LEGACY_BRIDGE.md`

## 3.2 Supporting architecture documents

5. `../GaeactorEngineDynaModex/ARCHITECTURE.md`
6. `../GaeactorEngineDynaModex/RUST_ENGINE_KERNEL.md`

Suggested interpretation:

- `CLI_DEVELOPMENT_GUIDE.md` tells the team how to organize implementation work
- `CLI_CONTROL_PLANE.md` defines the long-term control-plane contract
- `CLI_INTERFACE_SPEC.md` defines the first implementation-facing command and adapter interfaces
- `CLI_LEGACY_BRIDGE.md` defines how to land a first version on top of the current C++ runtime
- `ARCHITECTURE.md` explains how CLI fits in the whole system
- `RUST_ENGINE_KERNEL.md` explains what the future engine side will look like

---

## 4. Scope Split

The most important development split is this:

- `gaeactor-cli` is a standalone control-plane module
- current `gaeactor-hub` and `EnvironmentService` are backend targets
- future Rust services are replacement backend targets

So the CLI work should not start by editing old runtime internals.

Instead, it should start by stabilizing:

- command names
- envelopes
- routing
- permissions
- observation
- backend adapters

---

## 5. Recommended Standalone Module Shape

The recommended initial module shape is:

```text
./
  docs/
  src/
  tests/
```

The practical TypeScript project shape should be:

```text
gaeactor-cli/
  README.md
  package.json
  tsconfig.json
  vitest.config.ts
  .gitignore

  CLI_DEVELOPMENT_GUIDE.md
  CLI_CONTROL_PLANE.md
  CLI_INTERFACE_SPEC.md
  CLI_LEGACY_BRIDGE.md

  src/
    index.ts
    app.ts

    command/
      registry.ts
      shortcuts.ts
      envelope.ts
      result.ts
      errors.ts

    schemas/
      command.ts
      result.ts
      event.ts
      capability.ts

    gateway/
      http/
        routes.ts
        handlers.ts
      ws/
        server.ts
        events.ts

    routing/
      router.ts
      dispatcher.ts

    session/
      session-store.ts
      session-service.ts

    policy/
      policy-engine.ts
      scopes.ts

    adapters/
      hub-http/
        client.ts
        mapper.ts
      env-ipc/
        client.ts
        mapper.ts
      event-bus/
        client.ts
        mapper.ts

    observe/
      event-stream.ts
      snapshot-query.ts

    audit/
      logger.ts
      command-audit.ts

    capabilities/
      registry.ts
      descriptors.ts

    types/
      ids.ts
      common.ts

  tests/
    contract/
    routing/
    adapters/
    session/
```

### 5.1 Why this shape is recommended

- `command/` owns command semantics and should not depend on backend details
- `schemas/` centralizes `zod` contracts and keeps transport validation consistent
- `gateway/` isolates HTTP and WS entrypoints from routing logic
- `routing/` decides where canonical commands go
- `adapters/` are the only place that should know legacy backend quirks
- `session/`, `policy/`, `observe/`, and `audit/` are control-plane responsibilities, not engine responsibilities

### 5.2 Directory responsibility notes

`src/index.ts`
- process entrypoint
- boot logging, config loading, and app startup

`src/app.ts`
- assemble Fastify app, WS server, registries, and adapters

`src/command/`
- define canonical command names
- compile shortcut forms into canonical envelopes
- normalize command errors before dispatch

`src/schemas/`
- define `zod` schemas for command, result, event, and capability objects
- export inferred TypeScript types from schemas

`src/gateway/http/`
- expose REST-like entrypoints for command submission, query, health, and capability inspection

`src/gateway/ws/`
- expose event stream and subscription transport
- keep stateful connection handling isolated from core router logic

`src/routing/`
- resolve command namespace to the correct adapter or internal service
- normalize backend results into command-result envelopes

`src/session/`
- manage CLI session lifecycle
- bind CLI sessions to backend runtime sessions when needed

`src/policy/`
- implement scope checks, actor checks, and dangerous-command gating

`src/adapters/`
- wrap `gaeactor-hub`, environment IPC, and event bus backends
- translate backend-specific payloads into canonical results and errors

`src/observe/`
- serve read-side event and snapshot queries
- keep observation logic separate from command submission

`src/audit/`
- record command trace, policy decisions, backend result metadata, and failures

`src/capabilities/`
- expose command support matrix and backend capability discovery

`src/types/`
- hold small shared type aliases that are not primary schemas

`tests/`
- `contract/`: envelope and schema tests
- `routing/`: router and dispatcher tests
- `adapters/`: backend mapping tests
- `session/`: lifecycle and binding tests

---

## 6. Implementation Order

Recommended implementation order:

1. `package.json`, `tsconfig.json`, `vitest.config.ts`, and app bootstrap
2. `zod` schemas for command, result, event, and capability envelopes
3. canonical command registry and shortcut compiler
4. router and dispatcher skeleton
5. `EnvIpcAdapter`
6. `HubHttpAdapter`
7. simple `Fastify` HTTP gateway and `ws` event gateway
8. file-based audit logging with `pino`
9. `vitest` contract and adapter tests

### 6.1 Recommended package choices

- `fastify`
- `ws`
- `zod`
- `pino`
- `pino-pretty` for local development only if desired
- `vitest`
- `typescript`
- `tsx` or `ts-node` for local execution

---

## 7. First Implementation Focus

Phase one should not try to solve every future CLI concern.

It should prove these things first:

- canonical command names can stay stable
- command envelopes can be validated before backend dispatch
- legacy backends can be normalized through adapters
- CLI sessions and actor scopes can be tracked independently from engine internals
- events and audit logs can be emitted in one consistent format

If those are stable, later engine replacement becomes a backend migration instead of a control-plane redesign.
