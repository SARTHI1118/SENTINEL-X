"""Configuration security boundary tests."""

from pydantic import SecretStr, ValidationError

from app.config import Settings


def test_environment_defaults_to_production(monkeypatch) -> None:
    monkeypatch.delenv("SENTINEL_ENVIRONMENT", raising=False)
    assert Settings(_env_file=None).environment == "production"


def test_cors_accepts_exact_development_origin_and_normalizes_trailing_slash() -> None:
    settings = Settings(
        environment="development", cors_origins=["http://localhost:5173/"]
    )
    assert settings.cors_origins == ["http://localhost:5173"]


def test_cors_rejects_wildcards_and_production_http_origins() -> None:
    try:
        Settings(environment="development", cors_origins=["*"])
    except ValidationError:
        pass
    else:
        raise AssertionError("wildcard CORS origin was accepted")

    try:
        Settings(environment="production", cors_origins=["http://console.example.test"])
    except ValidationError:
        pass
    else:
        raise AssertionError("production HTTP CORS origin was accepted")


def test_database_url_is_not_in_settings_repr() -> None:
    settings = Settings(
        database_url=SecretStr("postgresql+psycopg://user:secret@localhost/sentinel_test")
    )
    assert "secret" not in repr(settings)
