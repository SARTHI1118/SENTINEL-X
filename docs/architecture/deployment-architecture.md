# Deployment architecture

Phase 1 supports developer setup only. The planned topology has a Windows user-mode service communicating with a FastAPI backend over authenticated TLS, PostgreSQL behind the backend, and a browser frontend consuming backend APIs. Local development may run the backend and PostgreSQL on one trusted development host; this is not a production deployment profile.

The frontend may be served separately from the API. Production TLS termination, identity provider, network zones, backup, upgrade, and high-availability design remain open and must be documented before deployment claims. Docker files remain future deployment placeholders; Docker was not detected in the audited environment and is not required for this phase.
