# Component ownership

| Component | Owns | Does not own in this phase |
|---|---|---|
| Windows native agent | Current foundation: local configuration, persisted opaque identity, structured operational logs, process lifecycle, in-process health state, and lightweight event-envelope serialization | Telemetry collection, enrollment, authenticated transport, backend policy, database, kernel driver, response actions |
| Shared event contract | Versioned JSON event envelope and event-specific constraints under `schemas/events/` | Runtime-specific duplicate schema definitions |
| Backend | API, authn/authz, registration, ingestion validation, normalization, storage, detections, alerts, incidents, response authorization, audit, backend health | OS-native collection |
| Detection content | Reviewed/versioned rule files and coverage metadata | Collection code or backend implementation |
| Frontend | Operator workflows backed by backend APIs and explicit capability status | Synthetic claims presented as real telemetry |
| Memory analysis | Authorized acquisition integration, hashes, custody, offline analysis and reports | Routine event ingestion or unrestricted acquisition |
| Future Linux agent | Linux-specific collection, translation, buffering, health | Windows API behavior |

Avoid duplicate responsibilities: `backend/app/health/` is the single backend health implementation; `backend/app/endpoints/` owns endpoint inventory; agent normalizers map OS data into the common contract; backend normalization maps validated contract data into internal representations.
