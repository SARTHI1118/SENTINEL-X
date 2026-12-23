# Event lifecycle

The authoritative contract is in `schemas/events/`. Every event has schema version, UUID event ID, event type, UTC-capable timestamp, endpoint identity/platform, and source metadata. Event-specific schemas constrain their fields and refer to the common envelope.

Proposed lifecycle states are **observed**, **normalized**, **queued**, **submitted**, **accepted/rejected**, **persisted**, and (where a rule matches) **alerted**. These are design terms, not current runtime states. Event loss, duplicate delivery, out-of-order timestamps, clock skew, and schema compatibility need explicit tests before the lifecycle is implemented.

Never infer a detection from an event merely existing. Alert records must retain rule/version provenance and references to input event IDs.
