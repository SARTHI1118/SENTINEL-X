"""Deterministic sample data for the development dashboard only."""

from typing import Literal
from uuid import UUID

from pydantic import BaseModel


class EndpointSample(BaseModel):
    id: UUID
    agent_id: str
    hostname: str
    platform: str
    platform_version: str
    last_seen_at: str


class EventSample(BaseModel):
    id: UUID
    timestamp: str
    event_type: str
    endpoint_id: UUID
    endpoint_hostname: str
    summary: str
    details: str


class DashboardData(BaseModel):
    data_mode: Literal["synthetic"] = "synthetic"


class EndpointList(DashboardData):
    items: list[EndpointSample]


class EventList(DashboardData):
    items: list[EventSample]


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

EVENTS = [
    EventSample(
        id=UUID("cde73bf1-47ee-47fb-9e23-7c3ecb1a1001"),
        timestamp="2026-12-27T09:42:00Z",
        event_type="process",
        endpoint_id=ENDPOINTS[0].id,
        endpoint_hostname=ENDPOINTS[0].hostname,
        summary="Process started: powershell.exe",
        details="Synthetic sample event. A PowerShell process started under the lab user account.",
    ),
    EventSample(
        id=UUID("cde73bf1-47ee-47fb-9e23-7c3ecb1a1002"),
        timestamp="2026-12-27T09:37:00Z",
        event_type="network",
        endpoint_id=ENDPOINTS[1].id,
        endpoint_hostname=ENDPOINTS[1].hostname,
        summary="Outbound connection observed",
        details="Synthetic sample event. A TCP connection to 192.0.2.40:443 was observed.",
    ),
    EventSample(
        id=UUID("cde73bf1-47ee-47fb-9e23-7c3ecb1a1003"),
        timestamp="2026-12-27T09:21:00Z",
        event_type="authentication",
        endpoint_id=ENDPOINTS[2].id,
        endpoint_hostname=ENDPOINTS[2].hostname,
        summary="Interactive sign-in completed",
        details="Synthetic sample event. A successful interactive lab sign-in was recorded.",
    ),
]
