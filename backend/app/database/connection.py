"""Database engine and session lifecycle helpers."""

from functools import lru_cache

from sqlalchemy import Engine, create_engine
from sqlalchemy.orm import Session, sessionmaker

from app.config import get_settings


@lru_cache(maxsize=1)
def get_engine() -> Engine:
    """Create the PostgreSQL engine only when a database operation is requested."""

    settings = get_settings()
    if settings.database_url is None:
        raise RuntimeError("SENTINEL_DATABASE_URL is not configured")
    return create_engine(
        settings.database_url.get_secret_value(),
        pool_pre_ping=True,
        hide_parameters=True,
    )


def get_session_factory() -> sessionmaker[Session]:
    """Return a factory with explicit transaction scope for request dependencies."""

    return sessionmaker(bind=get_engine(), autoflush=False, expire_on_commit=False)
