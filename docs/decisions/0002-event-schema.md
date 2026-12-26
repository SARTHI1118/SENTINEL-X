# ADR 0002: Shared event schema

- Status: Accepted
- Date: 2026-12-23

## Context

Independent agent, backend, and UI definitions would drift and make event validation unreliable.

## Decision

Keep the authoritative JSON Schema contracts under `schemas/events/`. The initial common envelope requires schema version, UUID event ID, event type, timestamp, endpoint identity/platform, and source metadata. Event-specific schemas reference the common schema. C++ and Python validate against these definitions; generated models may be added only from the authoritative schemas. The backend uses `jsonschema[format]` at runtime for authoritative event validation, so format dependencies for date-time checks are installed with the library rather than left optional.

## Alternatives considered

Duplicated definitions in each component and introducing protobuf were considered. Duplicates create drift; protobuf is not approved for the initial contract.

## Trade-offs

JSON is inspectable and language-neutral but larger than a binary wire format. JSON Schema dialect and compatibility rules must be pinned and tested.

## Consequences

Schema validation belongs at component boundaries. Event fields must be tied to collectible sources, preserve provenance, and carry explicit versioning. Schemas describe the contract, not implemented telemetry coverage.
