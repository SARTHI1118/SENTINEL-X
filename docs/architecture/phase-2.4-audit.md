# Phase 2.4 integration and readiness audit

Audit date: 2026-12-30
Repository baseline: `main` at `2d22c9a` before Phase 2.4 edits
Scope: existing application foundation, Phase 2 dashboard integration, hardening, CI, and local development deployment. This is not a production EDR certification.

## Audit findings

| Area | Finding | Status |
|---|---|---|
| Backend | FastAPI routes expose liveness/readiness and bounded, filtered synthetic endpoint, event, and aggregate analytics reads. Fixture routes return 404 outside explicit development mode. | Implemented; locally tested |
| Frontend | React routes cover overview, endpoint/event inventory and details, analytics, and system health. API failures render error/unavailable states; payloads render as escaped text. | Implemented; locally tested |
| Database | SQLAlchemy endpoint/event models align with one PostgreSQL Alembic head. The migration defines UUID keys, JSONB payloads, a restrictive endpoint foreign key, uniqueness, and event indexes. | Offline SQL rendered; clean PostgreSQL application not verified |
| Configuration | Database URLs are `SecretStr` values; database engine creation is lazy; CORS rejects wildcard origins and production HTTP origins. | Locally tested |
| Synthetic boundary | Fixture API is development-only and explicitly labeled. The Compose profile sets development mode and binds published ports to loopback. | Source and API tests reviewed |
| Tests | Backend pytest and Ruff plus frontend tests, typecheck, and production build are present. API tests cover search, filters, pagination, validation, details, analytics, readiness, and production route hiding. | Local checks passed |
| CI | Backend workflow installs declared extras, runs pytest/Ruff, and renders migration SQL. Frontend workflow checks types/tests/build. | Workflow source reviewed; hosted runs not verified |
| Local deployment | Backend/frontend Dockerfiles and PostgreSQL Compose service already exist. Docker is unavailable on this host, so container execution and health checks were not run. | Configuration reviewed; runtime not verified |
| Authentication/authorization | Operator authentication and resource authorization are not implemented. | Future production requirement |

## Defect fixed

The shared frontend resource hook previously accepted a successful response even after its request had been aborted. When navigation or filters triggered a newer request, a late response from the earlier request could replace the newer page state. The hook now ignores both late success and late failure updates after abort. A deterministic hook test covers the late-success case.

Frontend dependency resolution also lacked a committed npm lockfile, while CI and the frontend image used `npm install`. Added the npm lockfile, verified a clean `npm ci`, and changed CI, Docker, and documented local setup to `npm ci` for repeatable installs.

## Verification evidence

Executed from the repository on 2026-12-30:

| Command | Result |
|---|---|
| `backend/.venv/Scripts/python.exe -m pytest -p no:cacheprovider` | **55 passed**, one Starlette/httpx deprecation warning |
| `backend/.venv/Scripts/python.exe -m ruff check .` | **All checks passed** |
| `$env:SENTINEL_DATABASE_URL='postgresql+psycopg://localhost/sentinel_offline'; .venv/Scripts/python.exe -m alembic upgrade head --sql` (from `backend`) | **Passed**; PostgreSQL DDL rendered offline, no DB connection made |
| `.venv/Scripts/python.exe -m alembic heads` (from `backend`) | **Passed**; `0001_endpoint_events (head)` |
| `npm run typecheck` (from `frontend`) | **Passed** |
| `npm test` (from `frontend`) | **10 passed** in 2 files |
| `npm run build` (from `frontend`) | **Passed**; Vite production bundle generated |
| `npm ci --no-audit --no-fund` (from `frontend`) | **Passed**; clean install added 126 packages |
| `git diff --check` | **Passed** after the edits |

The first system Python attempt at pytest/Ruff/Alembic failed because that interpreter did not have backend dependencies. The repository's existing ignored `backend/.venv` contained the declared tools and was used for successful checks. The first offline Alembic command omitted its required URL and failed configuration validation; rerunning it with the same non-connecting placeholder URL used in CI succeeded.

## Unverified items and limits

- A clean PostgreSQL migration and real PostgreSQL readiness check were not run. No disposable database credentials are configured. No database was created or changed.
- Docker/Compose is not installed, so image builds, Compose validation, and container health checks were not run.
- No `gh` CLI or authorized GitHub Actions results are available here. Workflow files were inspected, but no hosted result is claimed.
- Backend dependencies do not have a fully pinned lockfile; project requirements remain bounded ranges. Backend checks passed from the pre-existing local environment.
- Frontend lint is not configured. No additional lint tool was introduced.
- There is no real endpoint telemetry, ingestion API, detection engine integration, authentication, authorization, or response system in the reviewed dashboard. Synthetic records are not telemetry or detections.

## Local startup

For the reproducible local Docker development stack, install Docker Engine and Compose, then from the repository root run:

```powershell
$env:POSTGRES_PASSWORD = Read-Host "Local development database password (URL-safe)"
docker compose -f deploy/docker/docker-compose.yml up --build
```

Open `http://localhost:5173`. Stop with `docker compose -f deploy/docker/docker-compose.yml down`; use `--volumes` only when intentionally deleting the disposable development database. This stack enables synthetic development routes and must remain local.

For process-based startup, create a disposable PostgreSQL database, install backend dependencies with `python -m pip install -e ".[dev]"` from `backend`, set `SENTINEL_ENVIRONMENT=development`, `SENTINEL_DATABASE_URL`, and the exact Vite origin in `SENTINEL_CORS_ORIGINS`, then run `python -m alembic upgrade head` and `python -m uvicorn app.main:app --reload --host 127.0.0.1 --port 8000`. In another terminal run `npm ci` and `npm run dev` from `frontend` with `VITE_SENTINEL_API_URL=http://localhost:8000/api/v1`. See [deployment instructions](../DEPLOYMENT.md) for full PowerShell commands and shutdown details.

## Phase assessment

**PARTIAL.** Application and frontend checks passed locally and the defect/lockfile gaps above were fixed. Phase 2.4 cannot be marked complete while clean PostgreSQL execution, container runtime checks, and hosted GitHub workflow results remain unverified. It is also not a production EDR deployment.

## Follow-up verification — 2026-12-30

### PostgreSQL

| Requirement | Status | Evidence |
|---|---|---|
| Service availability | **PASS** | Windows service `postgresql-x64-18` is running; `pg_isready -h 127.0.0.1 -p 5432` reports accepting connections. |
| Application behavior on database auth failure | **PASS** | A real readiness request to the local server, using a DSN without a password, returned HTTP 503 `{"status":"not_ready","database":"unavailable"}`. The log contains only a generic readiness warning. |
| Clean database creation and migration | **NOT VERIFIED** | `psql -w -h 127.0.0.1 -p 5432 -U postgres -d postgres ...` failed with `fe_sendauth: no password supplied`. No credentials/pgpass were present; no database was created or modified. |
| Schema/revision | **PARTIAL** | Offline SQL contains `endpoints`, `security_events`, indexes, FK, and Alembic version insert. `alembic heads` and `alembic history` show a single `0001_endpoint_events` head. A live schema catalog comparison awaits an authenticated disposable DB. |

To complete the live check on an authorized local PostgreSQL account, use an explicitly disposable database and never point this DSN at production:

```powershell
# From a PostgreSQL administrative shell, create a disposable database:
psql -h 127.0.0.1 -U <authorized_admin> -d postgres -c "CREATE DATABASE sentinel_x_phase24_verify"

# From backend, set a URL-encoded disposable DSN and apply/check the migration:
$env:SENTINEL_DATABASE_URL = "postgresql+psycopg://<user>:<password>@127.0.0.1:5432/sentinel_x_phase24_verify"
python -m alembic upgrade head
python -m alembic current
psql -h 127.0.0.1 -U <user> -d sentinel_x_phase24_verify -c '\dt'
psql -h 127.0.0.1 -U <user> -d sentinel_x_phase24_verify -c '\d endpoints'
psql -h 127.0.0.1 -U <user> -d sentinel_x_phase24_verify -c '\d security_events'
```

Unset or point `SENTINEL_DATABASE_URL` at an intentionally unavailable local port and request `/api/v1/health/ready`; expected result is HTTP 503 with the sanitized body above. Drop only the disposable database after verification.

### Docker and Compose

| Requirement | Status | Evidence |
|---|---|---|
| Static configuration and secret review | **PASS** | No fixed database password is present. Compose requires `POSTGRES_PASSWORD`, passes it only through environment interpolation, and binds published ports to `127.0.0.1`. `.dockerignore` excludes local env files, virtual environments, dependency trees, caches, and build output. |
| Health checks and service order | **PASS** | PostgreSQL uses `pg_isready`; backend waits for PostgreSQL `service_healthy`; frontend waits for backend `service_healthy`. Backend readiness includes the database. |
| Migration/startup command | **PASS (source review)** | Backend runs `alembic upgrade head` before Uvicorn. Uvicorn now uses shell `exec` so it becomes PID 1 and receives container stop signals directly. |
| Image build, migration, shutdown/restart | **NOT VERIFIED** | Docker Engine/CLI is absent. No container was started. |

On a host with Docker Engine and the Compose plugin, these commands exercise a fresh disposable stack, migration, health, shutdown, and restart:

```powershell
$env:POSTGRES_PASSWORD = Read-Host "Local URL-safe disposable password"
docker compose -p sentinel-x-phase24-verify -f deploy/docker/docker-compose.yml up --build -d
docker compose -p sentinel-x-phase24-verify -f deploy/docker/docker-compose.yml ps
docker compose -p sentinel-x-phase24-verify -f deploy/docker/docker-compose.yml exec backend python -m alembic current
docker compose -p sentinel-x-phase24-verify -f deploy/docker/docker-compose.yml exec postgres psql -U sentinel_dev -d sentinel_x_dev -c '\dt'
Invoke-RestMethod http://127.0.0.1:8000/api/v1/health/ready
docker compose -p sentinel-x-phase24-verify -f deploy/docker/docker-compose.yml down
docker compose -p sentinel-x-phase24-verify -f deploy/docker/docker-compose.yml up -d
docker compose -p sentinel-x-phase24-verify -f deploy/docker/docker-compose.yml ps
docker compose -p sentinel-x-phase24-verify -f deploy/docker/docker-compose.yml down --volumes
```

The unique Compose project name isolates this disposable stack from the normal development project's database volume. The final `down --volumes` destroys only the verification project's data. The Compose profile enables synthetic fixture APIs and must stay on loopback.

### GitHub Actions

| Requirement | Status | Evidence |
|---|---|---|
| YAML syntax | **PASS** | Parsed all four `.github/workflows/*.yml` files with PyYAML 6.0.5 from `backend/.venv`; zero parse errors. |
| Triggers and jobs | **PASS** | Frontend/backend/native workflows run on pull requests and pushes to `main`; dependency review runs on pull requests and manual dispatch. Jobs are distinct: frontend, backend, Windows native, and dependency review. |
| Required checks fail normally | **PASS (source review)** | No `continue-on-error` or `always()` masking was found. Backend includes install, pytest, Ruff, and offline migration render. Frontend includes `npm ci`, typecheck, tests, and build. |
| Latest hosted results | **NOT VERIFIED** | `gh` is unavailable and no authenticated GitHub connection exists in this environment. Workflow definitions are not evidence of hosted success. |

### Starlette/httpx deprecation

The warning came from `starlette.testclient` falling back to `httpx 0.29.0`; Starlette 1.11.2 explicitly recommends `httpx2`. Replaced the backend dev extra `httpx>=0.27,<1` with `httpx2>=2,<3` and installed version 2.18.4. The backend test suite then ran **55 passed** with no deprecation warning; Ruff passed. This keeps the production dependency set unchanged.

### Final frontend verification

Two Node processes had workspace `node_modules` files open, causing a workspace `npm ci` retry to stop during cleanup. They were left running. To avoid disrupting them, copied the frontend source and lockfile to `%TEMP%\sentinel-x-phase24-frontend-isolated-20261230` and ran:

```text
npm ci --no-audit --no-fund  -> added 126 packages
npm run typecheck            -> passed
npm test                     -> 10 passed in 2 files
npm run build                -> passed
```

The frontend source and lockfile are the same as the repository; the temp copy isolates only generated dependencies/build output.

The interrupted workspace install left its ignored `frontend/node_modules` tree incomplete (`npm run typecheck` could not find `tsc`). No tracked frontend source or lockfile was changed by that attempt. After the existing Node processes using the workspace have exited, restore the local dependency tree with `npm ci` from `frontend`; the isolated copy already confirms the lockfile and checks pass.

## Updated phase assessment

**PARTIAL.** Backend and frontend checks pass without the deprecation warning; all workflow YAML files parse; PostgreSQL availability and sanitized failure behavior are verified; Docker configuration has been source-reviewed and its signal forwarding corrected. Phase 2.4 remains incomplete because no authenticated disposable PostgreSQL migration, Docker runtime/health/restart, or hosted Actions result could be verified.

## Final verification update — 2026-12-31

This update records checks rerun against the current checkout at `2f00462`. It does not change the phase assessment or turn unavailable hosted/runtime evidence into a pass.

| Check | Result | Evidence and limits |
|---|---|---|
| Backend tests | **PASS** | `backend/.venv/Scripts/python.exe -m pytest -p no:cacheprovider` — 55 passed, no deprecation warning. |
| Backend Ruff | **PASS** | `backend/.venv/Scripts/python.exe -m ruff check backend` from the repository root — all checks passed. |
| Frontend typecheck, tests, and build | **PASS** | Reran `npm run typecheck`, `npm test`, and `npm run build` in `%TEMP%\sentinel-x-phase24-frontend-isolated-20261230`. SHA-256 comparisons showed every frontend source/config/lockfile file matched the repository; the only temp-only file was generated `tsconfig.tsbuildinfo`. Typecheck passed, 10 tests passed, and Vite build passed. |
| Workspace frontend dependency install | **NOT VERIFIED** | `npm ci --no-audit --no-fund` failed with registry access `EACCES`; `npm ci --offline` failed with `ENOTCACHED`. The existing workspace `node_modules` is not a complete install. |
| Frontend lint | **NOT APPLICABLE** | `frontend/package.json` has no lint script and no frontend linter is configured. TypeScript checking and tests did run. |
| Workflow YAML | **PASS** | PyYAML parsed all four `.github/workflows/*.yml` files in this review. |
| Hosted workflow results | **NOT VERIFIED** | No `gh` CLI or authenticated GitHub connection is available; public GitHub lookups were inaccessible. |
| PostgreSQL clean migration | **NOT VERIFIED** | No authenticated disposable database credentials/client are available. Offline SQL and mocked/readiness-failure checks are not a live migration. |
| Docker/Compose runtime | **NOT VERIFIED** | Docker and Compose are unavailable. Static source review does not establish image build, migration, health, or restart behavior. |
| Repository whitespace check | **PASS for this working update** | Removed trailing spaces from the two audit metadata lines. `git diff --check` passed after the documentation updates. |

No formal Phase 2.4 acceptance-criteria checklist was found in the repository. This audit treats successful local backend/frontend checks, passing hosted backend/frontend/native workflows, a clean disposable PostgreSQL migration, and a working disposable Compose lifecycle as the closeout evidence required by the documented scope. Hosted CI, live database migration, and Compose runtime evidence are still missing, so the overall assessment remains **PARTIAL**.
