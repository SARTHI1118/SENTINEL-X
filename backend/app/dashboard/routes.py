"""Bounded read-only routes for the development dashboard fixtures."""

from datetime import UTC, datetime
from math import ceil
from typing import Literal
from uuid import UUID

from fastapi import APIRouter, HTTPException, Query, status

from app.config import get_settings
from app.dashboard.data import (
    ENDPOINTS,
    EVENTS,
    AnalyticsResponse,
    EndpointList,
    EndpointSample,
    EventList,
    EventSample,
    aggregate_events,
    event_timestamp,
    redact_sensitive,
)

router = APIRouter(tags=["dashboard"])
EventTypeFilter = Literal["process", "file", "network", "authentication", "detection"]
SeverityFilter = Literal["informational", "low", "medium", "high", "critical", "not_defined"]


def require_development() -> None:
    """Keep synthetic dashboard fixtures out of non-development environments."""

    if get_settings().environment.lower() != "development":
        raise HTTPException(
            status_code=status.HTTP_404_NOT_FOUND,
            detail="Development dashboard data is unavailable",
        )


def page_slice(items: list, page: int, page_size: int) -> tuple[list, int]:
    total = len(items)
    start = (page - 1) * page_size
    return items[start : start + page_size], total


def safe_event(event: EventSample) -> EventSample:
    return event.model_copy(update={"payload": redact_sensitive(event.payload)})


def as_utc(value: datetime | None) -> datetime | None:
    if value is None:
        return None
    if value.tzinfo is None:
        return value.replace(tzinfo=UTC)
    return value.astimezone(UTC)


def filtered_events(
    q: str | None,
    event_type: str | None,
    severity: str | None,
    endpoint_id: UUID | None,
    start: datetime | None,
    end: datetime | None,
) -> list[EventSample]:
    needle = q.strip().casefold() if q else ""
    selected_type = event_type.casefold() if event_type else ""
    selected_severity = severity.casefold() if severity else ""
    start_utc = as_utc(start)
    end_utc = as_utc(end)
    filtered = []
    for event in EVENTS:
        timestamp = event_timestamp(event)
        if (
            needle
            and needle not in str(event.id).casefold()
            and needle not in event.event_type.casefold()
        ):
            continue
        if selected_type and event.event_type.casefold() != selected_type:
            continue
        if endpoint_id and event.endpoint_id != endpoint_id:
            continue
        if selected_severity == "not_defined" and event.severity is not None:
            continue
        if (
            selected_severity
            and selected_severity != "not_defined"
            and (event.severity or "").casefold() != selected_severity
        ):
            continue
        if start_utc or end_utc:
            if timestamp is None:
                continue
            if start_utc and timestamp < start_utc:
                continue
            if end_utc and timestamp > end_utc:
                continue
        filtered.append(event)
    return filtered


def validate_time_range(start: datetime | None, end: datetime | None) -> None:
    start_utc = as_utc(start)
    end_utc = as_utc(end)
    if start_utc and end_utc and start_utc > end_utc:
        raise HTTPException(status_code=422, detail="start must be earlier than or equal to end")


@router.get("/endpoints", response_model=EndpointList)
def list_endpoints(
    q: str | None = Query(default=None, max_length=128),
    page: int = Query(default=1, ge=1),
    page_size: int = Query(default=20, ge=1, le=100),
) -> EndpointList:
    require_development()
    needle = q.strip().casefold() if q else ""
    filtered = [
        endpoint for endpoint in ENDPOINTS
        if (
            not needle
            or needle in str(endpoint.id).casefold()
            or needle in endpoint.hostname.casefold()
        )
    ]
    items, total = page_slice(filtered, page, page_size)
    return EndpointList(
        items=items,
        page=page,
        page_size=page_size,
        total=total,
        total_pages=ceil(total / page_size),
    )


@router.get("/endpoints/{endpoint_id}", response_model=EndpointSample)
def get_endpoint(endpoint_id: UUID) -> EndpointSample:
    require_development()
    endpoint = next((item for item in ENDPOINTS if item.id == endpoint_id), None)
    if endpoint is None:
        raise HTTPException(status_code=404, detail="Endpoint not found")
    return endpoint


@router.get("/endpoints/{endpoint_id}/events", response_model=EventList)
def list_endpoint_events(
    endpoint_id: UUID,
    page: int = Query(default=1, ge=1),
    page_size: int = Query(default=20, ge=1, le=100),
) -> EventList:
    require_development()
    if not any(endpoint.id == endpoint_id for endpoint in ENDPOINTS):
        raise HTTPException(status_code=404, detail="Endpoint not found")
    filtered = [event for event in EVENTS if event.endpoint_id == endpoint_id]
    items, total = page_slice(filtered, page, page_size)
    return EventList(
        items=[safe_event(event) for event in items], page=page, page_size=page_size,
        total=total, total_pages=ceil(total / page_size),
    )


@router.get("/events", response_model=EventList)
def list_events(
    q: str | None = Query(default=None, max_length=128),
    event_type: EventTypeFilter | None = None,
    severity: SeverityFilter | None = None,
    endpoint_id: UUID | None = None,
    start: datetime | None = None,
    end: datetime | None = None,
    page: int = Query(default=1, ge=1),
    page_size: int = Query(default=20, ge=1, le=100),
) -> EventList:
    require_development()
    validate_time_range(start, end)
    filtered = filtered_events(q, event_type, severity, endpoint_id, start, end)
    items, total = page_slice(filtered, page, page_size)
    return EventList(
        items=[safe_event(event) for event in items], page=page, page_size=page_size,
        total=total, total_pages=ceil(total / page_size),
    )


@router.get("/analytics", response_model=AnalyticsResponse)
def get_analytics(
    event_type: EventTypeFilter | None = None,
    severity: SeverityFilter | None = None,
    endpoint_id: UUID | None = None,
    start: datetime | None = None,
    end: datetime | None = None,
) -> AnalyticsResponse:
    """Return aggregate-only metrics over the filtered development fixtures."""

    require_development()
    validate_time_range(start, end)
    return aggregate_events(
        filtered_events(None, event_type, severity, endpoint_id, start, end), ENDPOINTS
    )


@router.get("/events/{event_id}", response_model=EventSample)
def get_event(event_id: UUID) -> EventSample:
    require_development()
    event = next((item for item in EVENTS if item.id == event_id), None)
    if event is None:
        raise HTTPException(status_code=404, detail="Event not found")
    return safe_event(event)
