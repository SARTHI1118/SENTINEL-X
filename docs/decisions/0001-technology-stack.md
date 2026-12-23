# ADR 0001: Approved technology stack

- Status: Accepted
- Date: 2026-12-23

## Context

SENTINEL-X needs a Windows-first user-mode prototype and a path to Linux, while keeping native collection separate from backend and UI responsibilities.

## Decision

Use native C++/CMake and supported Windows APIs for the Windows agent; Python 3.12+, FastAPI, Pydantic, SQLAlchemy, Alembic, and PostgreSQL for the backend; React, TypeScript, and Vite for the frontend; JSON Schema for event contracts; Python integration with Volatility 3 for later authorized memory analysis; Python/Linux Audit/C eBPF for future Linux work.

## Alternatives considered

Python on the Windows endpoint, a cross-platform agent runtime, SQLite as the first backend database, and a single-language monolith were considered. They conflict with native Windows ownership, PostgreSQL approval, or clear OS boundaries.

## Trade-offs

Native Windows code requires MSVC and Windows SDK tooling unavailable in the audited machine. Multiple languages increase contract and CI work. PostgreSQL adds a separately managed service.

## Consequences

The Windows endpoint will not require a Python runtime. Component manifests and CI must reflect separate toolchains. Linux work follows the initial Windows prototype and must keep feature claims platform-specific.
