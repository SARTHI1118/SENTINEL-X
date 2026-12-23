"""Liveness and readiness endpoints."""

from fastapi import APIRouter, Response, status

from app.health.checks import database_is_ready

router = APIRouter(prefix="/health", tags=["health"])


@router.get("/live")
def live() -> dict[str, str]:
    """Report that the process can serve requests without asserting DB readiness."""

    return {"status": "alive"}


@router.get("/ready")
def ready(response: Response) -> dict[str, str]:
    """Report backend and PostgreSQL readiness without leaking connection details."""

    try:
        database_is_ready()
    except Exception:
        response.status_code = status.HTTP_503_SERVICE_UNAVAILABLE
        return {"status": "not_ready", "database": "unavailable"}
    return {"status": "ready", "database": "available"}
