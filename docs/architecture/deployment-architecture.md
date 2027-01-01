# Deployment architecture

The planned product topology has a Windows user-mode service communicating with a FastAPI backend over authenticated TLS, PostgreSQL behind the backend, and a browser frontend consuming backend APIs. The Windows C++ process foundation now covers local configuration, identity persistence, logging, and graceful process shutdown, but it is not yet a Windows service and has no enrollment, authenticated transport, or live ingest. Operator authentication, authorization, and production telemetry boundaries are also not implemented.

The loopback-only development stack is defined in [deployment instructions](../DEPLOYMENT.md), using the existing FastAPI/PostgreSQL/React architecture. It explicitly enables deterministic synthetic fixtures and is not a production deployment. Backend defaults to production mode, which hides development fixtures and OpenAPI docs. CORS origins must be exact; production origins must use HTTPS.

Production TLS termination, identity provider, operator/resource authorization, network zones, backup and restore, upgrade/rollback, availability, observability, and incident response remain open. No production deployment profile is provided. Docker configuration was added for development but was not built or run on the audited host because Docker is unavailable.
