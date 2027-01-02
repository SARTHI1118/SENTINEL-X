# Native Windows agent foundation

The approved Windows implementation is the C++20 user-mode project in this directory. It provides local initialization, configuration, identity, operational logging, health state, graceful shutdown, and opt-in process lifecycle collection. It does not enroll with a backend, send events, authenticate, or install a Windows service. `collection_enabled` remains false by default. When enabled, the agent starts the process ETW collector and queues serialized SENTINEL-X process events for a future transport consumer.

## Architecture

- `config.cpp` strictly loads a UTF-8 `key=value` file, rejects duplicate and unknown keys, and validates URL, identifier, enum, boolean, and bounded integer values.
- `identity.cpp` provisions or loads one opaque identity from `state_directory/agent-id`. Windows `CoCreateGuid` provides a random UUID when no ID is provisioned. Existing identity wins across restart; a conflicting configured identity fails startup.
- `logger.cpp` writes synchronized, escaped JSON lines to standard error and applies the configured severity threshold. Callers use fixed operational messages; credentials and configuration values are not logged.
- `runtime.cpp` owns initialization and the `Starting`, `Running`, `Stopping`, `Stopped`, and `Failed` health states, and starts/stops the process collector when collection is enabled.
- `process_monitor.cpp` consumes the `Microsoft-Windows-Kernel-Process` ETW provider in a real-time user-mode session. Event IDs 1 and 2 are treated as process start and stop. TDH reads process ID, parent process ID, image name, and process sequence/create time from event payloads. ETW event timestamps are formatted as UTC. Process relationships retain a PID plus provider process sequence number (or source creation time, with event timestamp fallback); stop events resolve against that identity, preventing a reused PID from inheriting stale image or parent data. Events are deduplicated in a bounded recent-ID window and queued in a bounded in-memory FIFO. Overflow increments the dropped counter and logs a fixed message. Runtime health exposes running state, queue depth, seen/queued/dropped counters, and collection errors. `pop_process_event()` is the local output boundary for a later transport.
- `event_contract.cpp` retains the existing lightweight event envelope serializer. Backend validation against `schemas/events/` remains authoritative.
- `main.cpp` wires the modules, handles console close/CTRL+C/CTRL+BREAK/Windows shutdown notifications, and uses the current user's `%LOCALAPPDATA%\SENTINEL-X` for default state and config paths.

The default local state directory inherits the current user's Windows profile ACL. A future service installer must create a dedicated service data directory and grant access only to the service identity. This executable does not request elevation, install a service, alter persistence settings, or perform network access. The identity is an endpoint label, not an authentication credential.

## Process collection

The collector uses the `Microsoft-Windows-Kernel-Process` ETW provider with `StartTraceW`, `EnableTraceEx2`, `OpenTraceW`, `ProcessTrace`, TDH property access, and `ControlTraceW` for shutdown and session queries. It does not install a driver or poll process snapshots. Provider process start/stop events are available on Windows 10 and 11. Enabling a cross-process ETW provider requires an administrator, a `Performance Log Users` member, or a supported service identity; ordinary unelevated users may see collector startup fail. A generated session name avoids collision with an existing session. Provider policy, OS configuration, and ETW buffer loss can still interrupt collection. The consumer reports interruptions and retries opening its real-time consumer handle while the session remains active. `ControlTraceW(EVENT_TRACE_CONTROL_QUERY)` supplies cumulative ETW event and real-time buffer loss counters to health reports. The collector reports only events observed after its session starts; it does not backfill processes already running.

Only PID, parent PID, image path/name, event time, endpoint identity, and source metadata are emitted. Command lines, credentials, and process handles are not collected. Process start/stop events are serialized using the canonical `process-event.schema.json` payload. No backend endpoint is added. `main.cpp` drains the bounded queue on a worker thread and writes one JSON event per line to stdout; queue backpressure and handoff failures increment drop/error health counters. Queued events remain volatile until handed off, and shutdown or process failure can lose events that were not yet handed off. Process image paths in stdout should be handled as endpoint telemetry.

## Configuration reference

The default file path is `%LOCALAPPDATA%\SENTINEL-X\agent.conf`. A different path can be supplied as the first command-line argument. The format is UTF-8 text with one `key=value` per line; blank lines and lines beginning with `#` are ignored. No environment-variable secret input or credential field is defined.

| Key | Default | Validation / purpose |
|---|---|---|
| `backend_url` | `https://localhost:8000/api/v1` | Absolute HTTPS URL. Plain HTTP is accepted only for `localhost`, `127.0.0.1`, or `[::1]`. Userinfo and fragments are rejected. No connection is made in this phase. |
| `agent_id` | generated UUID | Optional provisioned opaque ID; 1–128 ASCII letters, digits, `.`, `_`, or `-`. If omitted, a UUID is generated once and persisted. |
| `log_level` | `info` | `error`, `warning`, `info`, or `debug`. |
| `collection_enabled` | `false` | Enables the native ETW process lifecycle collector. The account must have permission to enable a cross-process provider. |
| `connection_timeout_ms` | `5000` | Integer from 100 through 120000 for future transport. |
| `health_interval_seconds` | `30` | Integer from 1 through 3600 for future health reporting. |
| `state_directory` | `%LOCALAPPDATA%\SENTINEL-X` | Local identity/state directory. Must be writable by the current user. |

Example:

```ini
backend_url=https://edr.example.test/api/v1
log_level=info
collection_enabled=false
connection_timeout_ms=5000
health_interval_seconds=30
```

Do not place tokens, passwords, private keys, or other credentials in this file. No secure credential store or agent authentication protocol exists yet.

## Build and test

Use Visual Studio Build Tools with the MSVC C++ toolset, Windows SDK, and CMake 3.24 or newer. From a Visual Studio Developer PowerShell:

```powershell
cmake -S agents/windows/native -B agents/windows/native/out -A x64
cmake --build agents/windows/native/out --config Release
ctest --test-dir agents/windows/native/out -C Release --output-on-failure
```

Tests use temporary user-writable directories and do not need a backend or service registration. The mocked process-monitor unit tests run without elevated rights. The ETW integration test starts a child process and validates start, stop, parent PID, and event serialization; it is marked skipped when the ETW session cannot be started in the runner's security context. The Windows CI workflow reports unit and integration results separately and fails if the live integration test skips. For local live validation, use an elevated Developer PowerShell or an account in Performance Log Users, then run the configure/build commands above followed by `ctest --test-dir agents/windows/native/out -C Release -L unit --output-on-failure` and `ctest --test-dir agents/windows/native/out -C Release -L integration --output-on-failure`. A skipped integration result is not live collection validation.

## Future integration points

Future collectors should follow the injected source and bounded output pattern used by process monitoring. A later transport module must use authenticated TLS and an enrollment/rotation design agreed with the backend. The current backend has endpoint/event persistence models and read-only development routes, but no enrollment or ingestion API; process monitoring intentionally does not invent a wire contract. Windows service-control integration, installation, upgrades, durable local buffering, and service-specific ACL setup are also future work.
