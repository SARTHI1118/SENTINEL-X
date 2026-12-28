"""Environment-based backend settings."""

from pathlib import Path
from typing import Literal
from urllib.parse import urlsplit

from pydantic import Field, SecretStr, field_validator, model_validator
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

    environment: Literal["development", "test", "production"] = "production"
    log_level: str = "INFO"
    database_url: SecretStr | None = Field(default=None, repr=False)
    api_prefix: str = "/api/v1"
    cors_origins: list[str] = Field(default_factory=list)

    @field_validator("cors_origins")
    @classmethod
    def validate_cors_origins(cls, origins: list[str]) -> list[str]:
        for origin in origins:
            parsed = urlsplit(origin)
            if (
                origin == "*"
                or not parsed.hostname
                or parsed.scheme not in {"http", "https"}
                or parsed.path not in {"", "/"}
                or parsed.query
                or parsed.fragment
                or parsed.username
                or parsed.password
            ):
                raise ValueError(
                    "CORS entries must be exact HTTP(S) origins; wildcard origins are not allowed"
                )
        return [origin.rstrip("/") for origin in origins]

    @model_validator(mode="after")
    def production_cors_requires_https(self) -> "Settings":
        if self.environment == "production" and any(
            urlsplit(origin).scheme != "https" for origin in self.cors_origins
        ):
            raise ValueError("Production CORS origins must use HTTPS")
        return self


def get_settings() -> Settings:
    """Create settings on demand so importing the app does not require local secrets."""

    return Settings()
