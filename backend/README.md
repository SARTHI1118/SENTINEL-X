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

The API liveness endpoint is `/api/v1/health/live`; readiness is `/api/v1/health/ready` and requires a reachable PostgreSQL database. Never place real credentials in source control or log database URLs.

## Tests

```sh
pytest
ruff check .
```
