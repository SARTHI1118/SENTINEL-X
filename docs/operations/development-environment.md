# Development environment validation

Audit date: 2026-12-23. Checks were read-only; no software or system configuration was changed.

## Detected tools

| Tool | Detection |
|---|---|
| Python | 3.12.6 |
| pip | 26.2.1 for Python 3.12 |
| Node.js | 24.18.0 |
| npm | 11.16.0 |
| Git | 2.55.0; repository is on `main` tracking `origin/main` |
| VS Code CLI | `code` found and reports 1.151.1; CLI also emitted a nonfatal Crashpad access-denied diagnostic |
| PostgreSQL service | `postgresql-x64-18` is running; localhost TCP port 5432 is reachable. Server SQL version/authentication were not queried. |

## Missing or not detected

- CMake is not on PATH.
- `cl.exe` is not on PATH; `vswhere.exe` was not detected.
- Windows SDK registry key was not detected. No SDK installation is claimed.
- `psql` client is not on PATH, although a PostgreSQL service is running.
- Backend Python packages and frontend npm packages are not installed. No lockfiles currently exist.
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
python -m pip install -e ".[dev]"
python -m pytest
python -m ruff check .
Pop-Location

Push-Location frontend
npm install
npm run typecheck
npm test
npm run build
Pop-Location
```

For Windows native build, use a Visual Studio Developer PowerShell after installing the toolchain:

```powershell
cmake -S agents/windows/native -B agents/windows/native/out -A x64
cmake --build agents/windows/native/out --config Debug
ctest --test-dir agents/windows/native/out -C Debug --output-on-failure
```

Safe host checks used during the audit included `python --version`, `python -m pip --version`, `node --version`, `npm --version`, `git --version`, `Get-Command` for native tools, the Windows Kits registry key, `Get-Service postgresql*`, and a TCP reachability check for localhost:5432. No migrations or PostgreSQL writes were run.
