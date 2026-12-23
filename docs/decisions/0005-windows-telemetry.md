# ADR 0005: Windows user-mode telemetry sources

- Status: Accepted for investigation; implementation deferred
- Date: 2026-12-23

## Context

Windows is the primary platform, but telemetry coverage varies by provider, policy, privilege, and OS version.

## Decision

Build the Windows agent as a native C++ user-mode service. Evaluate supported Windows APIs, selected ETW providers, and Windows Event Log. Do not add a custom Windows kernel driver in Phase 1. Distinguish user-mode collection from kernel-level telemetry in UI and documentation.

## Alternatives considered

Python endpoint runtime, undocumented hooks, and a custom driver for initial process/file/network coverage were considered and rejected.

## Trade-offs

User-mode sources can have coverage gaps and races. ETW is an OS tracing mechanism, not a SENTINEL-X driver. Some telemetry may need later supported kernel integration, which increases compatibility and signing obligations.

## Consequences

For every source, record provider/API, supported Windows build, privilege, expected loss modes, overhead, and validation evidence before claiming coverage.
