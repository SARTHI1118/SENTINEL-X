export interface HealthResponse {
  status: "alive" | "ready" | "not_ready";
  database?: "available" | "unavailable";
}

export interface Endpoint {
  id: string;
  agent_id: string;
  hostname: string;
  platform: string;
  platform_version: string;
  last_seen_at: string;
}

export interface Event {
  id: string;
  timestamp: string;
  event_type: string;
  endpoint_id: string;
  endpoint_hostname: string;
  summary: string;
  details: string;
}

export interface SyntheticList<T> {
  data_mode: "synthetic";
  items: T[];
}

export function isHealthResponse(value: unknown): value is HealthResponse {
  if (typeof value !== "object" || value === null || !("status" in value)) return false;
  const response = value as Record<string, unknown>;
  return ["alive", "ready", "not_ready"].includes(String(response.status)) &&
    (response.database === undefined || ["available", "unavailable"].includes(String(response.database)));
}

export function isSyntheticList<T>(
  value: unknown,
  isItem: (item: unknown) => item is T,
): value is SyntheticList<T> {
  if (typeof value !== "object" || value === null) return false;
  const response = value as Record<string, unknown>;
  return response.data_mode === "synthetic" && Array.isArray(response.items) && response.items.every(isItem);
}

export function isEndpoint(value: unknown): value is Endpoint {
  if (typeof value !== "object" || value === null) return false;
  const item = value as Record<string, unknown>;
  return ["id", "agent_id", "hostname", "platform", "platform_version", "last_seen_at"]
    .every((key) => typeof item[key] === "string");
}

export function isEvent(value: unknown): value is Event {
  if (typeof value !== "object" || value === null) return false;
  const item = value as Record<string, unknown>;
  return ["id", "timestamp", "event_type", "endpoint_id", "endpoint_hostname", "summary", "details"]
    .every((key) => typeof item[key] === "string");
}
