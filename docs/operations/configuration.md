# Configuration

Backend development settings use the `SENTINEL_` environment prefix. Copy `.env.example` to a local ignored `.env` and replace the database placeholder with a development-only PostgreSQL DSN. Do not commit `.env` or print the DSN. The API prefix defaults to `/api/v1`; CORS is limited to configured origins. Agent configuration is not active until an agent implementation defines and validates its settings.
