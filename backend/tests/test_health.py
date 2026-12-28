"""Backend process-level health checks."""

from fastapi.testclient import TestClient
from pydantic import SecretStr

from app.config import Settings
from app.database import connection as database_connection
from app.health import routes as health_routes
from app.main import create_app


def test_application_factory_registers_health_routes() -> None:
    application = create_app()

    assert application.title == "SENTINEL-X API"
    assert set(application.openapi()["paths"]) >= {
        "/api/v1/health/live",
        "/api/v1/health/ready",
    }
    with TestClient(application) as client:
        response = client.get("/api/v1/health/live")

    assert response.status_code == 200


def test_liveness_does_not_require_database(monkeypatch) -> None:
    def database_check_must_not_run() -> None:
        raise AssertionError("liveness must not check database readiness")

    monkeypatch.setattr(health_routes, "database_is_ready", database_check_must_not_run)
    client = TestClient(create_app())
    response = client.get("/api/v1/health/live")

    assert response.status_code == 200
    assert response.json() == {"status": "alive"}


def test_readiness_succeeds_when_database_is_available(monkeypatch) -> None:
    monkeypatch.setattr(health_routes, "database_is_ready", lambda: True)
    client = TestClient(create_app())

    response = client.get("/api/v1/health/ready")

    assert response.status_code == 200
    assert response.json() == {"status": "ready", "database": "available"}


def test_readiness_fails_without_leaking_database_error(monkeypatch) -> None:
    def unavailable_database() -> None:
        raise RuntimeError("private connection details")

    monkeypatch.setattr(health_routes, "database_is_ready", unavailable_database)
    client = TestClient(create_app())

    response = client.get("/api/v1/health/ready")

    assert response.status_code == 503
    assert response.json() == {"status": "not_ready", "database": "unavailable"}
    assert "private connection details" not in response.text


def test_readiness_executes_query_against_available_database(monkeypatch) -> None:
    monkeypatch.setattr(
        database_connection,
        "get_settings",
        lambda: Settings(database_url=SecretStr("sqlite://")),
    )
    database_connection.get_engine.cache_clear()
    engine = database_connection.get_engine()
    try:
        response = TestClient(create_app()).get("/api/v1/health/ready")
        assert response.status_code == 200
        assert response.json() == {"status": "ready", "database": "available"}
    finally:
        engine.dispose()
        database_connection.get_engine.cache_clear()


def test_readiness_without_database_url_returns_sanitized_unavailable(monkeypatch) -> None:
    monkeypatch.setattr(
        database_connection, "get_settings", lambda: Settings(database_url=None)
    )
    database_connection.get_engine.cache_clear()
    response = TestClient(create_app()).get("/api/v1/health/ready")
    database_connection.get_engine.cache_clear()
    assert response.status_code == 503
    assert response.json() == {"status": "not_ready", "database": "unavailable"}
