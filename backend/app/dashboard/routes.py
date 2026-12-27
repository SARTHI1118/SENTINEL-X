"""Read-only synthetic data routes for local dashboard development."""

from fastapi import APIRouter, HTTPException, status

from app.config import get_settings
from app.dashboard.data import ENDPOINTS, EVENTS, EndpointList, EventList

router = APIRouter(tags=["dashboard"])


def require_development() -> None:
    """Keep synthetic dashboard fixtures out of non-development environments."""

    if get_settings().environment.lower() != "development":
        raise HTTPException(
            status_code=status.HTTP_404_NOT_FOUND,
            detail="Development dashboard data is unavailable",
        )


@router.get("/endpoints", response_model=EndpointList)
def list_sample_endpoints() -> EndpointList:
    require_development()
    return EndpointList(items=ENDPOINTS)


@router.get("/events", response_model=EventList)
def list_sample_events() -> EventList:
    require_development()
    return EventList(items=EVENTS)
