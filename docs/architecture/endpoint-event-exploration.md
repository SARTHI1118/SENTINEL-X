# Endpoint and event exploration

## Routes

These routes are development-only and return 404 unless `SENTINEL_ENVIRONMENT=development`. They read the deterministic fixtures in `backend/app/dashboard/data.py`; they do not query PostgreSQL and do not represent enrolled endpoints or collected telemetry. Every list response includes `data_mode: "synthetic"`.

| Method and route | Behavior |
|---|---|
| `GET /api/v1/endpoints` | Endpoint page; `q` matches endpoint ID or hostname. |
| `GET /api/v1/endpoints/{endpoint_id}` | Endpoint metadata. Unknown UUIDs return 404; malformed UUIDs return 422. |
| `GET /api/v1/endpoints/{endpoint_id}/events` | Events associated with that endpoint, with the event page response shape. |
| `GET /api/v1/events` | Event page with combined `q`, `event_type`, `severity`, `endpoint_id`, `start`, and `end` filters. `q` matches event ID or event type. |
| `GET /api/v1/events/{event_id}` | Event fields and structured payload. Unknown UUIDs return 404; malformed UUIDs return 422. |

Both list routes accept `page` (minimum 1, default 1) and `page_size` (1–100, default 20). Responses include `items`, `page`, `page_size`, `total`, and `total_pages`; out-of-range positive pages return an empty `items` array. Event timestamps are compared as timezone-aware instants. `start` and `end` are inclusive, and the UI sends UTC day boundaries for date inputs. `start > end` is rejected. Event type and severity filters use values defined by the existing event schemas. `not_defined` is a filter-only category for events whose schema payload has no severity; it does not add a severity level to the event contract.

Endpoint fields follow the existing endpoint model: ID, agent ID, hostname, platform, platform version, registration time, and last-seen time. The schema/model do not currently provide an agent version, so that field is `null` and the UI shows “Unavailable”. The fixture status `registered` only means a synthetic registration record exists; it does not imply the agent is online. Missing timestamps and metadata remain null in the API and render as unavailable.

Event pages expose the fixture event ID, timestamp, event type, optional severity, endpoint identity, summary, details, and a structured JSON envelope with event-specific fields. Synthetic envelopes are checked against the authoritative event schemas in tests. Severity is shown only when present in the schema payload (the detection fixture). Payloads are returned as JSON data with credential-like keys redacted recursively and rendered by React as text, never interpreted as HTML. The synthetic fixtures contain no production endpoint data.

## Frontend behavior

- `/endpoints` submits an ID/hostname query and `/endpoints/:endpointId` shows metadata and its events.
- `/events` applies text, type, severity, endpoint ID, and date filters together. `/events/:eventId` shows the event and structured JSON.
- Query values and page are represented in the URL. Changing pages keeps the active filters. Clear actions reset filters and return to the first page.
- Search/filter work is performed by the bounded backend routes; the browser does not fetch an unbounded event collection.
- Empty, loading, request-error, and missing-detail states are shown explicitly.

## Development and verification

Run the backend from `backend` with `SENTINEL_ENVIRONMENT=development` and `uvicorn app.main:app --reload`. Run the frontend from `frontend` with `npm run dev`. Backend checks: `pytest` and `ruff check .`. Frontend checks: `npm run typecheck`, `npm test`, and `npm run build`. The endpoints and events routes do not require the database; readiness remains a separate PostgreSQL health check. See component READMEs for environment configuration.
