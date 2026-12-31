# Development environment validation

Audit date: 2026-12-29. This Phase 2.4 audit ran application checks in the existing Python virtual environment and frontend dependencies. No software or system configuration was changed.

## Detected tools

| Tool | Detection |
|---|---|
| Python | 3.12.6 |
| pip | 26.2.1 for Python 3.12 |
| Node.js | 24.18.0 on host; repository CI/runtime target is pinned by `frontend/.nvmrc` |
| npm | 11.16.0 |
| Git | 2.55.0; repository is on `main` tracking `origin/main` |
| VS Code CLI | `code` found and reports 1.151.1; CLI also emitted a nonfatal Crashpad access-denied diagnostic |
| PostgreSQL service | `postgresql-x64-18` is running; localhost TCP port 5432 is reachable. Server SQL version/authentication were not queried. |

## Missing or not detected

- CMake is not on PATH.
- `cl.exe` is not on PATH; `vswhere.exe` was not detected.
- Windows SDK registry key was not detected. No SDK installation is claimed.
- `psql` client is not on PATH, although a PostgreSQL service is running.
- `psql`, `pg_isready`, Docker, and Docker Compose are unavailable. A PostgreSQL Windows service accepts TCP on localhost:5432, but no application DSN is configured and the service was not used for database writes.
- Python dependencies are declared by `pyproject.toml` without a lockfile. The frontend now has a committed npm lockfile and CI uses `npm ci`.
- Kali Linux was not inspected during this Windows host check.

Tool absence is based on executable/registry/service checks, not on guessed install directories. A developer shell can have a different PATH; verify from the actual Visual Studio Developer PowerShell before native work.

## Required tools and installation

For the Windows native project, install Visual Studio Build Tools with the **Desktop development with C++** workload, MSVC x64/x86 tools, and a Windows 10/11 SDK. Install CMake 3.24+ if it is not included. Use the official links and steps in [`development-tools.md`](development-tools.md). MinGW is not the supported substitute. WDK is not needed for this phase because no driver is built.

Python 3.12+ and Node.js meeting the Vite engine requirement are required. PostgreSQL is the selected database; the detected local service is running, but a client and configured application DSN are absent. Do not install or modify services as part of this audit.

## Environment variables

Backend settings use the `SENTINEL_` prefix and load the local root `.env` file or process environment:

- `SENTINEL_ENVIRONMENT`
- `SENTINEL_LOG_LEVEL`
- `SENTINEL_DATABASE_URL` (required for readiness/migrations; never print or commit it)
- `SENTINEL_API_PREFIX`
- `SENTINEL_CORS_ORIGINS` (JSON array, for example `["http://localhost:5173"]`)

Frontend API base URL is `VITE_SENTINEL_API_URL`, defaulting in the client to `http://localhost:8000/api/v1`. Do not put secrets in frontend variables; Vite values are public in the browser bundle.

## Validation commands

From the repository root, after dependency installation has been separately approved:

```powershell
Push-Location backend
python -m pip install -e ".[dev]" # only when dependencies need installing
python -m pytest
python -m ruff check .
python -m alembic heads
Pop-Location

Push-Location frontend
npm ci
npm run typecheck
npm test
npm run build
Pop-Location
```

The 2026-12-29 environment snapshot predates the committed frontend lockfile and should be read as historical tool-detection evidence. In the 2026-12-31 closeout review, workspace `npm ci` was blocked by registry access (`EACCES`) and the offline retry lacked a cached package (`ENOTCACHED`). Frontend typecheck, tests, and build passed in the documented isolated temporary copy after all frontend source/config/lockfile files were hash-compared with the checkout. There is no frontend lint script or configured frontend linter. Hosted GitHub Actions results remain unavailable; workflow definitions and YAML syntax were reviewed locally.

Offline Alembic SQL generation validates migration rendering only. A clean PostgreSQL migration remains unverified until a disposable database and local credentials are available. The Compose configuration is also unverified because Docker and Compose are unavailable. See [Deployment](../DEPLOYMENT.md) for reproducible local commands and those limitations.

For Windows native build, use a Visual Studio Developer PowerShell after installing the toolchain:

```powershell
cmake -S agents/windows/native -B agents/windows/native/out -A x64
cmake --build agents/windows/native/out --config Debug
ctest --test-dir agents/windows/native/out -C Debug --output-on-failure
```

Safe host checks used during the audit included `python --version`, `python -m pip --version`, `node --version`, `npm --version`, `git --version`, `Get-Command` for native tools, the Windows Kits registry key, `Get-Service postgresql*`, and a TCP reachability check for localhost:5432. No migrations or PostgreSQL writes were run.
