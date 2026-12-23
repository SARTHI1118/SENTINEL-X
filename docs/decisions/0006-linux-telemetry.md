# ADR 0006: Future Linux telemetry

- Status: Accepted direction; implementation deferred
- Date: 2026-12-23

## Context

Linux is a secondary target after the initial Windows prototype, with distribution and kernel diversity.

## Decision

Plan a Python user-space agent using Linux Audit and selected eBPF integrations. Implement eBPF programs in C and evaluate BTF/CO-RE and kernel feature compatibility. Use procfs only for appropriate inventory/fallback needs, and avoid custom kernel modifications.

## Alternatives considered

Custom kernel patches and claiming a single Linux behavior across all distributions were rejected.

## Trade-offs

Privileges, kernel hooks, BTF availability, distribution packaging, and verifier behavior vary. A fallback source will not necessarily provide equivalent event coverage.

## Consequences

Linux support is not part of the first Windows prototype. Maintain a tested distro/kernel matrix and report per-source coverage and degradation honestly.
