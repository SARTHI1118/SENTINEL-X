# ADR 0008: Native C++ Windows agent

- Status: Accepted
- Date: 2026-12-23

## Context

The first demonstrable product is a Windows 10/11 user-mode agent using supported Windows interfaces. Endpoint installation should not require Python.

## Decision

Use C++20, CMake, MSVC, and the supported Windows SDK. Organize the project under `agents/windows/native/`. Keep collection, service lifecycle, event contract validation/serialization, buffering, and transport modular. This ADR does not authorize a kernel driver.

## Alternatives considered

Python as the endpoint runtime, MinGW as the primary Windows SDK toolchain, and placing endpoint logic in the backend were considered and rejected.

## Trade-offs

Native code increases build and memory-safety responsibilities and requires Windows toolchain availability. CMake gives a portable build description, not portable access to Windows APIs.

## Consequences

The current machine needs MSVC, Windows SDK, and CMake before native build validation. CI needs a Windows runner. The present C++ executable is only a foundation stub.
