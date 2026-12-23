# Authentication and authorization

The backend package does not yet implement user or agent authentication. Before exposing event ingestion, choose an agent identity/enrollment lifecycle and an operator identity provider. Enforce authorization at each API/resource boundary, not only in the UI. Use least-privilege roles and scope queries to authorized endpoints/incidents. Agent authentication must not grant operator privileges. Response actions require explicit policy and authorization checks plus immutable audit context.
