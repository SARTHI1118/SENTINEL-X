# Schema migration policy

Update the authoritative JSON Schema first, then add positive/negative fixtures and update C++/Python consumers or generated models from that contract. Review the telemetry source and coverage impact. Never hand-maintain divergent schemas in component folders. Backend database migrations are separate Alembic revisions and must preserve event provenance and historical interpretation. Rollback and mixed-version behavior must be tested before deployment.
