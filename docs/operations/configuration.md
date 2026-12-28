# Configuration

Backend settings use the `SENTINEL_` environment prefix and default to `production`. Set `SENTINEL_ENVIRONMENT=development` explicitly to enable synthetic endpoint, event, and analytics routes and interactive API docs. CORS accepts exact HTTP(S) origins only, rejects wildcards, and requires HTTPS origins in production. CORS credentials are disabled and only read-oriented methods are allowed.

`SENTINEL_DATABASE_URL` is a `SecretStr` and is required for migrations and readiness. Do not commit `.env` or print the DSN. For local development, use the loopback-only Compose configuration and provide a local-only URL-safe `POSTGRES_PASSWORD` in the process environment; never reuse production credentials. `VITE_SENTINEL_API_URL` is public browser configuration and must not contain credentials. Agent configuration is not active until an agent implementation defines and validates its settings.
