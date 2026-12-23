# ADR 0004: PostgreSQL persistence

- Status: Accepted
- Date: 2026-12-23

## Context

The service needs relational endpoint identity, event references, and room for later alert and incident workflows.

## Decision

Use PostgreSQL as the backend database, SQLAlchemy 2 for persistence, and Alembic for reviewed migrations. Configuration comes from `SENTINEL_DATABASE_URL`; credentials are not stored in source. The initial models are endpoints and accepted security events only.

## Alternatives considered

SQLite, Redis, Kafka, and ClickHouse were considered. SQLite is not the approved default; the other systems add roles and operations not needed in this phase.

## Trade-offs

PostgreSQL must be provisioned and backed up separately. The initial schema is intentionally small and does not establish production retention, partitioning, tenant isolation, or scale.

## Consequences

Readiness checks query PostgreSQL. Migrations must be reviewed and tested against PostgreSQL before claiming database support. No credentials or database dumps belong in Git.
