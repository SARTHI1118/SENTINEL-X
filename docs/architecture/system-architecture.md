# System architecture

## Product direction

SENTINEL-X targets Windows and Linux, with Windows 10/11 as the primary platform. The initial demonstrable release is a Windows user-mode EDR prototype. No feature is considered available until implemented and validated on named OS versions.

## Components and flow

```text
Windows APIs / ETW / Windows Event Log
                 │
                 ▼
Native C++ user-mode agent ── common JSON event contract ── TLS ──► FastAPI backend
                                                                    │
                                                        validate / normalize
                                                                    │
                                                     PostgreSQL + detections
                                                                    │
                                                        React + TypeScript UI
```

The Linux agent is a future component. Its planned inputs include Linux Audit and selected eBPF programs, with C-based eBPF code and compatibility checks. Memory analysis is a separate authorized workflow, not part of routine telemetry. Kernel telemetry is distinct from user-mode telemetry; this phase adds no Windows kernel driver and makes no kernel visibility claim.

## Architecture rules

- `schemas/events/` is the authoritative event contract.
- OS agents collect native data and map it once into that contract.
- Backend ingestion validates the contract and creates its internal representation.
- Detection runs on backend-normalized data; rules live under `detection-content/` and engine code under `backend/app/detections/`.
- Endpoint health belongs to agents; backend health belongs to `backend/app/health/`; endpoint inventory belongs to `backend/app/endpoints/`.
- Persistence state collection belongs to an agent; suspicious-change decisions belong to backend detections; rules belong to detection content.
- All response actions require explicit authorization and audit. No response action is implemented in Phase 1.
