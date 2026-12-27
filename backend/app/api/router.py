"""API route composition."""

from fastapi import APIRouter

from app.dashboard.routes import router as dashboard_router
from app.health.routes import router as health_router

api_router = APIRouter()
api_router.include_router(dashboard_router)
api_router.include_router(health_router)
