# SENTINEL-X backend foundation

Python 3.12+, FastAPI, Pydantic Settings, SQLAlchemy 2, Alembic, and PostgreSQL are the approved backend direction. The current API provides health routes and development-only synthetic endpoint, event, and aggregate analytics reads, plus initial endpoint/event persistence models. It defaults to production mode; synthetic fixture routes and OpenAPI docs are enabled only in explicit development mode. Event ingestion, operator authentication/authorization, detections, incidents, and response are not implemented.

## Local setup

For the integrated local development database and dashboard, see the root [deployment guide](../docs/DEPLOYMENT.md). To run the backend directly, configure a disposable local PostgreSQL database and `SENTINEL_DATABASE_URL`, then install and migrate from this directory:

```sh
python -m venv .venv
python -m pip install -e ".[dev]"
alembic upgrade head
uvicorn app.main:app --reload
```

The API liveness endpoint is `/api/v1/health/live`; readiness is `/api/v1/health/ready` and requires a reachable PostgreSQL database. In `SENTINEL_ENVIRONMENT=development` only, endpoint, event, and analytics read routes return deterministic fixtures or aggregates labeled `data_mode: "synthetic"`. They return 404 outside development and do not represent enrolled endpoints or collected telemetry. Lists accept bounded pagination (`page` from 1; `page_size` 1–100). Endpoint search uses `q` across hostname and ID. Event listing supports combined `q` (event ID/type), exact `event_type`, exact `severity` (including the filter-only `not_defined` category), `endpoint_id`, and inclusive RFC 3339 `start`/`end` bounds. `GET /api/v1/analytics` accepts combined event type, severity, endpoint, and date filters and returns counts, percentages, and observed timestamp buckets without event records. See [Endpoint and event exploration](../docs/architecture/endpoint-event-exploration.md) and [Security analytics](../docs/architecture/security-analytics.md) for contracts. Never place real credentials in source control or log database URLs.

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
