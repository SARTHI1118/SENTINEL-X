"""Read-only development dashboard route tests using synthetic fixtures."""

from fastapi.testclient import TestClient

from app.config import Settings
from app.dashboard import routes as dashboard_routes
from app.dashboard.data import ENDPOINTS, EVENTS, EventSample, aggregate_events, redact_sensitive
from app.ingest.validator import EventSchemaRegistry
from app.main import create_app


def client_for_development(monkeypatch) -> TestClient:
    monkeypatch.setattr(
        dashboard_routes, "get_settings", lambda: Settings(environment="development")
    )
    return TestClient(create_app())


def test_endpoint_listing_search_and_pagination(monkeypatch) -> None:
    client = client_for_development(monkeypatch)
    response = client.get(
        "/api/v1/endpoints", params={"q": "LAB-WINDOWS", "page": 1, "page_size": 1}
    )
    assert response.status_code == 200
    body = response.json()
    assert body["data_mode"] == "synthetic"
    assert body["total"] == 2
    assert body["total_pages"] == 2
    assert body["items"][0]["hostname"] == "lab-windows-01"
    assert body["items"][0]["status"] == "registered"
    assert body["items"][0]["agent_version"] is None
    out_of_range = client.get("/api/v1/endpoints", params={"page": 99})
    assert out_of_range.status_code == 200
    assert out_of_range.json()["items"] == []
    assert out_of_range.json()["page"] == 99


def test_endpoint_detail_and_associated_events(monkeypatch) -> None:
    client = client_for_development(monkeypatch)
    endpoint_id = "7d6c0f4f-2de3-4da1-8d57-756a88fd1e01"
    endpoint = client.get(f"/api/v1/endpoints/{endpoint_id}")
    events = client.get(f"/api/v1/endpoints/{endpoint_id}/events")
    assert endpoint.status_code == 200
    assert endpoint.json()["id"] == endpoint_id
    assert events.status_code == 200
    assert events.json()["total"] == 2
    assert all(item["endpoint_id"] == endpoint_id for item in events.json()["items"])


def test_event_filters_combine_and_paginate(monkeypatch) -> None:
    client = client_for_development(monkeypatch)
    response = client.get(
        "/api/v1/events",
        params={"q": "detection", "event_type": "detection", "severity": "medium", "page_size": 1},
    )
    assert response.status_code == 200
    body = response.json()
    assert body["total"] == 1
    assert body["items"][0]["event_type"] == "detection"
    assert body["items"][0]["severity"] == "medium"
    assert body["items"][0]["payload"]["detection"]["title"] == "Unusual process sequence"


def test_event_date_filter_and_detail(monkeypatch) -> None:
    client = client_for_development(monkeypatch)
    response = client.get("/api/v1/events", params={"start": "2026-12-27T09:30:00Z"})
    assert response.status_code == 200
    assert response.json()["total"] == 2
    mixed_timezone = client.get(
        "/api/v1/events", params={"start": "2026-12-27T09:30:00", "end": "2026-12-27T10:00:00Z"}
    )
    assert mixed_timezone.status_code == 200
    assert mixed_timezone.json()["total"] == 2
    event_id = "cde73bf1-47ee-47fb-9e23-7c3ecb1a1001"
    detail = client.get(f"/api/v1/events/{event_id}")
    assert detail.status_code == 200
    assert detail.json()["payload"]["process"]["pid"] == 1840


def test_invalid_parameters_and_missing_resources(monkeypatch) -> None:
    client = client_for_development(monkeypatch)
    assert client.get("/api/v1/endpoints", params={"page": 0}).status_code == 422
    assert client.get("/api/v1/events", params={"page_size": 101}).status_code == 422
    assert client.get("/api/v1/events", params={"severity": "unknown"}).status_code == 422
    assert (
        client.get(
            "/api/v1/events", params={"start": "2026-12-28", "end": "2026-12-27"}
        ).status_code
        == 422
    )
    assert client.get("/api/v1/endpoints/not-a-uuid").status_code == 422
    assert client.get("/api/v1/endpoints/00000000-0000-0000-0000-000000000000").status_code == 404
    assert client.get("/api/v1/events/00000000-0000-0000-0000-000000000000").status_code == 404


def test_event_payload_redacts_credential_like_fields_recursively() -> None:
    payload = {"process": {"pid": 7, "api_key": "demo-secret", "nested": [{"password": "sample"}]}}
    assert redact_sensitive(payload) == {
        "process": {"pid": 7, "api_key": "[REDACTED]", "nested": [{"password": "[REDACTED]"}]}
    }


def test_synthetic_event_payloads_follow_the_authoritative_event_schemas() -> None:
    schema_registry = EventSchemaRegistry()
    for event in EVENTS:
        schema_registry.validate(event.payload)


def test_analytics_distributions_reconcile_with_filtered_source_events(monkeypatch) -> None:
    client = client_for_development(monkeypatch)
    response = client.get("/api/v1/analytics")
    assert response.status_code == 200
    body = response.json()
    assert body["data_mode"] == "synthetic"
    assert body["registered_sample_endpoints"] == len(ENDPOINTS) == 3
    assert body["total_events"] == len(EVENTS) == 4
    assert sum(row["count"] for row in body["severity_distribution"]) == body["total_events"]
    assert sum(row["count"] for row in body["event_type_distribution"]) == body["total_events"]
    assert sum(row["count"] for row in body["endpoint_distribution"]) == body["total_events"]
    for distribution in (
        body["severity_distribution"],
        body["event_type_distribution"],
        body["endpoint_distribution"],
    ):
        assert sum(row["percentage"] for row in distribution) == 100
    assert (
        sum(point["count"] for point in body["timeline"]) + body["untimed_events"]
        == body["total_events"]
    )
    severity = {row["key"]: row["count"] for row in body["severity_distribution"]}
    assert severity["medium"] == 1
    assert severity["not_defined"] == 3
    assert [point["timestamp"] for point in body["timeline"]] == sorted(
        point["timestamp"] for point in body["timeline"]
    )
    assert sum(point["count"] for point in body["timeline"]) == body["total_events"]


def test_analytics_global_filters_apply_to_all_aggregates(monkeypatch) -> None:
    client = client_for_development(monkeypatch)
    endpoint_id = str(ENDPOINTS[0].id)
    response = client.get(
        "/api/v1/analytics",
        params={
            "event_type": "process", "endpoint_id": endpoint_id,
            "start": "2026-12-27T09:00:00Z", "end": "2026-12-27T10:00:00Z",
        },
    )
    assert response.status_code == 200
    body = response.json()
    assert body["total_events"] == 1
    assert sum(row["count"] for row in body["event_type_distribution"]) == 1
    assert sum(row["count"] for row in body["endpoint_distribution"]) == 1
    assert sum(row["count"] for row in body["severity_distribution"]) == 1
    assert body["timeline"][-1]["count"] == 1

    not_defined = client.get("/api/v1/analytics", params={"severity": "not_defined"})
    assert not_defined.status_code == 200
    assert not_defined.json()["total_events"] == 3


def test_analytics_rejects_invalid_filters_and_handles_empty_data(monkeypatch) -> None:
    client = client_for_development(monkeypatch)
    assert client.get("/api/v1/analytics", params={"severity": "urgent"}).status_code == 422
    assert client.get("/api/v1/analytics", params={"endpoint_id": "not-a-uuid"}).status_code == 422
    assert client.get(
        "/api/v1/analytics", params={"start": "2026-12-28", "end": "2026-12-27"}
    ).status_code == 422

    monkeypatch.setattr(dashboard_routes, "EVENTS", [])
    empty = client.get("/api/v1/analytics")
    assert empty.status_code == 200
    body = empty.json()
    assert body["registered_sample_endpoints"] == 3
    assert body["total_events"] == 0
    assert body["timeline"] == []
    assert all(
        row["count"] == 0 and row["percentage"] == 0
        for row in body["severity_distribution"]
    )


def test_analytics_omits_invalid_timestamps_only_from_timeline() -> None:
    event = EventSample.model_construct(
        id=EVENTS[0].id,
        timestamp="malformed timestamp",
        event_type="process",
        severity=None,
        endpoint_id=ENDPOINTS[0].id,
        endpoint_hostname=ENDPOINTS[0].hostname,
        summary="Synthetic invalid-timestamp test",
        details="Test only",
        payload={},
    )
    result = aggregate_events([event], ENDPOINTS)
    assert result.total_events == 1
    assert result.untimed_events == 1
    assert result.timeline == []


def test_synthetic_routes_are_hidden_outside_development(monkeypatch) -> None:
    monkeypatch.setattr(
        dashboard_routes, "get_settings", lambda: Settings(environment="production")
    )
    client = TestClient(create_app())
    response = client.get("/api/v1/endpoints")
    assert response.status_code == 404
    assert response.json() == {"detail": "Development dashboard data is unavailable"}
    assert client.get("/api/v1/analytics").status_code == 404


def test_default_application_hides_synthetic_routes_and_api_docs(monkeypatch) -> None:
    monkeypatch.delenv("SENTINEL_ENVIRONMENT", raising=False)

    def default_settings() -> Settings:
        return Settings(_env_file=None)

    monkeypatch.setattr(dashboard_routes, "get_settings", default_settings)
    monkeypatch.setattr("app.main.get_settings", default_settings)
    client = TestClient(create_app())

    assert client.get("/api/v1/endpoints").status_code == 404
    assert client.get("/api/v1/analytics").status_code == 404
    assert client.get("/docs").status_code == 404
    assert client.get("/api/v1/openapi.json").status_code == 404
