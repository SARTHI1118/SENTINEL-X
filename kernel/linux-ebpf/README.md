# Linux eBPF telemetry (future work)

No eBPF program is active in Phase 1. Future C programs must use supported hooks, pass the target kernel verifier, check kernel/BTF/features and required capabilities, and document fallback behavior. Do not treat procfs or audit collection as equivalent to eBPF coverage.
