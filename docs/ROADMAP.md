# SENTINEL-X roadmap

1. **Architecture and development foundation — current.** Align docs, schemas, language/toolchain choices, config, and component skeletons.
2. **Shared event architecture.** Validate JSON Schema contracts and implement compatible C++/Python validation.
3. **Windows user-mode agent.** Add a limited, documented telemetry slice from supported Windows APIs/ETW and validate it on Windows 10/11.
4. **Detection and backend workflows.** Add authenticated registration/ingest, storage, rules, alert lifecycle, and audit with PostgreSQL.
5. **Frontend operations UI.** Connect endpoint, event, and alert workflows to actual APIs; no fabricated metrics.
6. **Linux agent.** Add Linux Audit/eBPF collection after the Windows prototype, with compatibility matrix and fallback reporting.
7. **Memory and kernel integrations.** Authorized memory workflow and only justified, supported kernel visibility after lab safety and coverage review.
8. **Integration and release validation.** Compatibility, reliability, performance, security, upgrade/recovery, and documentation evidence.

The sequence does not make Linux, kernel visibility, memory forensics, or response functionality available before their implementation and validation.
