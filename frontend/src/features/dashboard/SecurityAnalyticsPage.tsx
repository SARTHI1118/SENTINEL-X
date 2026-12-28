import { useCallback, useEffect, useState } from "react";
import { useSearchParams } from "react-router-dom";
import { useResource } from "../../app/useResource";
import type { CountMetric } from "../../types/api";
import { getAnalytics, getEndpoints } from "./api";
import { ActivityChart, DistributionChart } from "./AnalyticsCharts";
import { PageHeading, ResourceState, SyntheticTag } from "./Shared";

function intervalLabel(seconds: number) {
  if (seconds < 86400) return `${seconds / 3600}-hour`;
  if (seconds < 604800) return "Daily";
  return "Weekly";
}

export function SecurityAnalyticsPage() {
  const [params, setParams] = useSearchParams();
  const eventType = params.get("event_type") ?? "";
  const severity = params.get("severity") ?? "";
  const endpointId = params.get("endpoint_id") ?? "";
  const start = params.get("start") ?? "";
  const end = params.get("end") ?? "";
  const [draft, setDraft] = useState({
    eventType,
    severity,
    endpointId,
    start: start.slice(0, 10),
    end: end.slice(0, 10),
  });
  useEffect(() => setDraft({ eventType, severity, endpointId, start: start.slice(0, 10), end: end.slice(0, 10) }), [eventType, severity, endpointId, start, end]);

  const loadAnalytics = useCallback((signal: AbortSignal) => getAnalytics(signal, {
    event_type: eventType || undefined,
    severity: severity || undefined,
    endpoint_id: endpointId || undefined,
    start: start || undefined,
    end: end || undefined,
  }), [eventType, severity, endpointId, start, end]);
  const analytics = useResource(loadAnalytics);
  const loadEndpoints = useCallback((signal: AbortSignal) => getEndpoints(signal, { page_size: 100 }), []);
  const endpoints = useResource(loadEndpoints);

  const eventLink = (dimension: "event_type" | "severity" | "endpoint_id", row: CountMetric) => {
    const next = new URLSearchParams();
    for (const key of ["start", "end", "event_type", "severity", "endpoint_id"]) {
      const value = params.get(key);
      if (value && key !== dimension) next.set(key, value);
    }
    if (row.key !== "not_defined" || dimension === "severity") next.set(dimension, row.key);
    return `/events${next.size ? `?${next.toString()}` : ""}`;
  };
  const clearFilters = () => {
    setDraft({ eventType: "", severity: "", endpointId: "", start: "", end: "" });
    setParams({});
  };

  return <>
    <PageHeading eyebrow="ANALYTICS / SECURITY" title="Security analytics" description="Counts and event activity calculated from the development fixture dataset." actions={<SyntheticTag />} />
    <form className="filter-bar analytics-filters" onSubmit={(submit) => {
      submit.preventDefault();
      const next: Record<string, string> = {};
      if (draft.eventType) next.event_type = draft.eventType;
      if (draft.severity) next.severity = draft.severity;
      if (draft.endpointId) next.endpoint_id = draft.endpointId;
      if (draft.start) next.start = `${draft.start}T00:00:00Z`;
      if (draft.end) next.end = `${draft.end}T23:59:59.999Z`;
      setParams(next);
    }}>
      <label>From (UTC)<input type="date" value={draft.start} onChange={(change) => setDraft({ ...draft, start: change.target.value })} /></label>
      <label>Through (UTC)<input type="date" value={draft.end} onChange={(change) => setDraft({ ...draft, end: change.target.value })} /></label>
      <label>Event type<select value={draft.eventType} onChange={(change) => setDraft({ ...draft, eventType: change.target.value })}>
        <option value="">All types</option>{["process", "file", "network", "authentication", "detection"].map((type) => <option key={type}>{type}</option>)}
      </select></label>
      <label>Severity<select value={draft.severity} onChange={(change) => setDraft({ ...draft, severity: change.target.value })}>
        <option value="">All severities</option>{["informational", "low", "medium", "high", "critical"].map((value) => <option key={value}>{value}</option>)}<option value="not_defined">Not defined</option>
      </select></label>
      <label>Endpoint<select value={draft.endpointId} disabled={endpoints.state !== "ready"} onChange={(change) => setDraft({ ...draft, endpointId: change.target.value })}>
        <option value="">All registered sample endpoints</option>
        {endpoints.state === "ready" && endpoints.value.items.map((endpoint) => <option key={endpoint.id} value={endpoint.id}>{endpoint.hostname}</option>)}
      </select></label>
      <button type="submit">Apply filters</button><button type="button" onClick={clearFilters}>Clear all filters</button>
    </form>
    {endpoints.state === "error" && <div className="notice notice-error compact" role="alert">Could not load endpoint filter options: {endpoints.message}</div>}

    <ResourceState resource={analytics} emptyMessage="No synthetic analytics data is available.">{(data) => <>
      <section className="metrics-grid analytics-metrics" aria-label="Security analytics summary">
        <article className="metric-card"><span className="metric-label">REGISTERED SAMPLE ENDPOINTS</span><strong>{data.registered_sample_endpoints}</strong><span className="metric-foot">Registration records; connectivity is unknown</span></article>
        <article className="metric-card"><span className="metric-label">EVENTS IN FILTER</span><strong>{data.total_events}</strong><span className="metric-foot">Ordinary event count</span></article>
      </section>
      <div className="analytics-grid">
        <ActivityChart points={data.timeline} interval={intervalLabel(data.time_bucket_seconds)} />
        <DistributionChart title="Severity distribution" rows={data.total_events ? data.severity_distribution : []} emptyMessage="No events match these filters." linkFor={(row) => eventLink("severity", row)} />
        <DistributionChart title="Event types · most frequent first" rows={data.event_type_distribution} emptyMessage="No event types match these filters." linkFor={(row) => eventLink("event_type", row)} />
        <DistributionChart title="Events by endpoint" rows={data.endpoint_distribution} emptyMessage="No endpoints have matching events." linkFor={(row) => eventLink("endpoint_id", row)} />
      </div>
      {data.untimed_events > 0 && <p className="analytics-note" role="status">{data.untimed_events} event(s) have missing or invalid timestamps and are omitted from the time chart. They remain included in the event, type, severity, and endpoint counts.</p>}
    </>}</ResourceState>
  </>;
}
