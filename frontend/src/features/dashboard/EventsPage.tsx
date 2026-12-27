import { Link, useParams } from "react-router-dom";
import { useResource } from "../../app/useResource";
import { getEvents } from "./api";
import { formatDate, PageHeading, ResourceState, SyntheticTag } from "./Shared";

export function EventsPage() {
  const events = useResource(getEvents);
  const { eventId } = useParams();
  const selected = events.state === "ready" ? events.value.items.find((event) => event.id === eventId) : undefined;
  return <><PageHeading eyebrow="ACTIVITY / EVENTS" title="Events" description="Review timestamped sample events and their endpoint references." actions={<SyntheticTag />} />
    {eventId && selected && <section className="panel detail-panel"><Link className="back-link" to="/events">← All events</Link><span className="event-type-pill">{selected.event_type}</span><h2>{selected.summary}</h2><p>{selected.details}</p><dl><div><dt>Timestamp</dt><dd>{formatDate(selected.timestamp)}</dd></div><div><dt>Endpoint</dt><dd>{selected.endpoint_hostname}</dd></div><div><dt>Endpoint ID</dt><dd className="mono">{selected.endpoint_id}</dd></div><div><dt>Event ID</dt><dd className="mono">{selected.id}</dd></div></dl><SyntheticTag /></section>}
    {eventId && events.state === "ready" && !selected && <div className="notice" role="status">This sample event could not be found. <Link to="/events">Return to events</Link>.</div>}
    {!eventId && <section className="panel"><ResourceState resource={events} emptyMessage="No sample events are available.">{(data) => <div className="event-list">{data.items.map((event) => <article className="event-row" key={event.id}><span className="event-symbol" aria-hidden="true">{event.event_type.slice(0, 1).toUpperCase()}</span><div className="event-main"><div className="event-title"><h2><Link to={`/events/${event.id}`}>{event.summary}</Link></h2><span className="event-type-pill">{event.event_type}</span></div><p>{event.endpoint_hostname} <span className="separator">·</span> {formatDate(event.timestamp)}</p><span className="mono event-id">{event.id}</span></div><Link className="detail-link" to={`/events/${event.id}`}>Details <span aria-hidden="true">↗</span></Link></article>)}</div>}</ResourceState></section>}
  </>;
}
