import { apiGet } from "../../services/api/client";
import { isAnalyticsResponse, isEndpoint, isEvent, isHealthResponse, isPage, type AnalyticsResponse, type Endpoint, type Event, type HealthResponse, type Page } from "../../types/api";

async function checked<T>(path: string, signal: AbortSignal, validate: (value: unknown) => value is T, acceptedStatuses: number[] = []): Promise<T> {
  const value: unknown = await apiGet<unknown>(path, signal, acceptedStatuses);
  if (!validate(value)) throw new Error("API response format was not recognized");
  return value;
}

function queryString(values: Record<string, string | number | undefined>) {
  const query = new URLSearchParams();
  for (const [key, value] of Object.entries(values)) if (value !== undefined && String(value) !== "") query.set(key, String(value));
  const result = query.toString();
  return result ? `?${result}` : "";
}

export const getEndpoints = (signal: AbortSignal, params: { q?: string; page?: number; page_size?: number } = {}) =>
  checked<Page<Endpoint>>(`/endpoints${queryString(params)}`, signal, (value): value is Page<Endpoint> => isPage(value, isEndpoint));
export const getEndpoint = (id: string, signal: AbortSignal) =>
  checked<Endpoint>(`/endpoints/${encodeURIComponent(id)}`, signal, isEndpoint);
export const getEndpointEvents = (id: string, signal: AbortSignal) =>
  checked<Page<Event>>(`/endpoints/${encodeURIComponent(id)}/events?page_size=100`, signal, (value): value is Page<Event> => isPage(value, isEvent));
export const getEvents = (signal: AbortSignal, params: { q?: string; event_type?: string; severity?: string; endpoint_id?: string; start?: string; end?: string; page?: number; page_size?: number } = {}) =>
  checked<Page<Event>>(`/events${queryString(params)}`, signal, (value): value is Page<Event> => isPage(value, isEvent));
export const getAnalytics = (signal: AbortSignal, params: { event_type?: string; severity?: string; endpoint_id?: string; start?: string; end?: string } = {}) =>
  checked<AnalyticsResponse>(`/analytics${queryString(params)}`, signal, isAnalyticsResponse);
export const getEvent = (id: string, signal: AbortSignal) =>
  checked<Event>(`/events/${encodeURIComponent(id)}`, signal, isEvent);
export const getLiveness = (signal: AbortSignal) => checked<HealthResponse>("/health/live", signal, isHealthResponse);
export const getReadiness = (signal: AbortSignal) => checked<HealthResponse>("/health/ready", signal, isHealthResponse, [503]);
