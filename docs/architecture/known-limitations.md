# Known limitations

- This repository is a foundation, not a functioning EDR.
- The Windows agent is a native C++ build stub; it has no collector, service lifecycle, buffer, or transport.
- ETW and Windows Event Log are planned sources. They do not imply universal visibility or a custom driver.
- No authentication, agent enrollment, event ingest, detection engine, incident workflow, or response action is implemented.
- PostgreSQL configuration and initial models exist, but no database service is bundled or tested in this environment.
- Linux, eBPF, kernel telemetry, and memory forensics are future work.
- The frontend's endpoint, event, and analytics data is deterministic synthetic fixture content, available only in development mode; it is not telemetry or evidence of threats.
- Operator authentication, resource authorization, live ingest, detections, incident workflows, and response are not implemented. The app is not production-ready for real endpoint telemetry.
- A loopback-only development Compose stack exists, but it has not been built or exercised on this host because Docker is unavailable.
- A PostgreSQL migration has not been verified against a clean live disposable database. Tests cover PostgreSQL SQL rendering offline and readiness with SQLite and a missing DSN, not a PostgreSQL service.
- There is no frontend lint command/configuration or dependency lockfile. CI currently uses npm install and Python manifest version ranges; exact dependency resolution is not fully reproducible.
- Hosted GitHub Actions results could not be queried from the audited host; workflow definitions and local checks were inspected separately.
- Compatibility, security, performance, and reliability claims are limited to the checks actually run.
