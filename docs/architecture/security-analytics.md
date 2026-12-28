# Security analytics

## Boundary and route

`GET /api/v1/analytics` is read-only and available only when `SENTINEL_ENVIRONMENT=development`. It aggregates the same deterministic fixtures returned by the endpoint and event routes. The response is labeled `data_mode: "synthetic"`; no production records, database queries, threat verdicts, or response actions are involved.

Optional query filters are combined: `event_type` (the event schema enum), `severity` (`informational`, `low`, `medium`, `high`, `critical`, or the filter-only value `not_defined`), `endpoint_id` (UUID), and inclusive RFC 3339 `start`/`end`. Naive datetimes are interpreted as UTC. Invalid enums/UUIDs and `start > end` return 422. The route returns aggregate data only and accepts no pagination or arbitrary query expressions because its source is the bounded local fixture set.

Response shape:

```json
{
  "data_mode": "synthetic",
  "registered_sample_endpoints": 3,
  "total_events": 4,
  "severity_distribution": [{"key": "medium", "label": "medium", "count": 1, "percentage": 25.0}],
  "event_type_distribution": [{"key": "process", "label": "process", "count": 1, "percentage": 25.0}],
  "endpoint_distribution": [{"key": "<endpoint UUID>", "label": "lab-windows-01", "count": 2, "percentage": 50.0}],
  "timeline": [{"timestamp": "2026-12-27T09:00:00Z", "count": 3}],
  "time_bucket_seconds": 3600,
  "untimed_events": 0
}
```

The arrays above are abbreviated examples. The actual response includes every schema severity value, including zero-count values, plus a `not_defined` severity bucket. Event type and endpoint distributions include observed categories only. The frontend uses one analytics response for every metric and chart, so all event aggregates share the exact filter set.

## Metric definitions

- **Registered sample endpoints:** count of endpoint fixture registration records. This number is independent of event filters and never means active or connected endpoints.
- **Events in filter:** number of source fixture events matching all active filters.
- **Severity distribution:** count and percentage of matching events for each schema-supported severity. Missing severity is kept in `not_defined`, which is a filter/UI category rather than a new schema severity. Counts sum to `total_events`; percentages use `total_events` as denominator and are rounded to two decimals.
- **Event type distribution:** matching source event count by schema event type, divided by `total_events`, sorted by descending count then type.
- **Events by endpoint:** matching source event count by endpoint UUID/hostname, divided by `total_events`, sorted by descending count then hostname. Endpoints with no matching events are omitted.
- **Event activity:** timestamped matching events grouped into UTC epoch-aligned buckets. Interval is hourly for a data span up to 24 hours, six-hourly up to 7 days, daily up to 60 days, and weekly beyond that. Only buckets containing events are returned; no zero buckets are generated and no values are interpolated. Invalid or absent timestamps remain in other metrics and increment `untimed_events`, but are omitted from this chart.

The fixture set currently has four events and three registration records. One synthetic detection event has `medium` severity from its existing schema payload; the other three fixtures have no severity. These are examples, not measured endpoint activity or actual analytic detections.

## Frontend

The `/analytics` route is implemented by `SecurityAnalyticsPage.tsx`. Its URL-backed time, event type, severity, and endpoint filters are sent together in one aggregate request. Reset clears all filters. `AnalyticsCharts.tsx` renders an SVG activity trend and accessible linked distribution bars. Chart links open `/events` with the selected category and the other active filters preserved. The endpoint filter uses the existing bounded endpoint list API. No chart dependency was added.

All event data remains synthetic. Chart payloads are aggregate values, and event navigation continues to use the existing JSON-safe, sensitive-field-redacted event routes. SVG titles, labels, semantic sections, and readable text counts provide screen-reader context; the grid collapses to one column on narrower screens.

## Verification

Run `pytest` and `ruff check .` from `backend`, then `npm test`, `npm run typecheck`, and `npm run build` from `frontend`. Dashboard routes and analytics remain hidden outside the development environment.
