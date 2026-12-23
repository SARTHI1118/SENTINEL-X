"""FastAPI dependencies for scoped database sessions."""

from collections.abc import Iterator

from sqlalchemy.orm import Session

from app.database.connection import get_session_factory


def get_db_session() -> Iterator[Session]:
    """Yield a request-scoped session and close it after the response."""

    session = get_session_factory()()
    try:
        yield session
    finally:
        session.close()
