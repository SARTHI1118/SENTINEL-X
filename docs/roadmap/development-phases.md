# Development phase gates

1. **Foundation:** agreed ownership, meaningful configuration, consistent docs, schemas, and toolchain requirements.
2. **Contracts:** validate every event schema; shared C++ and Python examples pass the same positive/negative fixtures.
3. **Windows user mode:** source-by-source coverage and loss behavior tested on named Windows 10/11 builds; no kernel claims.
4. **Backend/detection:** authenticated ingest, PostgreSQL migration/recovery, rule provenance, alert tests, and audit.
5. **Frontend:** API-backed workflows, error/empty/stale states, accessibility, and no fake telemetry.
6. **Linux:** supported distro/kernel matrix and explicit degraded behavior.
7. **Advanced analysis:** authorized memory custody and justified kernel integration validated in isolated labs.
8. **Release:** compatibility, security, reliability, performance, upgrade/rollback, and documentation evidence.
