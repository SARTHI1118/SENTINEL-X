# SENTINEL-X backend foundation

Python 3.12+, FastAPI, Pydantic Settings, SQLAlchemy 2, Alembic, and PostgreSQL are the approved backend direction. The current code provides application configuration, API routing, liveness/readiness checks, and initial endpoint/event persistence models. Event ingestion, authentication, detections, incidents, and response are not implemented.

## Local setup

Install PostgreSQL separately, copy the repository `.env.example` to `.env`, and set a local database URL. Then, from this directory, install the development extra and migrate:

```sh
python -m venv .venv
python -m pip install -e ".[dev]"
alembic upgrade head
uvicorn app.main:app --reload
```

The API liveness endpoint is `/api/v1/health/live`; readiness is `/api/v1/health/ready` and requires a reachable PostgreSQL database. In `SENTINEL_ENVIRONMENT=development` only, `/api/v1/endpoints` and `/api/v1/events` return deterministic development fixtures with `data_mode: "synthetic"`. These read-only routes return 404 outside development and do not represent enrolled endpoints or collected telemetry. Never place real credentials in source control or log database URLs.

## Tests

```sh
pytest
ruff check .
```

## Run with the dashboard

For local browser development, allow the Vite origin in the backend's development CORS setting. PowerShell example (from `backend`):

```powershell
$env:SENTINEL_ENVIRONMENT = "development"
$env:SENTINEL_CORS_ORIGINS = '["http://localhost:5173"]'
uvicorn app.main:app --reload --host 127.0.0.1 --port 8000
```

Readiness reports unavailable until PostgreSQL is configured with `SENTINEL_DATABASE_URL` and reachable. Liveness and the synthetic development lists do not require a database. The CORS origin is development configuration, not an authentication or production security setting.
