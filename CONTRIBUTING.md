# Contributing to SENTINEL-X

Keep contributions within the phase in `docs/roadmap/project-roadmap.md` and preserve the approved Windows-first architecture. Windows endpoint code belongs in the native C++/CMake project; shared event definitions belong only under `schemas/events/`; backend-owned validation and normalization belong in the backend.

## Before implementation

- Read the relevant ADR and ownership documentation.
- Do not add telemetry fields without a real, named source and a coverage note.
- Do not claim user-mode collection provides kernel visibility.
- Keep generated models derived from the authoritative JSON Schemas.
- Avoid credentials, endpoint captures, memory dumps, and private evidence in commits.

## Changes and validation

Describe scope, affected OS/toolchain, setup changes, validation performed, and known limitations. Run only the component checks whose dependencies are installed; report skipped checks and why. No dependency should be installed on a developer machine without their approval. Never claim a check passed unless it was run.

Kernel, memory-acquisition, and high-impact response changes require separate architecture and lab-safety review before implementation.
