# Event Engine Design

## Goals

The event engine is the canonical foundation for runtime interactions. Runtime
modules should publish facts as ordered simulation events, and downstream
systems should derive behavior from those events instead of reading unrelated
mutable state directly.

The engine must support:

- Stable event identity under high-frequency emission.
- Deterministic ordering within a process.
- Event filtering for runtime queries, review, OODA, sensing, actions, and UI
  timelines.
- Causality metadata for derived events.
- Serialization-safe event storage.

## Event Model

`SimulationEvent` contains:

- `eventId`: unique event identity.
- `eventType`: semantic type such as `sensor.add`, `action.applied`, or
  `ooda.triggered`.
- `simid`: optional simulation id.
- `payload`: event-specific JSON payload.
- `sequenceId`: monotonically increasing process-local sequence.
- `timestampMs`: wall-clock event timestamp.
- `metadata`: optional source, correlation id, causation id, and tags.

`eventId` is generated from timestamp and sequence, so multiple events emitted
in the same millisecond remain unique.

## Event Batch

`EventBatch` is the append-only event store used by runtime state. It owns the
ordered event list and maintains internal secondary indexes for exact type,
simulation id, and tags.

The indexes are skipped during serialization. If a batch is deserialized,
queries fall back to a full scan until `rebuild_indexes` is called. This keeps
replay and persistence robust even if index internals change.

## Query Model

`EventFilter` supports:

- exact event type
- event type prefix
- event type suffix
- simulation id
- sequence range
- timestamp range
- metadata tags

`EventBatch::page` returns newest-first pages by default, which matches the
runtime event console and live-event workflows. Ordered playback can use
`page_with_order(..., newest_first = false)`.

## Runtime Integration

Runtime publishes through `SharedSimulationRuntime::push_event`.

That method now appends through `EventBatch::append` and publishes the generated
event identity, sequence, timestamp, metadata, and payload to the event stream.
This makes the in-memory event log and transmission stream use the same source
of truth.

## Test Matrix

The current tests cover:

- count/latest behavior
- unique ids inside the same millisecond
- source/correlation/causation/tag metadata
- filtering by type, prefix, suffix, sim id, tag, and sequence range
- newest-first pagination and page bound clamping
- deserialized batch query fallback and explicit index rebuild
- runtime event stream sequence and metadata projection
- existing tracked event pagination behavior

## Extension Points

Future work should build on this layer instead of bypassing it:

- Event subscriptions for OODA and interaction processors.
- Durable replay snapshots.
- Bounded retention policies for long simulations.
- Causal graph queries using `correlationId` and `causationId`.
- Metrics over event type, source, latency, and sequence gaps.
