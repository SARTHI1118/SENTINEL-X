import { useResource } from "../../app/useResource";
import { getEndpoints } from "./api";
import { formatDate, PageHeading, ResourceState, SyntheticTag } from "./Shared";

export function EndpointsPage() {
  const endpoints = useResource(getEndpoints);
  return <><PageHeading eyebrow="INVENTORY / ENDPOINTS" title="Endpoints" description="Sample endpoint identities and available platform metadata." actions={<SyntheticTag />} />
    <section className="panel"><ResourceState resource={endpoints} emptyMessage="No sample endpoints are available.">{(data) => <><div className="table-scroll"><table><thead><tr><th>HOSTNAME</th><th>PLATFORM</th><th>AGENT ID</th><th>LAST SEEN (SAMPLE)</th></tr></thead><tbody>{data.items.map((endpoint) => <tr key={endpoint.id}><td><strong>{endpoint.hostname}</strong><small className="mono">{endpoint.id}</small></td><td><span className="platform-icon">{endpoint.platform === "Windows" ? "W" : "L"}</span>{endpoint.platform}<small>{endpoint.platform_version}</small></td><td className="mono">{endpoint.agent_id}</td><td>{formatDate(endpoint.last_seen_at)}</td></tr>)}</tbody></table></div><p className="table-note">{data.items.length} synthetic sample endpoints</p></>}</ResourceState></section>
  </>;
}
