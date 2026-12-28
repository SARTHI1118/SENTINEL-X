"""Deterministic, explicitly synthetic data for the development dashboard."""

from collections import Counter
from datetime import UTC, datetime
from typing import Any, Literal
from uuid import UUID

from pydantic import BaseModel


class EndpointSample(BaseModel):
    id: UUID
    agent_id: str | None
    hostname: str
    platform: str | None
    platform_version: str | None
    agent_version: str | None = None
    registered_at: datetime | None = None
    last_seen_at: datetime | None
    # "registered" means a fixture record exists; it makes no claim about connectivity.
    status: Literal["registered"] = "registered"


class EventSample(BaseModel):
    id: UUID
    timestamp: datetime
    event_type: str
    severity: str | None = None
    endpoint_id: UUID
    endpoint_hostname: str
    summary: str
    details: str
    payload: dict[str, Any]


class DashboardData(BaseModel):
    data_mode: Literal["synthetic"] = "synthetic"


class Page(BaseModel):
    page: int
    page_size: int
    total: int
    total_pages: int


class EndpointList(DashboardData, Page):
    items: list[EndpointSample]


class EventList(DashboardData, Page):
    items: list[EventSample]


class CountMetric(BaseModel):
    key: str
    label: str
    count: int
    percentage: float


class TimelinePoint(BaseModel):
    timestamp: datetime
    count: int


class AnalyticsResponse(DashboardData):
    registered_sample_endpoints: int
    total_events: int
    severity_distribution: list[CountMetric]
    event_type_distribution: list[CountMetric]
    endpoint_distribution: list[CountMetric]
    timeline: list[TimelinePoint]
    time_bucket_seconds: int
    untimed_events: int


ENDPOINTS = [
    EndpointSample(
        id=UUID("7d6c0f4f-2de3-4da1-8d57-756a88fd1e01"),
        agent_id="sample-agent-001",
        hostname="lab-windows-01",
        platform="Windows",
        platform_version="11 Enterprise",
        last_seen_at="2026-12-27T09:42:00Z",
    ),
    EndpointSample(
        id=UUID("7d6c0f4f-2de3-4da1-8d57-756a88fd1e02"),
        agent_id="sample-agent-002",
        hostname="lab-linux-01",
        platform="Linux",
        platform_version="Ubuntu 24.04 LTS",
        last_seen_at="2026-12-27T09:37:00Z",
    ),
    EndpointSample(
        id=UUID("7d6c0f4f-2de3-4da1-8d57-756a88fd1e03"),
        agent_id="sample-agent-003",
        hostname="lab-windows-02",
        platform="Windows",
        platform_version="10 Enterprise",
        last_seen_at="2026-12-27T09:21:00Z",
    ),
]


def _event(
    event_id: str,
    endpoint_index: int,
    timestamp: str,
    event_type: str,
    summary: str,
    details: str,
    payload: dict[str, Any],
    severity: str | None = None,
) -> EventSample:
    endpoint = ENDPOINTS[endpoint_index]
    event_uuid = UUID(event_id)
    event_time = datetime.fromisoformat(timestamp.replace("Z", "+00:00"))
    structured_payload = {
        "schema_version": "1.0.0",
        "event_id": str(event_uuid),
        "event_type": event_type,
        "timestamp": timestamp,
        "endpoint": {
            "endpoint_id": str(endpoint.id),
            "hostname": endpoint.hostname,
            "platform": (endpoint.platform or "unknown").lower(),
            **(
                {"platform_version": endpoint.platform_version}
                if endpoint.platform_version
                else {}
            ),
        },
        "source": {"name": "synthetic-demo-fixture", "version": "1.0"},
        **payload,
    }
    return EventSample(
        id=event_uuid,
        timestamp=event_time,
        event_type=event_type,
        severity=severity,
        endpoint_id=endpoint.id,
        endpoint_hostname=endpoint.hostname,
        summary=summary,
        details=details,
        payload=structured_payload,
    )


EVENTS = [
    _event(
        "cde73bf1-47ee-47fb-9e23-7c3ecb1a1001", 0, "2026-12-27T09:42:00Z", "process",
        "Process started: powershell.exe", "Synthetic sample process start.",
        {
            "process": {
                "action": "start",
                "pid": 1840,
                "image_path": "C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe",
            }
        },
    ),
    _event(
        "cde73bf1-47ee-47fb-9e23-7c3ecb1a1002", 1, "2026-12-27T09:37:00Z", "network",
        "Outbound connection observed", "Synthetic sample TCP connection.",
        {
            "network": {
                "action": "connect", "protocol": "tcp", "remote_address": "192.0.2.40",
                "remote_port": 443,
            }
        },
    ),
    _event(
        "cde73bf1-47ee-47fb-9e23-7c3ecb1a1003", 2, "2026-12-27T09:21:00Z", "authentication",
        "Interactive sign-in completed", "Synthetic sample successful sign-in.",
        {
            "authentication": {
                "action": "success", "account": "demo-user", "logon_type": "interactive"
            }
        },
    ),
    _event(
        "cde73bf1-47ee-47fb-9e23-7c3ecb1a1004", 0, "2026-12-27T08:55:00Z", "detection",
        "Demo detection: unusual process sequence",
        "Synthetic demonstration detection; not an analytic result.",
        {
            "detection": {
                "rule_id": "demo-rule-001", "rule_version": "1.0",
                "title": "Unusual process sequence", "severity": "medium",
                "source_event_ids": ["cde73bf1-47ee-47fb-9e23-7c3ecb1a1001"],
            }
        },
        "medium",
    ),
]


def redact_sensitive(value: Any) -> Any:
    """Return JSON-safe event data with credential-like fields removed recursively."""

    sensitive = (
        "password", "secret", "token", "credential", "authorization", "private_key",
        "private-key", "privatekey", "api_key", "access_key", "bearer", "cookie",
    )
    if isinstance(value, dict):
        return {
            str(key): "[REDACTED]" if any(part in str(key).lower() for part in sensitive)
            else redact_sensitive(item)
            for key, item in value.items()
        }
    if isinstance(value, list):
        return [redact_sensitive(item) for item in value]
    if value is None or isinstance(value, (str, int, float, bool)):
        return value
    return str(value)


SEVERITY_LEVELS = ("informational", "low", "medium", "high", "critical")
EVENT_TYPES = ("process", "file", "network", "authentication", "detection")


def event_timestamp(event: EventSample) -> datetime | None:
    """Parse a fixture timestamp defensively and normalize valid values to UTC."""

    try:
        value = event.timestamp
        if isinstance(value, str):
            value = datetime.fromisoformat(value.replace("Z", "+00:00"))
        if not isinstance(value, datetime):
            return None
        if value.tzinfo is None:
            return value.replace(tzinfo=UTC)
        return value.astimezone(UTC)
    except (TypeError, ValueError, OverflowError):
        return None


def _metrics(counts: Counter[str], labels: dict[str, str], total: int) -> list[CountMetric]:
    metrics = [
        CountMetric(
            key=key,
            label=labels.get(key, key),
            count=count,
            percentage=round(count * 100 / total, 2) if total else 0,
        )
        for key, count in counts.items()
    ]
    nonzero = [index for index, metric in enumerate(metrics) if metric.count]
    if total and nonzero:
        last = nonzero[-1]
        metrics[last].percentage = round(
            100 - sum(metric.percentage for index, metric in enumerate(metrics) if index != last),
            2,
        )
    return metrics


def aggregate_events(
    events: list[EventSample], endpoints: list[EndpointSample]
) -> AnalyticsResponse:
    """Aggregate the already-filtered bounded event set without filling empty time buckets."""

    total = len(events)
    type_counts = Counter(event.event_type for event in events)
    severity_counts = Counter(event.severity or "not_defined" for event in events)
    endpoint_counts = Counter(str(event.endpoint_id) for event in events)
    endpoint_labels = {str(endpoint.id): endpoint.hostname for endpoint in endpoints}
    type_metrics = _metrics(type_counts, {}, total)
    type_metrics.sort(key=lambda metric: (-metric.count, metric.key))
    severity_metrics = _metrics(
        Counter({key: severity_counts.get(key, 0) for key in (*SEVERITY_LEVELS, "not_defined")}),
        {"not_defined": "Not defined"},
        total,
    )
    endpoint_metrics = _metrics(endpoint_counts, endpoint_labels, total)
    endpoint_metrics.sort(key=lambda metric: (-metric.count, metric.label.casefold()))

    timestamps = [
        timestamp for event in events if (timestamp := event_timestamp(event)) is not None
    ]
    untimed = total - len(timestamps)
    if timestamps:
        span_seconds = max((max(timestamps) - min(timestamps)).total_seconds(), 0)
    else:
        span_seconds = 0
    if span_seconds <= 86400:
        bucket_seconds = 3600
    elif span_seconds <= 604800:
        bucket_seconds = 21600
    elif span_seconds <= 5184000:
        bucket_seconds = 86400
    else:
        bucket_seconds = 604800
    buckets: Counter[int] = Counter(
        int(timestamp.timestamp()) // bucket_seconds * bucket_seconds for timestamp in timestamps
    )
    timeline = [
        TimelinePoint(timestamp=datetime.fromtimestamp(epoch, UTC), count=count)
        for epoch, count in sorted(buckets.items())
    ]
    return AnalyticsResponse(
        registered_sample_endpoints=len(endpoints),
        total_events=total,
        severity_distribution=severity_metrics,
        event_type_distribution=type_metrics,
        endpoint_distribution=endpoint_metrics,
        timeline=timeline,
        time_bucket_seconds=bucket_seconds,
        untimed_events=untimed,
    )
