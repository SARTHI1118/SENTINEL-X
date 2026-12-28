export interface HealthResponse {
  status: "alive" | "ready" | "not_ready";
  database?: "available" | "unavailable";
}

export interface Endpoint {
  id: string;
  agent_id: string | null;
  hostname: string;
  platform: string | null;
  platform_version: string | null;
  agent_version: string | null;
  registered_at: string | null;
  last_seen_at: string | null;
  status: "registered";
}

export interface Event {
  id: string;
  timestamp: string;
  event_type: string;
  severity: string | null;
  endpoint_id: string;
  endpoint_hostname: string;
  summary: string;
  details: string;
  payload: Record<string, unknown>;
}

export interface Page<T> {
  data_mode: "synthetic";
  items: T[];
  page: number;
  page_size: number;
  total: number;
  total_pages: number;
}

export interface CountMetric {
  key: string;
  label: string;
  count: number;
  percentage: number;
}

export interface AnalyticsResponse {
  data_mode: "synthetic";
  registered_sample_endpoints: number;
  total_events: number;
  severity_distribution: CountMetric[];
  event_type_distribution: CountMetric[];
  endpoint_distribution: CountMetric[];
  timeline: { timestamp: string; count: number }[];
  time_bucket_seconds: number;
  untimed_events: number;
}

export function isHealthResponse(value: unknown): value is HealthResponse {
  if (typeof value !== "object" || value === null || !("status" in value)) return false;
  const response = value as Record<string, unknown>;
  return ["alive", "ready", "not_ready"].includes(String(response.status)) &&
    (response.database === undefined || ["available", "unavailable"].includes(String(response.database)));
}

export function isPage<T>(value: unknown, isItem: (item: unknown) => item is T): value is Page<T> {
  if (typeof value !== "object" || value === null) return false;
  const response = value as Record<string, unknown>;
  return response.data_mode === "synthetic" && Array.isArray(response.items) &&
    response.items.every(isItem) && ["page", "page_size", "total", "total_pages"]
      .every((key) => Number.isInteger(response[key]) && Number(response[key]) >= 0);
}

export function isEndpoint(value: unknown): value is Endpoint {
  if (typeof value !== "object" || value === null) return false;
  const item = value as Record<string, unknown>;
  return typeof item.id === "string" && typeof item.hostname === "string" && item.status === "registered" &&
    ["agent_id", "platform", "platform_version", "agent_version", "registered_at", "last_seen_at"]
      .every((key) => item[key] === null || typeof item[key] === "string");
}

export function isEvent(value: unknown): value is Event {
  if (typeof value !== "object" || value === null) return false;
  const item = value as Record<string, unknown>;
  return ["id", "timestamp", "event_type", "endpoint_id", "endpoint_hostname", "summary", "details"]
    .every((key) => typeof item[key] === "string") &&
    (item.severity === null || typeof item.severity === "string") &&
    typeof item.payload === "object" && item.payload !== null && !Array.isArray(item.payload);
}

export function isAnalyticsResponse(value: unknown): value is AnalyticsResponse {
  if (typeof value !== "object" || value === null) return false;
  const item = value as Record<string, unknown>;
  const validMetrics = (metrics: unknown) => Array.isArray(metrics) && metrics.every((metric) => {
    if (typeof metric !== "object" || metric === null) return false;
    const row = metric as Record<string, unknown>;
    return typeof row.key === "string" && typeof row.label === "string" &&
      Number.isInteger(row.count) && Number(row.count) >= 0 &&
      typeof row.percentage === "number" && row.percentage >= 0 && row.percentage <= 100;
  });
  const metricsReconcile = (metrics: unknown) => Array.isArray(metrics) &&
    metrics.reduce((sum: number, metric) => sum + Number((metric as Record<string, unknown>).count), 0) === Number(item.total_events);
  const timelineReconciles = Array.isArray(item.timeline) &&
    item.timeline.reduce((sum: number, point) => sum + Number((point as Record<string, unknown>).count), 0) + Number(item.untimed_events) === Number(item.total_events);
  return item.data_mode === "synthetic" && Number.isInteger(item.registered_sample_endpoints) &&
    Number(item.registered_sample_endpoints) >= 0 && Number.isInteger(item.total_events) &&
    Number(item.total_events) >= 0 && Number.isInteger(item.time_bucket_seconds) &&
    Number(item.time_bucket_seconds) > 0 && Number.isInteger(item.untimed_events) &&
    Number(item.untimed_events) >= 0 && validMetrics(item.severity_distribution) &&
    validMetrics(item.event_type_distribution) && validMetrics(item.endpoint_distribution) &&
    metricsReconcile(item.severity_distribution) && metricsReconcile(item.event_type_distribution) &&
    metricsReconcile(item.endpoint_distribution) && timelineReconciles &&
    Array.isArray(item.timeline) && item.timeline.every((point) => typeof point === "object" && point !== null &&
      typeof (point as Record<string, unknown>).timestamp === "string" &&
      Number.isInteger((point as Record<string, unknown>).count) && Number((point as Record<string, unknown>).count) > 0);
}
