const apiBaseUrl = (import.meta.env.VITE_SENTINEL_API_URL ?? "http://localhost:8000/api/v1").replace(/\/$/, "");

export async function apiGet<T>(path: string, signal?: AbortSignal, acceptedStatuses: number[] = []): Promise<T> {
  const response = await fetch(`${apiBaseUrl}${path}`, {
    headers: { Accept: "application/json" },
    signal,
  });

  if (!response.ok && !acceptedStatuses.includes(response.status)) {
    throw new Error(`API request failed with status ${response.status}`);
  }

  try {
    return (await response.json()) as T;
  } catch {
    throw new Error("API response was not valid JSON");
  }
}
