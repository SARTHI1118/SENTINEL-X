# Native Windows agent foundation

This directory is the C++/CMake home for the Windows user-mode agent. The current target is only a buildable foundation; it does not collect telemetry, start a Windows service, manage ETW sessions, or communicate with the backend.

`sentinel_event_contract` provides a small envelope serializer and envelope checks. It has no external C++ JSON dependency and does not parse arbitrary payload JSON or perform full JSON Schema validation. Event-specific adapters must provide UTF-8 serialized JSON objects; the backend performs authoritative validation using the shared files in `schemas/events/`. The C++ tests exercise envelope fields, schema version, timestamp shape, string escaping, event-type/payload-key consistency, and required-field rejection.

## Toolchain

Use a supported Visual Studio Build Tools installation with the MSVC C++ toolset, Windows SDK, and CMake 3.24 or newer. MinGW is not the supported Windows API toolchain. No custom kernel driver is part of this phase.

## Configure and build

From a Visual Studio Developer PowerShell in this directory:

```powershell
cmake -S . -B out -G "Visual Studio 17 2022" -A x64
cmake --build out --config Debug
ctest --test-dir out -C Debug --output-on-failure
```

Process collection, ETW, Windows Event Log, buffering, transport, Windows service lifecycle, and agent health reporting belong to later implementation work.
