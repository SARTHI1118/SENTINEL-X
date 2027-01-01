# Native Windows agent foundation

The approved Windows implementation is the C++20 user-mode project in this directory. It establishes local initialization, configuration, identity, operational logging, health state, and graceful process shutdown. It does not collect telemetry, enroll with a backend, send events, authenticate, or install a Windows service. `collection_enabled` is configuration groundwork and remains off by default; setting it does not activate a collector.

## Architecture

- `config.cpp` strictly loads a UTF-8 `key=value` file, rejects duplicate and unknown keys, and validates URL, identifier, enum, boolean, and bounded integer values.
- `identity.cpp` provisions or loads one opaque identity from `state_directory/agent-id`. Windows `CoCreateGuid` provides a random UUID when no ID is provisioned. Existing identity wins across restart; a conflicting configured identity fails startup.
- `logger.cpp` writes synchronized, escaped JSON lines to standard error and applies the configured severity threshold. Callers use fixed operational messages; credentials and configuration values are not logged.
- `runtime.cpp` owns initialization and the `Starting`, `Running`, `Stopping`, `Stopped`, and `Failed` health states. It has no collector or transport dependency.
- `event_contract.cpp` retains the existing lightweight event envelope serializer. Backend validation against `schemas/events/` remains authoritative.
- `main.cpp` wires the modules, handles console close/CTRL+C/CTRL+BREAK/Windows shutdown notifications, and uses the current user's `%LOCALAPPDATA%\SENTINEL-X` for default state and config paths.

The default local state directory inherits the current user's Windows profile ACL. A future service installer must create a dedicated service data directory and grant access only to the service identity. This executable does not request elevation, install a service, alter persistence settings, or perform network access. The identity is an endpoint label, not an authentication credential.

## Configuration reference

The default file path is `%LOCALAPPDATA%\SENTINEL-X\agent.conf`. A different path can be supplied as the first command-line argument. The format is UTF-8 text with one `key=value` per line; blank lines and lines beginning with `#` are ignored. No environment-variable secret input or credential field is defined.

| Key | Default | Validation / purpose |
|---|---|---|
| `backend_url` | `https://localhost:8000/api/v1` | Absolute HTTPS URL. Plain HTTP is accepted only for `localhost`, `127.0.0.1`, or `[::1]`. Userinfo and fragments are rejected. No connection is made in this phase. |
| `agent_id` | generated UUID | Optional provisioned opaque ID; 1–128 ASCII letters, digits, `.`, `_`, or `-`. If omitted, a UUID is generated once and persisted. |
| `log_level` | `info` | `error`, `warning`, `info`, or `debug`. |
| `collection_enabled` | `false` | Boolean setting for a future collector. No collector exists in this phase. |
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

Tests use temporary user-writable directories and do not need administrator access, a backend, or service registration. The existing Windows CI workflow uses the same configure/build/CTest sequence.

## Future integration points

Collectors should implement an interface that can be injected into `AgentRuntime`, with collection behind explicit configuration and independent unit tests. A later transport module must use authenticated TLS and an enrollment/rotation design agreed with the backend. The current backend has endpoint/event persistence models and read-only development routes, but no enrollment or ingestion API; this foundation intentionally does not invent a wire contract. Windows service-control integration, installation, upgrades, and service-specific ACL setup are also future work.
