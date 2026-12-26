# SENTINEL-X event contract, version 1.0.0

## Authority and validation

The only authoritative endpoint event definitions are the JSON Schemas in `schemas/events/`. The common envelope is `common-event.schema.json`; process, file, network, authentication, and detection schemas reference it and require their named payload object. No component-owned schema copies are permitted. The backend’s `EventSchemaRegistry` loads these files from the repository checkout, checks their Draft 2020-12 schema structure, resolves the local common reference, and applies a format checker before any later ingestion code can accept an event. A distributable backend package must include these canonical schema files as package data or configure their installed location; it must not maintain a separately edited copy.

Pydantic continues to own application configuration. Hand-maintained Pydantic event classes would duplicate the JSON Schema definitions, so event typing should be generated from the contract or remain schema-validated until a generation tool is selected. Backend validation is authoritative; C++ performs lightweight envelope checks and serialization but does not implement full JSON Schema validation.

## Common envelope

| Field | Requirement | Meaning |
|---|---|---|
| `schema_version` | Required string, exactly `1.0.0` for this contract | Exact contract version supported by this schema set |
| `event_id` | Required UUID string | Stable event identity for deduplication and provenance |
| `event_type` | Required enum: `process`, `file`, `network`, `authentication`, `detection` | Selects the event-specific schema/payload |
| `timestamp` | Required RFC 3339 `date-time` string | Source event time; consumers must account for clock quality |
| `endpoint` | Required object with `endpoint_id`, `hostname`, `platform`; platform is `windows` or `linux` | Reported endpoint identity and platform |
| `source` | Required object with nonempty `name`; optional `version` and `platform_source` | Collector/provider provenance |
| Event payload | Required by the matching event-specific schema | A top-level `process`, `file`, `network`, `authentication`, or `detection` object |

`endpoint.endpoint_id` is an opaque registered identifier, not necessarily a UUID. `event_id` and detection `source_event_ids` use UUID syntax. Optional `observed_at` may represent collector observation time.

## Event-specific fields

- **Process:** `action` (`start`/`stop`) and nonnegative `pid`; parent PID, image, command line, and user ID are optional.
- **File:** `action`, path; process ID, size, and SHA-256 are optional.
- **Network:** action and protocol are required; process and local/remote address/port are optional.
- **Authentication:** action and account are required; logon type, source address, and failure reason are optional.
- **Detection:** rule identity/version, title, severity, and one or more source event IDs are required; confidence is optional and bounded from zero to one.

These are contract shapes, not claims of implemented collection. Source/platform coverage must be documented and tested separately. Fixtures use synthetic lab identifiers only.

## Unknown properties and composition

Unknown top-level fields are currently allowed by the common envelope for forward-compatible metadata. Nested endpoint and source objects and each event-specific payload reject unknown properties. A new payload property therefore requires an explicit schema update. The schema and compatibility tests must be changed together.

## Version compatibility

The current validators accept exactly schema version `1.0.0`; unsupported versions fail closed. A later schema revision must add explicit supported-version handling and positive/negative compatibility fixtures. Major changes that remove or reinterpret fields require a documented breaking-version policy. Never assume that a syntactically valid future version is understood.

## C++ serialization boundary

The Windows C++ contract library centralizes envelope names, event-type-to-payload-key mapping, schema version, string escaping, UUID syntax, and timestamp shape checks. Event-specific adapters provide a UTF-8 serialized JSON object. The small C++ layer checks that the payload is object-shaped but does not parse it or validate every event-specific field; Python performs full JSON Schema validation. The C++ conformance tests exercise the envelope and mapping without introducing a third-party JSON library. This division is a deliberate foundation boundary, not permission to transmit unvalidated events.
