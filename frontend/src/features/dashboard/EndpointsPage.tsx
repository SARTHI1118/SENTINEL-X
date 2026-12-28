import { useCallback, useEffect, useState } from "react";
import { Link, useParams, useSearchParams } from "react-router-dom";
import { useResource } from "../../app/useResource";
import type { Endpoint, Page } from "../../types/api";
import { getEndpoint, getEndpointEvents, getEndpoints } from "./api";
import { formatDate, PageHeading, ResourceState, SyntheticTag } from "./Shared";

function EndpointDetails({ id }: { id: string }) {
  const load = useCallback(async (signal: AbortSignal) => {
    const [endpoint, events] = await Promise.all([getEndpoint(id, signal), getEndpointEvents(id, signal)]);
    return { endpoint, events };
  }, [id]);
  const resource = useResource(load);
  return <section className="panel detail-panel"><ResourceState resource={resource} emptyMessage="Endpoint details are unavailable.">
    {(data) => <>
      <Link className="back-link" to="/endpoints">← All endpoints</Link>
      <h2>{data.endpoint.hostname}</h2><p className="mono">{data.endpoint.id}</p>
      <dl>{[
        ["Status", "Registered sample record (connectivity is unknown)"], ["Agent ID", data.endpoint.agent_id],
        ["Agent version", data.endpoint.agent_version], ["Platform", data.endpoint.platform],
        ["Platform version", data.endpoint.platform_version], ["Registered", data.endpoint.registered_at ? formatDate(data.endpoint.registered_at) : null],
        ["Last seen", data.endpoint.last_seen_at ? formatDate(data.endpoint.last_seen_at) : null],
      ].map(([label, value]) => <div key={label}><dt>{label}</dt><dd>{value || "Unavailable"}</dd></div>)}</dl>
      <h3>Associated events <small>({data.events.total})</small></h3>
      {data.events.items.length ? data.events.items.map((event) => <p key={event.id}><Link className="text-link" to={`/events/${event.id}`}>{event.summary}</Link> · {formatDate(event.timestamp)}</p>) : <p>No associated sample events.</p>}
    </>}
  </ResourceState></section>;
}

export function EndpointsPage() {
  const { endpointId } = useParams();
  const [params, setParams] = useSearchParams();
  const query = params.get("q") ?? "";
  const page = Number(params.get("page") ?? "1");
  const [draft, setDraft] = useState(query);
  useEffect(() => setDraft(query), [query]);
  const load = useCallback((signal: AbortSignal) => getEndpoints(signal, { q: query, page, page_size: 10 }), [query, page]);
  const endpoints = useResource(load);
  const setPage = (next: number) => setParams((current) => { current.set("page", String(next)); return current; });
  const clear = () => { setDraft(""); setParams({}); };

  return <><PageHeading eyebrow="INVENTORY / ENDPOINTS" title="Endpoints" description="Browse registered sample identities and available platform metadata." actions={<SyntheticTag />} />
    {endpointId ? <EndpointDetails id={endpointId} /> : <section className="panel">
      <form className="filter-bar" onSubmit={(event) => { event.preventDefault(); setParams(draft.trim() ? { q: draft.trim() } : {}); }}>
        <label>Search endpoint ID or hostname<input value={draft} onChange={(event) => setDraft(event.target.value)} maxLength={128} /></label>
        <button type="submit">Search</button><button type="button" onClick={clear}>Clear filters</button>
      </form>
      <ResourceState resource={endpoints} emptyMessage="No sample endpoints match these filters.">{(data: Page<Endpoint>) => <>
        <div className="table-scroll"><table><thead><tr><th>HOSTNAME / ENDPOINT ID</th><th>PLATFORM</th><th>AGENT</th><th>STATUS</th><th>LAST SEEN</th></tr></thead><tbody>{data.items.map((endpoint) => <tr key={endpoint.id}>
          <td><strong><Link className="text-link" to={`/endpoints/${endpoint.id}`}>{endpoint.hostname}</Link></strong><small className="mono">{endpoint.id}</small></td>
          <td>{endpoint.platform ?? "Unavailable"}<small>{endpoint.platform_version ?? "Platform version unavailable"}</small></td>
          <td>{endpoint.agent_id ?? "Unavailable"}<small>Version: {endpoint.agent_version ?? "Unavailable"}</small></td>
          <td>Registered sample</td><td>{endpoint.last_seen_at ? formatDate(endpoint.last_seen_at) : "Unavailable"}</td>
        </tr>)}</tbody></table></div>
        <div className="pagination"><span>Page {data.page} · {data.total} records</span><button disabled={data.page <= 1} onClick={() => setPage(data.page - 1)}>Previous</button><button disabled={data.page >= data.total_pages} onClick={() => setPage(data.page + 1)}>Next</button></div>
      </>}</ResourceState>
    </section>}
  </>;
}
