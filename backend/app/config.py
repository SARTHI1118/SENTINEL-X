"""Environment-based backend settings."""

from pathlib import Path

from pydantic import Field, SecretStr
from pydantic_settings import BaseSettings, SettingsConfigDict

REPOSITORY_ROOT = Path(__file__).resolve().parents[2]


class Settings(BaseSettings):
    """Runtime configuration loaded from the environment or the local root .env file."""

    model_config = SettingsConfigDict(
        env_prefix="SENTINEL_",
        env_file=REPOSITORY_ROOT / ".env",
        env_file_encoding="utf-8",
        extra="ignore",
    )

    environment: str = "development"
    log_level: str = "INFO"
    database_url: SecretStr | None = Field(default=None, repr=False)
    api_prefix: str = "/api/v1"
    cors_origins: list[str] = Field(default_factory=list)


def get_settings() -> Settings:
    """Create settings on demand so importing the app does not require local secrets."""

    return Settings()
