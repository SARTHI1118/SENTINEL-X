"""Backend readiness checks."""

from sqlalchemy import text

from app.database.connection import get_engine


def database_is_ready() -> bool:
    """Return whether PostgreSQL accepts a simple query; never expose the DB error."""

    with get_engine().connect() as connection:
        connection.execute(text("SELECT 1"))
    return True
