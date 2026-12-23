# ADR 0003: Agent communication boundary

- Status: Accepted for design; implementation deferred
- Date: 2026-12-23

## Context

Endpoint events cross an untrusted network boundary and can contain sensitive process and user data.

## Decision

Use TLS for agent-to-backend transport. Before production implementation, define per-agent identity, enrollment, credential rotation/revocation, bounded batch sizes, acknowledgement/retry behavior, replay/duplicate handling, and server-side schema validation. Do not let event transport authorize response actions.

## Alternatives considered

Unauthenticated HTTP, shared long-lived agent secrets, and a broker-first protocol were considered and rejected for the initial boundary.

## Trade-offs

TLS and lifecycle management add enrollment and operations work. A direct HTTP API is simpler initially but may need a separate queue if measured scale requires one.

## Consequences

No transport is claimed as implemented in Phase 1. Authentication and authorization details require a separate design before endpoints or actions are exposed.
