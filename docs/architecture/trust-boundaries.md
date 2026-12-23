# Trust boundaries

- **Endpoint to backend:** endpoint events are untrusted input. Authenticate agents, bind credentials to registered identities, enforce request and field limits, validate schemas, and treat timestamps and metadata as claims.
- **Operator to backend:** authentication and role/resource authorization are required before access to endpoint data or response workflows. These controls are planned, not yet implemented.
- **Backend to database:** use a least-privilege database role, secret-based connection configuration, parameterized ORM operations, restricted network reachability, and migration review.
- **Memory artifacts:** treat captures and analysis output as highly sensitive evidence. Restrict access, encrypt storage, hash artifacts, record custody, and use explicit retention/deletion policy.
- **Build and release:** protect source, dependency resolution, signing material, and release credentials. Never place private signing material in the repository.

See the threat model under `docs/security/`.
