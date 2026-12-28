"""FastAPI application factory and ASGI application."""

from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware

from app.api.router import api_router
from app.config import get_settings
from app.core.logging import configure_logging


def create_app() -> FastAPI:
    """Build the HTTP application without opening a database connection."""

    settings = get_settings()
    configure_logging(settings.log_level)
    development = settings.environment == "development"
    application = FastAPI(
        title="SENTINEL-X API",
        version="0.1.0",
        description=(
            "Development dashboard fixtures are synthetic. Live endpoint telemetry, "
            "operator authentication, authorization, detections, and response are not implemented."
        ),
        docs_url="/docs" if development else None,
        redoc_url="/redoc" if development else None,
        openapi_url=f"{settings.api_prefix}/openapi.json" if development else None,
    )
    if settings.cors_origins:
        application.add_middleware(
            CORSMiddleware,
            allow_origins=settings.cors_origins,
            allow_credentials=False,
            allow_methods=["GET", "HEAD", "OPTIONS"],
            allow_headers=["Accept", "Content-Type"],
        )
    application.include_router(api_router, prefix=settings.api_prefix)
    return application


app = create_app()
