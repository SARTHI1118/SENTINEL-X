import { apiGet } from "../../services/api/client";
import { isEndpoint, isEvent, isHealthResponse, isSyntheticList, type Endpoint, type Event, type HealthResponse, type SyntheticList } from "../../types/api";

async function checked<T>(path: string, signal: AbortSignal, validate: (value: unknown) => value is T, acceptedStatuses: number[] = []): Promise<T> {
  const value: unknown = await apiGet<unknown>(path, signal, acceptedStatuses);
  if (!validate(value)) throw new Error("API response format was not recognized");
  return value;
}

export const getEndpoints = (signal: AbortSignal) =>
  checked<SyntheticList<Endpoint>>("/endpoints", signal, (value): value is SyntheticList<Endpoint> => isSyntheticList(value, isEndpoint));
export const getEvents = (signal: AbortSignal) =>
  checked<SyntheticList<Event>>("/events", signal, (value): value is SyntheticList<Event> => isSyntheticList(value, isEvent));
export const getLiveness = (signal: AbortSignal) => checked<HealthResponse>("/health/live", signal, isHealthResponse);
export const getReadiness = (signal: AbortSignal) => checked<HealthResponse>("/health/ready", signal, isHealthResponse, [503]);
