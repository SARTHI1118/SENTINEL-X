import type { ReactNode } from "react";
import type { Resource } from "../../app/useResource";

export function PageHeading({ eyebrow, title, description, actions }: { eyebrow: string; title: string; description: string; actions?: ReactNode }) {
  return <div className="page-heading"><div><p className="eyebrow">{eyebrow}</p><h1>{title}</h1><p className="page-description">{description}</p></div>{actions}</div>;
}

export function ResourceState<T>({ resource, children, emptyMessage }: { resource: Resource<T>; children: (value: T) => ReactNode; emptyMessage?: string }) {
  if (resource.state === "loading") return <div className="notice" role="status"><span className="spinner" /> Loading dashboard data…</div>;
  if (resource.state === "error") return <div className="notice notice-error" role="alert"><strong>Could not load data</strong><span>{resource.message}</span></div>;
  if (typeof resource.value === "object" && resource.value !== null && "items" in resource.value) {
    const items = (resource.value as { items: unknown }).items;
    if (Array.isArray(items) && items.length === 0) return <div className="notice" role="status">{emptyMessage ?? "No data is available."}</div>;
  }
  return children(resource.value);
}

export function SyntheticTag() { return <span className="synthetic-tag">SYNTHETIC SAMPLE</span>; }

export function formatDate(value: string) {
  const date = new Date(value);
  return Number.isNaN(date.getTime()) ? "Unknown time" : new Intl.DateTimeFormat("en", { dateStyle: "medium", timeStyle: "short", timeZone: "UTC" }).format(date) + " UTC";
}
