# SENTINEL-X

**Cross-platform endpoint detection and response platform**

SENTINEL-X is a defensive endpoint security project for Windows and Linux. The approved development direction is Windows-first: the first demonstrable release is a Windows user-mode prototype. Linux is a later platform target. This repository currently contains architecture and development foundations; it does not yet collect endpoint telemetry or provide a functioning EDR.

## Approved architecture

- **Windows agent:** native C++ user-mode application/service using supported Windows APIs. ETW and Windows Event Log are planned sources; no custom driver is part of the current phase.
- **Backend:** Python 3.12+, FastAPI, Pydantic, SQLAlchemy, Alembic, PostgreSQL.
- **Frontend:** React, TypeScript, and Vite. The current page is foundation status only, not an SOC dashboard.
- **Contracts:** versioned JSON Schema under `schemas/events/`, authoritative for all producers and consumers.
- **Detection:** backend-owned Python rules and correlation, added after event contracts and collection are established.
- **Memory forensics:** later authorized integration with Volatility 3, evidence hashing, and custody records.
- **Linux:** later Python agent using Linux Audit and eBPF, with C eBPF programs and explicit kernel/BTF compatibility checks.

## Repository map

```text
agents/          Shared agent support and OS-specific agents
analysis/memory/ Authorized memory-analysis integration (planned)
backend/         API, configuration, persistence, and tests
config/          Safe example configuration
detection-content/ Versioned detection content (planned)
deploy/          Deployment and platform packaging foundations
docs/            Architecture, ADRs, security, operations, and roadmap
frontend/        React + TypeScript application foundation
kernel/          Future OS-specific kernel telemetry work; no Windows driver in Phase 1
schemas/         Authoritative event and API contracts
tests/           Cross-component validation and lab tests
```

## Development status

Phase 1 establishes architecture and developer foundations. The supported Windows user-mode agent, telemetry collectors, event ingestion, detections, response actions, and production security controls are not implemented. Linux, kernel telemetry, and memory acquisition are future work and must not be represented as available capabilities.

## Getting started

Read [development setup](docs/DEVELOPMENT.md), [system architecture](docs/architecture/system-architecture.md), and the [project roadmap](docs/roadmap/project-roadmap.md). Windows native development requires Visual Studio Build Tools with MSVC and the Windows SDK, plus CMake. No dependencies are installed automatically by this repository setup.

The backend and frontend each have component-specific commands in their README files. PostgreSQL must be installed and configured separately. `SENTINEL_DATABASE_URL` is required for migrations and readiness checks.

## Security and contribution

Use only authorized lab systems. Never commit credentials, private keys, memory dumps, or forensic evidence. See [SECURITY.md](SECURITY.md), [CONTRIBUTING.md](CONTRIBUTING.md), and the security documentation for boundaries and reporting guidance.
