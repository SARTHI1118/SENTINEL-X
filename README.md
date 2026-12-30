# SENTINEL-X

**Cross-platform endpoint detection and response platform**

SENTINEL-X is a defensive endpoint security project for Windows and Linux. The approved development direction is Windows-first: the first demonstrable release is a Windows user-mode prototype. Linux is a later platform target. The current application includes a React dashboard with endpoint/event exploration and aggregate analytics over explicitly labeled development-only synthetic fixtures. It does not collect live endpoint telemetry or provide a functioning EDR.

## Approved architecture

- **Windows agent:** native C++ user-mode application/service using supported Windows APIs. ETW and Windows Event Log are planned sources; no custom driver is part of the current phase.
- **Backend:** Python 3.12+, FastAPI, Pydantic, SQLAlchemy, Alembic, PostgreSQL.
- **Frontend:** React, TypeScript, and Vite. Overview, endpoint/event inventory and details, and security analytics are implemented over synthetic fixtures only.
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

Phases 2.1–2.3 provide dashboard, endpoint/event exploration, and descriptive analytics over deterministic sample records. They do not imply enrolled or connected real endpoints, collected telemetry, actual detections, threats, or security verdicts. Development fixture APIs are disabled unless `SENTINEL_ENVIRONMENT=development`. The supported Windows user-mode agent, telemetry collectors, production event ingestion, detections, response actions, operator authentication, and authorization are not implemented. Linux, kernel telemetry, and memory acquisition are future work and must not be represented as available capabilities.

Phase 2.4 integration and deployment-readiness evidence is recorded in the [Phase 2.4 audit](docs/architecture/phase-2.4-audit.md). Local frontend/backend checks passed; clean PostgreSQL migration, Docker runtime, and hosted GitHub Actions results remain unverified.

## Getting started

Read [development setup](docs/DEVELOPMENT.md), [system architecture](docs/architecture/system-architecture.md), and the [project roadmap](docs/roadmap/project-roadmap.md). Windows native development requires Visual Studio Build Tools with MSVC and the Windows SDK, plus CMake. No dependencies are installed automatically by this repository setup.

For local startup, including the loopback-only Docker Compose development stack, see [deployment instructions](docs/DEPLOYMENT.md). The backend and frontend also have component-specific commands in their README files. `SENTINEL_DATABASE_URL` is required for migrations and readiness checks. The current app is **not production-ready for real endpoint telemetry** without authentication, authorization, secure transport, and the missing collection/ingestion controls.

## Security and contribution

Use only authorized lab systems. Never commit credentials, private keys, memory dumps, or forensic evidence. See [SECURITY.md](SECURITY.md), [CONTRIBUTING.md](CONTRIBUTING.md), and the security documentation for boundaries and reporting guidance.
