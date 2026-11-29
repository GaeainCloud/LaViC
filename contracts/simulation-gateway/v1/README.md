# SimulationGateway v1 contract

This directory is the release boundary shared by `runtime-agent` and platform
CLI providers. The protocol version is `1.0`; compatible implementations may
add optional response fields, but must not remove fields or change semantics
within major version 1.

The normative HTTP surface is described by `openapi.json`. JSON payloads use
the schemas in `schemas.json`. In particular:

- callers keep `commandId` stable across retries;
- runtime persists `traceId` and every field in `commandProvenance` before the
  first network write; the provider must reconstruct the same native command
  body for a retry or `retire-if-absent`;
- `DELIVERY_UNKNOWN` must be reconciled by status lookup with the same ID;
- a missing command does not release a lock until `retire-if-absent` succeeds;
  that operation therefore carries the original portable command and creates
  an engine-side tombstone for its native digest;
- only engine-originated command state may set `authoritative: true`;
- active mode requires every property listed as required by
  `schemas.json#/$defs/capabilities`;
- observations and replay pages are authorized and projected by the engine for
  the bearer credential's faction before they cross the CLI boundary;
- event notification is optional acceleration; `/events?after=` is the
  authoritative replay mechanism and each faction advances its own cursor.

`contextRef` binds run, side, engine instance, observation version and expiry.
It is not a substitute for provenance: the command schema carries the durable
mission/task/controller/entity revisions needed by the engine's final guard.
Neither the CLI nor runtime may synthesize a different native context during
reconciliation.

Unknown optional fields must be ignored. Unknown required capabilities, an
unsupported major version, or an engine epoch change fail closed for active
operation.
