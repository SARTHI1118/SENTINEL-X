# Data flow

1. A platform collector observes a supported source event and retains source provenance.
2. The agent maps it to the common versioned envelope and the relevant event schema.
3. The agent buffers within configured size and time limits. Buffering and transmission are planned, not yet implemented.
4. A future authenticated TLS channel delivers the event to the backend.
5. Backend ingestion authenticates the producer, bounds and validates input against `schemas/events/`, and normalizes it once.
6. The backend persists accepted data, executes detections, and records alert/audit state.
7. The frontend retrieves backend-owned state and displays actual results or an explicit unavailable/planned state.

Rejected events should produce safe, structured diagnostics without logging credentials or full sensitive payloads. Retry and duplicate semantics must be specified before ingestion implementation.
