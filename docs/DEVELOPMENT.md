# Development environment

## Windows primary development host

The audited host has Python 3.12.6, Node.js 24.18.0, npm 11.16.0, Git, and VS Code. The approved native agent requires Visual Studio Build Tools with the MSVC C++ workload, a supported Windows SDK, and CMake 3.24+. Those native tools were not detected. MinGW GCC 6.3 is not the supported substitute. Docker is not required for Phase 1 and was not detected.

Install missing tools through their official installers as a separate, explicitly approved environment setup. This repository does not install dependencies automatically.

## Components that can run cross-platform

- Backend Python package and its unit tests, after its declared dependencies are installed.
- JSON Schema syntax/contract validation.
- Frontend typecheck, tests, and production build, after npm dependencies are installed.
- Documentation and source review.

## Platform-specific boundaries

- Windows API, ETW, Windows Event Log, Windows service, and native agent tests require Windows. Driver testing is later work and requires an isolated Windows lab plus the appropriate WDK/signing process.
- Kali can later test Linux user-space behavior and selected eBPF programs only if the VM kernel, BTF, headers, compiler/libbpf tooling, and privileges are suitable. Kali was not inspected during the host audit.
- Cross-platform backend/schema/frontend tests do not prove endpoint telemetry coverage.

## Current setup commands

Backend commands are in `backend/README.md`; frontend commands are in `frontend/README.md`. The C++ configure/build procedure is in `agents/windows/native/README.md`. PostgreSQL is external and configured with `SENTINEL_DATABASE_URL`. The repository has no dependency lockfiles yet.

## Dashboard local run

Use two PowerShell terminals. In the first, start the backend from the repository root:

```powershell
Set-Location backend
$env:SENTINEL_ENVIRONMENT = "development"
$env:SENTINEL_CORS_ORIGINS = '["http://localhost:5173"]'
uvicorn app.main:app --reload --host 127.0.0.1 --port 8000
```

In the second, start the frontend:

```powershell
Set-Location frontend
$env:VITE_SENTINEL_API_URL = "http://localhost:8000/api/v1"
npm install
npm run dev
```

Open `http://localhost:5173`. The dashboard reads fixed, labeled synthetic fixtures from `GET /api/v1/endpoints` and `GET /api/v1/events`. Those routes exist only when the backend environment is `development`; they return 404 in other environments. The overview counts and recent activity use these same fixture responses. Liveness (`/api/v1/health/live`) and readiness (`/api/v1/health/ready`) are actual independent backend requests; a failed request is shown as unavailable. Readiness needs a valid local PostgreSQL `SENTINEL_DATABASE_URL`. Do not put secrets in frontend `VITE_*` variables. For checks and test commands, see the frontend and backend READMEs.
