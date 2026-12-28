# Local development deployment

## Supported deployment boundary

The repository does not yet define a production deployment profile. It has no operator authentication or resource authorization, no live endpoint/event ingest, no production telemetry source, and no response controls. The Compose configuration in `deploy/docker/docker-compose.yml` is a **loopback-only development stack**: it explicitly sets `SENTINEL_ENVIRONMENT=development`, so it serves synthetic fixtures. Do not publish it, expose it to a LAN, or use it with real endpoint data.

The backend defaults to `production`, hides synthetic routes and interactive API docs in that mode, and requires HTTPS for any configured production CORS origins. These defaults reduce accidental exposure but do not replace authentication, authorization, TLS, monitoring, backup, or operational security controls.

## Docker Compose development stack

Docker Engine and the Compose plugin are prerequisites. Set `POSTGRES_PASSWORD` in the shell to a local-only URL-safe value; the value is required and is not stored in the repository. The stack uses PostgreSQL 18.7, checks PostgreSQL and API readiness, and binds published ports to `127.0.0.1` only. A named volume persists local development data.

From the repository root in PowerShell:

```powershell
$env:POSTGRES_PASSWORD = Read-Host "Local development database password (URL-safe)"
docker compose -f deploy/docker/docker-compose.yml up --build
```

Open `http://localhost:5173`. The backend is at `http://localhost:8000`; readiness is `http://localhost:8000/api/v1/health/ready`. The backend container applies Alembic migrations before starting Uvicorn. The synthetic endpoint, event, and analytics routes are available in this development profile only.

Stop the stack while retaining its local database volume:

```powershell
docker compose -f deploy/docker/docker-compose.yml down
```

To remove the **disposable local development database volume and its data**, run:

```powershell
docker compose -f deploy/docker/docker-compose.yml down --volumes
```

Do not run the volume-removal command against a deployment containing data to retain.

## Local process startup

Alternatively, start a PostgreSQL development database separately and set `SENTINEL_DATABASE_URL` to that database. Apply migrations and start the backend:

```powershell
Set-Location backend
$env:SENTINEL_ENVIRONMENT = "development"
$env:SENTINEL_DATABASE_URL = "<URL-encoded local development PostgreSQL DSN>"
$env:SENTINEL_CORS_ORIGINS = '["http://localhost:5173"]'
python -m alembic upgrade head
python -m uvicorn app.main:app --reload --host 127.0.0.1 --port 8000
```

In another terminal:

```powershell
Set-Location frontend
$env:VITE_SENTINEL_API_URL = "http://localhost:8000/api/v1"
npm install
npm run dev
```

`VITE_SENTINEL_API_URL` is public browser configuration and must not contain credentials. Backend `SENTINEL_DATABASE_URL` is a secret and must not be printed or committed. Use a disposable development database for migration tests; do not use production data.

## Verification and unverified items

From `backend`, run `python -m pytest` and `python -m ruff check .`. From `frontend`, run `npm test`, `npm run typecheck`, and `npm run build`. Frontend lint is not configured. GitHub workflows run the existing test/typecheck/build commands, but current hosted run results could not be queried from the development environment.

The checked-in local Compose build was not executed on the audited host because Docker is unavailable. The initial migration was rendered in Alembic offline SQL mode, but has not yet been applied to a clean PostgreSQL database. No production deployment, PostgreSQL migration, backup/restore, or external TLS configuration is claimed as verified.
