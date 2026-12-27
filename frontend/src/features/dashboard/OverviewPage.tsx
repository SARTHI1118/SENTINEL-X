import { Link } from "react-router-dom";
import { useResource } from "../../app/useResource";
import { getEndpoints, getEvents, getLiveness, getReadiness } from "./api";
import { formatDate, PageHeading, ResourceState, SyntheticTag } from "./Shared";

export function OverviewPage() {
  const endpoints = useResource(getEndpoints);
  const events = useResource(getEvents);
  const live = useResource(getLiveness);
  const ready = useResource(getReadiness);
  const endpointItems = endpoints.state === "ready" ? endpoints.value.items : [];
  const eventItems = events.state === "ready" ? events.value.items : [];
  return <>
    <PageHeading eyebrow="OPERATIONS / OVERVIEW" title="Overview" description="A clear view of the development environment and its sample activity." actions={<SyntheticTag />} />
    <section className="metrics-grid" aria-label="Dashboard summary">
      <article className="metric-card"><span className="metric-label">SAMPLE ENDPOINTS</span><strong>{endpoints.state === "ready" ? endpointItems.length : "—"}</strong><span className="metric-foot">Development fixtures</span><Link to="/endpoints" aria-label="View endpoints">View endpoints <span aria-hidden="true">↗</span></Link></article>
      <article className="metric-card"><span className="metric-label">SAMPLE EVENTS</span><strong>{events.state === "ready" ? eventItems.length : "—"}</strong><span className="metric-foot">Development fixtures</span><Link to="/events" aria-label="View events">View events <span aria-hidden="true">↗</span></Link></article>
      <article className="metric-card health-metric"><span className="metric-label">BACKEND LIVENESS</span><strong className={live.state === "ready" ? "health-value" : "health-muted"}>{live.state === "loading" ? "Checking…" : live.state === "ready" ? live.value.status : "Unavailable"}</strong><span className="metric-foot">Process health check</span></article>
      <article className="metric-card health-metric"><span className="metric-label">BACKEND READINESS</span><strong className={ready.state === "ready" && ready.value.status === "ready" ? "health-value" : "health-muted"}>{ready.state === "loading" ? "Checking…" : ready.state === "ready" ? ready.value.status.replace("_", " ") : "Unavailable"}</strong><span className="metric-foot">Includes database check</span></article>
    </section>
    {(endpoints.state === "error" || events.state === "error") && <div className="notice notice-error compact" role="alert">{endpoints.state === "error" && <span>Endpoints: {endpoints.message}. </span>}{events.state === "error" && <span>Events: {events.message}</span>}</div>}
    <section className="panel activity-panel"><div className="panel-heading"><div><p className="eyebrow">SAMPLE DATA</p><h2>Recent activity</h2></div><Link className="text-link" to="/events">All events <span aria-hidden="true">→</span></Link></div>
      <ResourceState resource={events} emptyMessage="No sample events are available.">{(data) => <div className="activity-list">{data.items.map((event) => <Link className="activity-row" to={`/events/${event.id}`} key={event.id}><span className="event-symbol" aria-hidden="true">{event.event_type.slice(0, 1).toUpperCase()}</span><span className="activity-copy"><strong>{event.summary}</strong><span>{event.endpoint_hostname} <span className="separator">·</span> {event.event_type}</span></span><time dateTime={event.timestamp}>{formatDate(event.timestamp)}</time><span className="row-arrow" aria-hidden="true">↗</span></Link>)}</div>}</ResourceState>
    </section>
  </>;
}
