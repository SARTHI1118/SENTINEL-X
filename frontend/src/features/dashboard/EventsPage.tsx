import { useCallback, useEffect, useState } from "react";
import { Link, useSearchParams } from "react-router-dom";
import { useParams } from "react-router-dom";
import { useResource } from "../../app/useResource";
import type { Event, Page } from "../../types/api";
import { getEvent, getEvents } from "./api";
import { formatDate, PageHeading, ResourceState, SyntheticTag } from "./Shared";

function EventDetails({ id }: { id: string }) {
  const load = useCallback((signal: AbortSignal) => getEvent(id, signal), [id]);
  const event = useResource(load);
  return <section className="panel detail-panel"><ResourceState resource={event} emptyMessage="Event details are unavailable.">
    {(data) => <><Link className="back-link" to="/events">← All events</Link><span className="event-type-pill">{data.event_type}</span>
      <h2>{data.summary}</h2><p>{data.details}</p><dl>
        <div><dt>Timestamp</dt><dd>{formatDate(data.timestamp)}</dd></div><div><dt>Severity</dt><dd>{data.severity ?? "Not defined"}</dd></div>
        <div><dt>Endpoint</dt><dd><Link className="text-link" to={`/endpoints/${data.endpoint_id}`}>{data.endpoint_hostname}</Link></dd></div>
        <div><dt>Endpoint ID</dt><dd className="mono">{data.endpoint_id}</dd></div><div><dt>Event ID</dt><dd className="mono">{data.id}</dd></div>
      </dl><h3>Structured event fields</h3><pre className="event-payload">{JSON.stringify(data.payload, null, 2)}</pre><SyntheticTag />
    </>}
  </ResourceState></section>;
}

export function EventsPage() {
  const { eventId } = useParams();
  const [params, setParams] = useSearchParams();
  const q = params.get("q") ?? "";
  const eventType = params.get("event_type") ?? "";
  const severity = params.get("severity") ?? "";
  const endpointId = params.get("endpoint_id") ?? "";
  const start = params.get("start") ?? "";
  const end = params.get("end") ?? "";
  const page = Number(params.get("page") ?? "1");
  const [draft, setDraft] = useState({ q, eventType, severity, endpointId, start, end });
  useEffect(() => setDraft({ q, eventType, severity, endpointId, start, end }), [q, eventType, severity, endpointId, start, end]);
  const load = useCallback((signal: AbortSignal) => getEvents(signal, {
    q, event_type: eventType, severity, endpoint_id: endpointId,
    start: start ? `${start}T00:00:00Z` : undefined,
    end: end ? `${end}T23:59:59.999Z` : undefined,
    page, page_size: 10,
  }), [q, eventType, severity, endpointId, start, end, page]);
  const events = useResource(load);
  const clear = () => { setDraft({ q: "", eventType: "", severity: "", endpointId: "", start: "", end: "" }); setParams({}); };
  const setPage = (next: number) => setParams((current) => { current.set("page", String(next)); return current; });

  return <><PageHeading eyebrow="ACTIVITY / EVENTS" title="Events" description="Search and explore synthetic events and their endpoint references." actions={<SyntheticTag />} />
    {eventId ? <EventDetails id={eventId} /> : <section className="panel">
      <form className="filter-bar" onSubmit={(submit) => { submit.preventDefault(); const next: Record<string, string> = {};
        if (draft.q.trim()) next.q = draft.q.trim(); if (draft.eventType) next.event_type = draft.eventType;
        if (draft.severity) next.severity = draft.severity; if (draft.endpointId.trim()) next.endpoint_id = draft.endpointId.trim();
        if (draft.start) next.start = draft.start; if (draft.end) next.end = draft.end;
        setParams(next);
      }}>
        <label>Search event ID or type<input value={draft.q} maxLength={128} onChange={(change) => setDraft({ ...draft, q: change.target.value })} /></label>
        <label>Event type<select value={draft.eventType} onChange={(change) => setDraft({ ...draft, eventType: change.target.value })}><option value="">All types</option>{["process", "file", "network", "authentication", "detection"].map((type) => <option key={type}>{type}</option>)}</select></label>
        <label>Severity<select value={draft.severity} onChange={(change) => setDraft({ ...draft, severity: change.target.value })}><option value="">All severities</option>{["informational", "low", "medium", "high", "critical"].map((value) => <option key={value}>{value}</option>)}<option value="not_defined">Not defined</option></select></label>
        <label>Endpoint ID<input value={draft.endpointId} maxLength={36} onChange={(change) => setDraft({ ...draft, endpointId: change.target.value })} /></label>
        <label>From<input type="date" value={draft.start} onChange={(change) => setDraft({ ...draft, start: change.target.value })} /></label>
        <label>Through<input type="date" value={draft.end} onChange={(change) => setDraft({ ...draft, end: change.target.value })} /></label>
        <button type="submit">Apply filters</button><button type="button" onClick={clear}>Clear all filters</button>
      </form>
      <ResourceState resource={events} emptyMessage="No sample events match these filters.">{(data: Page<Event>) => <>
        <div className="event-list">{data.items.map((event) => <article className="event-row" key={event.id}>
          <span className="event-symbol" aria-hidden="true">{event.event_type.slice(0, 1).toUpperCase()}</span><div className="event-main">
            <div className="event-title"><h2><Link to={`/events/${event.id}`}>{event.summary}</Link></h2><span className="event-type-pill">{event.event_type}</span>{event.severity && <span className="event-type-pill">{event.severity}</span>}</div>
            <p><Link className="text-link" to={`/endpoints/${event.endpoint_id}`}>{event.endpoint_hostname}</Link> · {formatDate(event.timestamp)}</p><span className="mono event-id">{event.id}</span>
          </div><Link className="detail-link" to={`/events/${event.id}`}>Details ↗</Link>
        </article>)}</div>
        <div className="pagination"><span>Page {data.page} · {data.total} records</span><button disabled={data.page <= 1} onClick={() => setPage(data.page - 1)}>Previous</button><button disabled={data.page >= data.total_pages} onClick={() => setPage(data.page + 1)}>Next</button></div>
      </>}</ResourceState>
    </section>}
  </>;
}
