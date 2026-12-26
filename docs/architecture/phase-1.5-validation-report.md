# Phase 1.5 validation report

Audit date: 2026-12-23  
Assessment: **Foundation work completed; Phase 1.5 acceptance remains blocked by unavailable local dependencies and native toolchain.** No endpoint collection, detections, response, memory acquisition, driver, or Linux telemetry was implemented.

## Work completed

- Re-inspected repository paths and manifests before edits. The Git checkout was clean on `main`, tracking `origin/main`; the remote name was inspected but its URL was not printed or changed.
- Preserved the existing architecture fields and names. No event schema field was renamed.
- Added the backend schema loader/validator and promoted `jsonschema[format]` from development-only to runtime because authoritative runtime validation needs it, including date-time format support. Added its directly imported `referencing` dependency.
- Added 29 synthetic event fixtures: 7 valid and 22 invalid across common, process, file, network, authentication, and detection cases.
- Added Python tests for schema loading, Draft 2020-12 schema checks, references, positive/negative fixtures, format checks, unknown-property behavior, version rejection, and invalid schema definitions.
- Added a standard-library-only C++ envelope serializer and CTest conformance target. Full event-specific payload parsing/schema validation remains in Python.
- Added this report and the authoritative [event-contract description](event-contract.md), plus the [development environment record](../operations/development-environment.md).

## Repository audit findings

- All six requested event schemas parse as JSON and each event-specific schema has a relative `$ref` to the common envelope.
- The common contract requires schema version, UUID event ID, event type, timestamp, endpoint identity/platform, source name, and event-specific schemas require their payload object.
- The backend now checks Draft 2020-12 schemas and date-time/UUID formats. Full runtime validation could not be executed because `jsonschema` is not installed locally.
- Unknown top-level envelope properties are allowed; endpoint/source subobjects and event-specific payload objects reject unknown properties.
- The current accepted event schema version is exactly `1.0.0`; unsupported versions fail. Version compatibility changes require explicit tests and schema support.
- No hand-maintained Pydantic event models were added because they would duplicate the authoritative JSON Schema contract. Pydantic remains in settings/configuration. No ingestion route currently invokes the validator because event ingestion is still a later implementation task.
- Database models and the initial Alembic migration were source-reviewed for field, key, foreign-key, JSONB, and index consistency. No migration ran and no PostgreSQL data was touched.
- Health readiness returns a generic unavailable result and does not expose a DSN or connection exception.
- Frontend package/configuration is a foundation route and status page; it displays no fabricated endpoint, detection, or alert metrics.
- Remaining zero-byte placeholders are deferred: legacy/shared/Linux agent modules, future detections/identity/ingest/response/telemetry modules, memory evidence code, example configs, Linux eBPF source, API schemas, and `LICENSE`. They were not deleted or represented as implemented.
- The schema loader currently targets the repository checkout. A distributable backend package must include the canonical schemas as package data or configure their installed location; it must not maintain a separately edited copy.

## Environment

- Python 3.12.6; pip 26.2.1.
- Node.js 24.18.0; npm 11.16.0.
- Git 2.55.0; checkout is on `main` tracking `origin/main`.
- VS Code CLI was found and reported 1.151.1, with a nonfatal Crashpad access-denied diagnostic.
- CMake, `cl.exe`, `vswhere.exe`, Windows SDK registry root, and `psql` were not detected.
- Windows service `postgresql-x64-18` is running and localhost TCP 5432 is reachable. SQL version/authentication were not queried because `psql` is unavailable and no application DSN was configured.
- Python backend and npm frontend dependencies are not installed. No Python or npm lockfile is present. Kali was not inspected.

See `docs/operations/development-environment.md` for installation guidance and commands. Nothing was installed and no system configuration was changed.

## Files created

- `agents/windows/native/include/event_contract.hpp`
- `agents/windows/native/src/event_contract.cpp`
- `agents/windows/native/tests/event_contract_tests.cpp`
- `docs/architecture/event-contract.md`
- `docs/architecture/phase-1.5-validation-report.md`
- `docs/operations/development-environment.md`
- 29 JSON fixtures under `schemas/events/fixtures/valid/` and `schemas/events/fixtures/invalid/`

## Files modified

- `.gitignore` — explicit native CMake output exclusions while keeping source under kernel `build/` trackable.
- `agents/windows/native/CMakeLists.txt`, `agents/windows/native/tests/CMakeLists.txt`, `agents/windows/native/README.md` — contract library and CTest target.
- `backend/app/ingest/validator.py`, `backend/pyproject.toml`, `backend/tests/test_event_schemas.py` — authoritative schema validation and test dependency/runtime requirements.
- `docs/decisions/0002-event-schema.md` — runtime dependency rationale.

All other existing files, including the six schemas themselves and unrelated legacy scaffold files, were preserved.

## Test results

| Check | Result | Detail |
|---|---|---|
| Python syntax | **PASSED** | AST parsed 81 Python files. |
| Python dependency manifest | **PASSED** | Four `pyproject.toml` files parsed as TOML. |
| Event/fixture JSON syntax | **PASSED** | 35 event-schema and fixture JSON documents parsed. |
| Local reference path check | **PASSED** | Five common-schema references found; zero missing targets. This is a file-path check, not a runtime validator execution. |
| Frontend and VS Code JSON configs | **PASSED** | Package, TypeScript, and VS Code JSON parsed. |
| `git diff --check` | **PASSED** | No whitespace errors reported. |
| Git ignore behavior | **PASSED** | `.env`, node_modules, CMake output paths, and memory capture paths matched ignore rules; a source path under `kernel/windows/build/` remained trackable. |
| Tracked secret/artifact review | **PASSED** | No tracked private-key/AWS/GitHub-token patterns, `.env`, or endpoint/memory artifact files found. The scan is pattern-based, not a general secret certification. |
| Python JSON Schema tests | **BLOCKED** | Pytest collection fails because `jsonschema` is absent; FastAPI is also absent for the backend health test. Dependencies were not installed. |
| Positive/negative fixture execution | **BLOCKED** | Tests exist, but depend on the unavailable `jsonschema` package. |
| CMake configure/C++ compile/CTest | **BLOCKED** | CMake and MSVC/Windows SDK are unavailable. MinGW was not used as a substitute. |
| Frontend typecheck/tests/build | **BLOCKED** | `tsc`, `vitest`, and Vite dependencies are not installed; no npm install was run. |
| GitHub workflow YAML parse | **NOT RUN** | No YAML parser is available locally. |
| PostgreSQL migration/readiness integration | **NOT RUN** | Service/port are available, but no DSN/client test was run and no DB was modified. |

Pytest also reported access denied while attempting to write its cache directory; the missing packages were the collection blockers.

## Security and Git hygiene

- No `.env`, memory dump, or forensic evidence file was found in the workspace.
- `.gitignore` excludes local env files, Python/Node caches, CMake outputs, binary build artifacts, memory dumps, and evidence directories.
- No tracked secret-shaped patterns were found by the targeted scan. No real endpoint telemetry was found among tracked artifact filenames; all new fixtures are synthetic.
- No commit, push, force-push, remote change, database write, dependency install, or history change occurred.
- The working tree now contains only the Phase 1.5 modifications listed above; changes remain uncommitted.

## Remaining blockers and next action

The acceptance criteria requiring successful Python fixture tests and C++ conformance execution are not met yet. The immediate next action is to approve installation of the declared backend and frontend development dependencies so the Python tests, frontend typecheck, tests, and build can run. Native C++ validation additionally requires the approved MSVC/Windows SDK/CMake toolchain. Do not start Phase 2 until these checks are run and results recorded.
