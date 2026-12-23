# Threat model (foundation)

## Assets

Endpoint identity and telemetry, operator accounts, detection/rule integrity, database contents, audit records, and memory-forensics evidence.

## Trust boundaries and threats

Endpoint events may be forged, replayed, malformed, delayed, or oversized. A compromised agent may use its identity to submit misleading data. API authorization errors can expose endpoint activity across users or organizations. Database and log access can leak commands, usernames, paths, credentials, or evidence. Malicious rules and parser inputs can consume resources. Response actions can disrupt endpoints. Build/dependency compromise can ship malicious binaries.

## Required controls

Authenticate and scope agents and users; validate at ingress; enforce size/time/resource bounds; protect secrets; audit privileged operations; minimize and retain data intentionally; sign and verify releases; review rules and migrations; test failure modes. Response actions require explicit authorization, scope, expiry, and audit.

This is an initial threat model, not a security assessment. Update it as protocols, deployment, identity, and response capabilities are implemented.
