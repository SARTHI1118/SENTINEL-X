"""Development dashboard fixture route tests."""

from fastapi.testclient import TestClient

from app.config import Settings
from app.dashboard import routes as dashboard_routes
from app.main import create_app


def test_development_routes_return_labeled_deterministic_samples(monkeypatch) -> None:
    monkeypatch.setattr(
        dashboard_routes, "get_settings", lambda: Settings(environment="development")
    )
    client = TestClient(create_app())

    endpoints = client.get("/api/v1/endpoints")
    events = client.get("/api/v1/events")

    assert endpoints.status_code == 200
    assert events.status_code == 200
    assert endpoints.json()["data_mode"] == "synthetic"
    assert events.json()["data_mode"] == "synthetic"
    assert len(endpoints.json()["items"]) == 3
    assert len(events.json()["items"]) == 3
    assert events.json()["items"][0]["endpoint_id"] == endpoints.json()["items"][0]["id"]


def test_synthetic_routes_are_hidden_outside_development(monkeypatch) -> None:
    monkeypatch.setattr(
        dashboard_routes, "get_settings", lambda: Settings(environment="production")
    )
    client = TestClient(create_app())

    response = client.get("/api/v1/endpoints")

    assert response.status_code == 404
    assert response.json() == {"detail": "Development dashboard data is unavailable"}
