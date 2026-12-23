# Known limitations

- This repository is a foundation, not a functioning EDR.
- The Windows agent is a native C++ build stub; it has no collector, service lifecycle, buffer, or transport.
- ETW and Windows Event Log are planned sources. They do not imply universal visibility or a custom driver.
- No authentication, agent enrollment, event ingest, detection engine, incident workflow, or response action is implemented.
- PostgreSQL configuration and initial models exist, but no database service is bundled or tested in this environment.
- Linux, eBPF, kernel telemetry, and memory forensics are future work.
- The frontend explicitly reports foundation-only status and has no SOC metrics or simulated events.
- Compatibility, security, performance, and reliability claims require actual test evidence.
