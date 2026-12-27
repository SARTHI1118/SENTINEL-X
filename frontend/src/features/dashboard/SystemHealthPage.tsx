import { useResource, type Resource } from "../../app/useResource";
import { getLiveness, getReadiness } from "./api";
import { PageHeading } from "./Shared";
import type { HealthResponse } from "../../types/api";

function HealthCard({ title, description, resource, database = false }: { title: string; description: string; resource: Resource<HealthResponse>; database?: boolean }) {
  const isUp = resource.state === "ready" && (database ? resource.value.status === "ready" : resource.value.status === "alive");
  return <article className="health-card"><div className="health-card-title"><span className={`health-indicator ${isUp ? "is-up" : "is-down"}`} /><div><h2>{title}</h2><p>{description}</p></div></div>
    {resource.state === "loading" && <p className="health-result" role="status">Checking…</p>}
    {resource.state === "error" && <div className="health-error" role="alert"><strong>Unavailable</strong><span>{resource.message}</span></div>}
    {resource.state === "ready" && <div className={`health-result ${isUp ? "health-good" : "health-bad"}`}><strong>{resource.value.status.replace("_", " ")}</strong>{database && <span>Database: {resource.value.database ?? "not reported"}</span>}</div>}
  </article>;
}

export function SystemHealthPage() {
  const live = useResource(getLiveness);
  const ready = useResource(getReadiness);
  return <><PageHeading eyebrow="PLATFORM / SYSTEM HEALTH" title="System health" description="Live process liveness and database-backed readiness from the backend." />
    <div className="health-grid"><HealthCard title="Liveness" description="Can the backend process respond to requests?" resource={live} /><HealthCard title="Readiness" description="Is the backend ready, including its database check?" resource={ready} database /></div>
    <p className="health-footnote">Each check calls its own backend route. An unavailable result means the request failed or returned an invalid response; no sample value is substituted.</p>
  </>;
}
