# ADR 0007: Authorized memory-forensics integration

- Status: Accepted direction; implementation deferred
- Date: 2026-12-23

## Context

Memory acquisition and analysis can expose credentials and personal data, produce large artifacts, and affect endpoint stability.

## Decision

Integrate established tooling, including Volatility 3 for analysis, through an authorized and separately controlled workflow. Preserve hashes and chain-of-custody metadata. Keep evidence outside normal event tables and exclude dumps and private evidence from Git.

## Alternatives considered

Building a memory acquisition/analysis engine in this project or treating memory captures as routine telemetry was rejected.

## Trade-offs

Tool and OS-build support must be evaluated. Acquisition requires authorization, isolated storage, encryption, retention/deletion policy, and analyst review.

## Consequences

No acquisition or analysis capability exists in Phase 1. Findings must retain tool/version/provenance and must not silently become confirmed detections.
